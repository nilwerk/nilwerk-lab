/* V2 host simulation: sensor and hub code linked together, with mocked sensors, a fake UART, a fake
 * bonded and encrypted BLE link, a fake flash and a fake cloud. Host C only: not QEMU, not hardware.
 * Runs the real modules: sensor pairing, uart_pair, sensor_cycle (gated readings), sensor_store (flash
 * clock), sample_buffer; hub pairing store, hub_link, hub_sync, hub_ingest, hub_reading_json.
 * The sensor's readings are served only through the production gate, which the sim link drives:
 * a read, an ack and a base write are refused on an unbonded or unencrypted link.
 * The sample ts is base + seq * 900; the hub writes base once, at its first connection.
 * The fake cloud applies the ingest rule: the token's hw_id must equal the body sensor_id, else 403. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ble_adv.h"
#include "hub_ingest.h"
#include "hub_link.h"
#include "hub_pairing.h"
#include "hub_port.h"
#include "hub_reading_json.h"
#include "hub_sync.h"
#include "pairing.h"
#include "sample_buffer.h"
#include "sensor_cycle.h"
#include "sensor_store.h"
#include "uart_pair.h"

static int g_checks, g_failed;
#define CHECK(cond)                                                                        \
    do {                                                                                   \
        g_checks++;                                                                        \
        if (!(cond)) {                                                                     \
            g_failed++;                                                                    \
            fprintf(stderr, "  check failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__);    \
        }                                                                                  \
    } while (0)

#define SENSOR_ID "nw-0a1b2c3d4e5f"
#define OTHER_ID  "nw-000000000999"
#define T0 1765000000u
#define FW "0.1.0-dev"
#define URL "https://cloud.example/ingest"

/* ---- mocked sensor hardware (the driver layer is not in the repo) ---- */
static struct { int32_t moisture; bool light_taken; uint32_t lux; } g_hw;

static int mock_sensor_read(void *ctx, ble_adv_values_t *out) {
    (void)ctx;
    out->moisture_pct_valid = true;
    out->moisture_pct = g_hw.moisture;
    out->lux_valid = g_hw.light_taken;   /* no light sensor taken: lux stays null, never 0 */
    out->lux = g_hw.lux;
    out->temp_c_valid = true;
    out->temp_tenths = 214;              /* 21.4 C */
    return 0;
}

/* ---- fake flash: the sensor's sample clock record ---- */
typedef struct { sensor_store_rec_t rec; bool present; int saves; } fake_flash_t;
static fake_flash_t g_flash;

static int flash_load(void *ctx, sensor_store_rec_t *out) {
    fake_flash_t *f = (fake_flash_t *)ctx;
    if (!f->present) { out->magic = 0u; out->base = 0u; out->seq = 0u; return 0; }
    *out = f->rec;
    return 0;
}

static int flash_save(void *ctx, const sensor_store_rec_t *in) {
    fake_flash_t *f = (fake_flash_t *)ctx;
    f->rec = *in;
    f->present = true;
    f->saves++;
    return 0;
}

static sensor_flash_t flash_port(void) {
    sensor_flash_t p = { &g_flash, flash_load, flash_save };
    return p;
}

/* ---- sensor side state ---- */
static sample_buffer_t g_buf;
static sensor_store_t g_store;
static sensor_link_t g_link;             /* what the BLE stack reports for the current connection */

/* Boot the sensor: load the store from flash, as after a reboot. */
static void sensor_boot(void) {
    sensor_flash_t p = flash_port();
    CHECK(sensor_store_load(&g_store, &p) == 0);
}

/* ---- fake UART ---- */
static const char *g_uart_in;
static size_t g_uart_pos;
static uint32_t g_baud;

static int sim_set_baud(void *ctx, uint32_t baud) { (void)ctx; g_baud = baud; return 0; }
static int sim_read_byte(void *ctx, uint8_t *out) {
    (void)ctx;
    if (!g_uart_in || g_uart_in[g_uart_pos] == '\0') return 0;
    *out = (uint8_t)g_uart_in[g_uart_pos++];
    return 1;
}

/* ---- fake BLE: the hub's central side, through the sensor's production gate ---- */
static int g_acks;
static int g_ack_status_bad;             /* an ack written while the cloud did not answer 2xx */
static uint32_t g_acked_ts;
static int g_last_cloud_status;
static int g_refused_reads;

static int sim_ble_read(void *ctx, const char *sensor_id, char *buf, size_t cap, char *peer_id) {
    (void)ctx;
    peer_id[0] = '\0';
    int n = sensor_readings_read(&g_link, &g_store, &g_buf, buf, cap);
    if (n < 0) { g_refused_reads++; return -1; }        /* unbonded or unencrypted: refused */
    strcpy(peer_id, SENSOR_ID);                         /* the bond identifies the connected sensor */
    (void)sensor_id;
    return n;
}

static int sim_ble_read_seq_now(void *ctx, const char *sensor_id, uint32_t *seq_now) {
    (void)ctx; (void)sensor_id;
    return sensor_readings_seq_now(&g_link, &g_store, seq_now) == 0 ? 0 : -1;
}

static int sim_ble_write_base(void *ctx, const char *sensor_id, uint32_t base) {
    (void)ctx; (void)sensor_id;
    int r = sensor_readings_write_base(&g_link, &g_store, base);
    if (r == SENSOR_STORE_ERR_BASE_SET) return 1;
    if (r == 0) return 0;
    return -1;                                          /* refused link, or flash error */
}

static int sim_ble_ack(void *ctx, const char *sensor_id, uint32_t ts) {
    (void)ctx; (void)sensor_id;
    int r = sensor_readings_ack(&g_link, &g_store, &g_buf, ts);
    if (r < 0) return -1;                               /* refused on an unbonded link: nothing dropped */
    if (r == 1) {
        if (g_last_cloud_status != 200) g_ack_status_bad++;   /* ack-after-ingest rule */
        g_acks++;
        g_acked_ts = ts;
    }
    return 0;
}

/* ---- fake cloud: token -> hw_id, the server's device_mismatch rule ---- */
typedef struct { const char *token; const char *hw_id; } token_row_t;
static const token_row_t *g_tokens;
static struct { int calls; int accepted; int sid_once_ok; char last_body[512]; } g_cloud;
static int g_cloud_next_status;          /* 0: decide by the token rule; else force this status once */
static void (*g_cloud_hook)(void);       /* runs when the cloud receives a post (a bond can drop here) */

static int cloud_post(void *ctx, const char *url, const char *token, const char *body, size_t len) {
    (void)ctx; (void)url; (void)len;
    g_cloud.calls++;
    strncpy(g_cloud.last_body, body, sizeof g_cloud.last_body - 1);
    g_cloud.last_body[sizeof g_cloud.last_body - 1] = '\0';
    if (g_cloud_hook) g_cloud_hook();
    int status;
    if (g_cloud_next_status != 0) {
        status = g_cloud_next_status;
        g_cloud_next_status = 0;
    } else {
        const token_row_t *row = NULL;
        for (int i = 0; g_tokens[i].token; i++) {
            if (strcmp(g_tokens[i].token, token) == 0) row = &g_tokens[i];
        }
        if (!row) {
            status = 401;                                        /* token_invalid */
        } else {
            char key[64];
            snprintf(key, sizeof key, "\"sensor_id\":\"%s\"", row->hw_id);
            const char *first = strstr(body, "\"sensor_id\":\"");
            const char *second = first ? strstr(first + 1, "\"sensor_id\":\"") : NULL;
            bool once = first && !second;                         /* top level, once */
            bool same = first && strncmp(first, key, strlen(key)) == 0;
            if (once && same) g_cloud.sid_once_ok++;
            status = same ? 200 : 403;                           /* 403 device_mismatch */
        }
    }
    g_last_cloud_status = status;
    if (status == 200) g_cloud.accepted++;
    return status;
}

static uint32_t g_unix;
static uint32_t sim_unix_now(void *ctx) { (void)ctx; return g_unix; }

static void make_port(hub_port_t *port) {
    memset(port, 0, sizeof *port);
    port->ble.read_line = sim_ble_read;
    port->ble.write_ack = sim_ble_ack;
    port->ble.write_base = sim_ble_write_base;
    port->ble.read_seq_now = sim_ble_read_seq_now;
    port->clock.unix_now = sim_unix_now;
}

static void reset_world(const token_row_t *tokens) {
    memset(&g_cloud, 0, sizeof g_cloud);
    g_tokens = tokens;
    g_cloud_next_status = 0;
    g_cloud_hook = NULL;
    g_last_cloud_status = 0;
    g_acks = 0;
    g_ack_status_bad = 0;
    g_refused_reads = 0;
    g_hw.moisture = 40;
    g_hw.light_taken = true;
    g_hw.lux = 1200u;
    g_unix = T0;
    g_link.bonded = true;                // the bond from pairing; sensor and hub both hold it
    g_link.encrypted = true;
    memset(&g_flash, 0, sizeof g_flash); // a fresh sensor: no base, seq 0
    sample_buffer_init(&g_buf);
    sensor_boot();
}

/* One sensor reading cycle: needs the base the hub wrote at its first connection. */
static int sensor_cycle_once(void) {
    sensor_source_t src = { NULL, mock_sensor_read };
    return sensor_cycle_sample(&src, &g_buf, &g_store);
}

static bool serial_pair(pairing_t *sp, const char *cmd) {
    uart_port_t port = { NULL, sim_set_baud, sim_read_byte };
    uart_pair_t up;
    CHECK(uart_pair_init(&up, &port) == 0);
    CHECK(g_baud == 115200u);
    g_uart_in = cmd;
    g_uart_pos = 0;
    return uart_pair_poll(&up, &port, sp, 1000u);
}

static void client_init(ingest_client_t *c, const char *token) {
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(c, URL, token, tr) == INGEST_OK);
}

/* The first connection: one poll writes the base and finds no sample yet. */
static void first_connection(hub_port_t *port, ingest_client_t *c, hub_pairing_t *hp) {
    char scratch[512];
    CHECK(hub_sync_poll_sensor(port, c, hp, pairing_slot_of(hp, SENSOR_ID), FW, scratch, sizeof scratch) == SYNC_NO_DATA);
    CHECK(sensor_sample_ts(&g_store) == T0);            /* the base is the hub's time at connection */
}

/* S1: serial PAIR, the hub stores the sensor, the first connection writes the base, then three
 * cycles: each ts is base + seq * 900, each poll posts the oldest sample and acks it after the 2xx. */
static void scenario_pair_then_sync(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    g_link.bonded = false;
    g_link.encrypted = false;

    pairing_t sp;
    sensor_pairing_init(&sp, false);
    CHECK(serial_pair(&sp, "PAIR\r\n") == true);
    CHECK(sp.state == PAIR_MODE);

    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    g_link.bonded = true;                                  // BLE bonding and encryption complete
    g_link.encrypted = true;
    CHECK(pairing_hub_paired(&sp));
    CHECK(pairing_bond_stored(&sp));
    CHECK(sp.state == PAIR_BONDED);

    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    CHECK(pairing_is_base_set(&hp, SENSOR_ID));
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    char scratch[512];
    for (int i = 0; i < 3; i++) {
        g_hw.moisture = 40 + i;
        CHECK(sensor_cycle_once() == 0);
        g_unix = T0 + 2700u;
        CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    }
    CHECK(g_cloud.calls == 3 && g_cloud.accepted == 3);
    CHECK(g_cloud.sid_once_ok == 3);                       /* sensor_id on every batch */
    CHECK(g_acks == 3 && g_ack_status_bad == 0);           /* each ack followed a 2xx */
    CHECK(g_buf.count == 0u);
    CHECK(strstr(g_cloud.last_body, "\"ts\":1765001800,\"moisture_pct\":42") != NULL); /* base + 2 * 900 */
    CHECK(strstr(g_cloud.last_body, "\"temp_c\":21.4") != NULL);
}

/* S2: no light sensor: lux is null on the wire, never 0 (FR-D01). */
static void scenario_missing_light_is_null(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    g_hw.light_taken = false;
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(strstr(g_cloud.last_body, "\"lux\":null") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"lux\":0") == NULL);
}

/* S3: the token belongs to another device. 403 device_mismatch: refused, not retried, not acked. */
static void scenario_device_mismatch_not_acked(void) {
    static const token_row_t tokens[] = { { "tok-000000000999", OTHER_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-000000000999");
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    sync_result_t r = SYNC_OK;
    int polls = 0;
    for (int i = 0; i < 3; i++) {                       /* a poll loop that obeys the retry rule */
        r = hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch);
        polls++;
        if (!sync_is_retryable(r)) break;
    }
    CHECK(r == SYNC_ERR_DEVICE_MISMATCH);
    CHECK(polls == 1);
    CHECK(g_cloud.calls == 1 && g_cloud.accepted == 0);   /* one post (the first connection posts nothing), no retry */
    CHECK(g_acks == 0);
    CHECK(g_buf.count == 1u);                              /* the sensor still holds the sample */
}

/* S4: no SNTP on the hub: no base can be chosen, so nothing is written, read or sent until the clock is set. */
static void scenario_no_clock_no_send(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    g_unix = 0;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_ERR_NOT_SYNCED);
    CHECK(!pairing_is_base_set(&hp, SENSOR_ID) && g_cloud.calls == 0 && g_acks == 0);
    CHECK(sensor_sample_ts(&g_store) == 0u);               /* the sensor has no base yet: no sample */
    g_unix = T0;
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_cloud.accepted == 1 && g_acks == 1 && g_buf.count == 0u);
}

/* S5: ack after ingest. A 503 keeps the sample; the next poll posts it again and only then acks it. */
static void scenario_ack_after_ingest(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);

    g_cloud_next_status = 503;
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_RETRY && sync_is_retryable(r));
    CHECK(g_acks == 0 && g_buf.count == 1u);
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_acks == 1 && g_ack_status_bad == 0 && g_acked_ts == T0);
    CHECK(g_buf.count == 0u);
}

/* S6: the gate refuses an unbonded and an unencrypted read. Nothing is sent or acked. */
static void scenario_unbonded_or_unencrypted_read_refused(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);

    g_link.bonded = false;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_ERR_LINK);
    g_link.bonded = true;
    g_link.encrypted = false;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_ERR_LINK);
    CHECK(g_refused_reads == 2);
    CHECK(g_cloud.calls == 0 && g_acks == 0 && g_buf.count == 1u);
}

/* S7: the pair window (60 s) closes with no hub: the sensor is not bonded, no pair is possible. */
static void scenario_pair_window_closes(void) {
    pairing_t sp;
    sensor_pairing_init(&sp, false);
    CHECK(serial_pair(&sp, "PAIR\n") == true);
    pairing_tick(&sp, 1000u + PAIR_WINDOW_MS);
    CHECK(sp.state == PAIR_IDLE);
    CHECK(!pairing_hub_paired(&sp));
}

/* S8: FR-D04 buffer: 100 cycles with no hub. The buffer keeps 96 and counts 4 lost. The hub drains it:
 * 96 posts, oldest first, the last ts is base + 99 * 900. */
static void scenario_overflow_drains_oldest_first(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    for (uint32_t i = 0; i < 100u; i++) {
        CHECK(sensor_cycle_once() == 0);
    }
    CHECK(g_buf.count == SAMPLE_BUF_CAP && g_buf.dropped == 4u);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    g_unix = T0 + 100u * 900u;
    int posted = 0;
    while (hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK) {
        posted++;
    }
    CHECK(posted == 96);
    CHECK(g_cloud.accepted == 96 && g_acks == 96 && g_buf.count == 0u);
    CHECK(g_ack_status_bad == 0);
    CHECK(g_acked_ts == T0 + 99u * 900u);
}

/* S9: a bond drops between the cloud's 2xx and the ack. The ack is refused, so the sensor keeps the sample
 * and nothing is dropped. The bond returns and the next poll re-sends the same ts and acks it. */
static void drop_bond_on_post(void) { g_link.bonded = false; }

static void scenario_unbonded_ack_refused(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);

    g_cloud_hook = drop_bond_on_post;
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch);
    g_cloud_hook = NULL;
    CHECK(r == SYNC_ERR_LINK && sync_is_retryable(r));     /* the ack was refused */
    CHECK(g_cloud.accepted == 1 && g_acks == 0);           /* ingested, but not acked */
    CHECK(g_buf.count == 1u);                              /* the sensor kept the sample */

    g_link.bonded = true;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_cloud.calls == 2 && g_acks == 1 && g_buf.count == 0u);
    CHECK(g_acked_ts == T0 && g_ack_status_bad == 0);
}

/* S10: a sensor that already holds a base refuses the hub's write (another hub, or a stale pairing).
 * That is not retryable: nothing is read or sent. */
static void scenario_base_refused_by_sensor(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    CHECK(sensor_base_write(&g_store, T0 - 90000u) == 0);  /* the sensor was set up earlier */
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_BASE_REFUSED && !sync_is_retryable(r));
    CHECK(!pairing_is_base_set(&hp, SENSOR_ID) && g_cloud.calls == 0);
}

static uint32_t sample_buf_last_ts(void) {
    /* ts of the newest stored sample: computed from its seq at read time (base + seq * 900) */
    size_t idx = (g_buf.head + g_buf.count - 1u) % SAMPLE_BUF_CAP;
    return sensor_ts_of_seq(&g_store, g_buf.slots[idx].seq);
}

/* S11: a reboot keeps the base and seq, so the next ts continues and no ts is reused. */
/* S12: samples taken before the first hub connection are kept, and each one's ts is computed at read time
 * from the base the hub writes at that connection: ts = base + seq * 900 (PR #365 amendment). */
static void scenario_pre_connection_sample_gets_ts_at_read(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    CHECK(sensor_cycle_once() == 0);                       /* taken before any connection: seq 0 */
    CHECK(sensor_cycle_once() == 0);                       /* seq 1 */
    CHECK(g_buf.count == 2u);                              /* kept, not dropped */
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    g_unix = T0 + 50u;                                     /* the hub's clock at first connection: the base */
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(sensor_sample_ts(&g_store) == T0 + 50u);          /* next sample (seq 2) is at the hub's clock: base + 2 * 900 */
    CHECK(g_store.base == 1764998250u);                    /* base = hub_now - seq_now * 900 = T0+50 - 2 * 900 */
    CHECK(strstr(g_cloud.last_body, "\"ts\":1764998250,") != NULL);   /* seq 0 -> base + 0 */
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(strstr(g_cloud.last_body, "\"ts\":1764999150,") != NULL);   /* seq 1 -> base + 900 */
    CHECK(g_acks == 2 && g_buf.count == 0u);
}

static void scenario_reboot_keeps_clock(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    first_connection(&port, &c, &hp);
    CHECK(sensor_cycle_once() == 0);
    CHECK(sensor_cycle_once() == 0);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    sensor_boot();                                         // reboot: the store reloads from flash
    CHECK(g_store.base == T0 && g_store.seq == 2u);
    CHECK(sensor_cycle_once() == 0);
    CHECK(sample_buf_last_ts() == T0 + 2u * 900u);
}

static void run(const char *name, void (*fn)(void)) {
    int before = g_failed;
    fn();
    printf("%s  %s\n", g_failed == before ? "ok  " : "FAIL", name);
}

int main(void) {
    printf("V2 host simulation (sensor + hub linked, mocked sensors, fake UART, gated BLE link, flash clock, fake cloud)\n");
    run("S1 serial PAIR, base at first connection, three syncs with ts = base + seq * 900", scenario_pair_then_sync);
    run("S2 missing light is null on the wire", scenario_missing_light_is_null);
    run("S3 device_mismatch refused, not retried, not acked", scenario_device_mismatch_not_acked);
    run("S4 no SNTP: no base, nothing sent or acked until the clock is set", scenario_no_clock_no_send);
    run("S5 ack after ingest: a 503 keeps the sample, the ack follows a 2xx", scenario_ack_after_ingest);
    run("S6 unbonded or unencrypted read refused at the gate", scenario_unbonded_or_unencrypted_read_refused);
    run("S7 pair window closes without a hub: not bonded", scenario_pair_window_closes);
    run("S8 96-sample buffer: overflow drops oldest, drain is oldest first", scenario_overflow_drains_oldest_first);
    run("S9 unbonded ack refused at the gate: sample kept, re-sent and acked later", scenario_unbonded_ack_refused);
    run("S10 sensor already holds a base: hub write refused, not retried", scenario_base_refused_by_sensor);
    run("S11 reboot keeps base and seq: no ts reused", scenario_reboot_keeps_clock);
    run("S12 sample taken before first connection: ts computed at read, after the base", scenario_pre_connection_sample_gets_ts_at_read);
    printf("sim: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
