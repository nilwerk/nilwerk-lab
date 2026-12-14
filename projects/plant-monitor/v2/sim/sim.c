/* V2 host simulation: sensor and hub code linked together, with mocked sensors, a fake UART,
 * a fake bonded BLE link and a fake cloud. Host C only: not QEMU, not hardware, no BLE radio.
 * Runs the real modules: sensor pairing, uart_pair, sensor_cycle, sample_buffer, ble_adv;
 * hub pairing store, hub_link, hub_sync, hub_ingest, hub_reading_json.
 * The hub reads the sensor's oldest unacknowledged sample over the bonded link, posts it with the
 * stored sensor_id, and writes the ack only after the cloud answered 2xx (ack-after-ingest, 14 Dec).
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

/* ---- sensor side: the sample store and the bond ---- */
static sample_buffer_t g_buf;
static bool g_bonded;                    /* the bond exists on both sides after pairing */
static int g_reads_refused;

/* ---- fake UART: bytes the sensor's serial port receives ---- */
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

/* ---- fake bonded BLE link: the hub's read and ack on the readings characteristic ---- */
static int g_last_cloud_status;          /* the cloud's answer to the last post */
static int g_acks;
static int g_ack_status_bad;             /* an ack written while the cloud did not answer 2xx */
static uint32_t g_acked_ts;

static int sim_ble_read(void *ctx, const char *sensor_id, char *buf, size_t cap) {
    (void)ctx; (void)sensor_id;
    if (!g_bonded) { g_reads_refused++; return -1; }   /* unencrypted or unbonded read is refused */
    int n = sensor_readings_read(&g_buf, buf, cap);
    return n;                                          /* 0: no sample waiting */
}

static int sim_ble_ack(void *ctx, const char *sensor_id, uint32_t ts) {
    (void)ctx; (void)sensor_id;
    if (!g_bonded) return -1;
    if (g_last_cloud_status != 200) g_ack_status_bad++;   /* ack-after-ingest rule */
    g_acks++;
    g_acked_ts = ts;
    sensor_readings_ack(&g_buf, ts);
    return 0;
}

/* ---- fake cloud: token -> hw_id, the server's device_mismatch rule ---- */
typedef struct { const char *token; const char *hw_id; } token_row_t;
static const token_row_t *g_tokens;
static struct { int calls; int accepted; int sid_once_ok; char last_body[512]; } g_cloud;
static int g_cloud_next_status;          /* 0: decide by the token rule; else force this status once */

static int cloud_post(void *ctx, const char *url, const char *token, const char *body, size_t len) {
    (void)ctx; (void)url; (void)len;
    g_cloud.calls++;
    strncpy(g_cloud.last_body, body, sizeof g_cloud.last_body - 1);
    g_cloud.last_body[sizeof g_cloud.last_body - 1] = '\0';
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
    port->clock.unix_now = sim_unix_now;
}

static void reset_world(const token_row_t *tokens) {
    memset(&g_cloud, 0, sizeof g_cloud);
    g_tokens = tokens;
    g_cloud_next_status = 0;
    g_last_cloud_status = 0;
    g_acks = 0;
    g_ack_status_bad = 0;
    g_reads_refused = 0;
    g_bonded = true;
    g_hw.moisture = 40;
    g_hw.light_taken = true;
    g_hw.lux = 1200u;
    g_unix = T0;
    sample_buffer_init(&g_buf);
}

/* The sensor takes one reading cycle at unix time ts and stores it. */
static void sensor_cycle_once(uint32_t ts) {
    sensor_source_t src = { NULL, mock_sensor_read };
    CHECK(sensor_cycle_sample(&src, &g_buf, ts) == 0);
}

/* A serial PAIR from the local console, through the UART reader. */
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

/* S1: serial PAIR, the hub stores the sensor, then three cycles: each poll posts the oldest sample
 * and acks it only after the 2xx. The buffer ends empty. Every batch names the sensor once. */
static void scenario_pair_then_sync(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    g_bonded = false;

    pairing_t sp;
    sensor_pairing_init(&sp, false);
    CHECK(serial_pair(&sp, "PAIR\r\n") == true);
    CHECK(sp.state == PAIR_MODE);

    /* Pair mode: the hub reads the sensor's first sample to learn its id (ADR-019 step 4). */
    g_bonded = true;                                   /* the bond is set up at pairing (not modelled) */
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    CHECK(pairing_set_bonded(&hp, SENSOR_ID, true) == PAIR_OK);
    CHECK(pairing_hub_paired(&sp));
    CHECK(pairing_bond_stored(&sp));
    CHECK(sp.state == PAIR_BONDED);

    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    char scratch[512];
    for (int i = 0; i < 3; i++) {
        g_hw.moisture = 40 + i;
        sensor_cycle_once(T0 + (uint32_t)i * 900u);
    }
    CHECK(g_buf.count == 3u);
    for (int i = 0; i < 3; i++) {
        g_unix = T0 + 2700u;
        CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    }
    CHECK(g_cloud.calls == 3);
    CHECK(g_cloud.accepted == 3);
    CHECK(g_cloud.sid_once_ok == 3);                   /* sensor_id on every batch */
    CHECK(g_acks == 3 && g_ack_status_bad == 0);       /* each ack followed a 2xx */
    CHECK(g_buf.count == 0u);                          /* all three acked, none left */
    CHECK(strstr(g_cloud.last_body, "\"ts\":1765001800,\"moisture_pct\":42") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"temp_c\":21.4") != NULL);
}

/* S2: no light sensor: lux is null on the wire, never 0 (FR-D01). */
static void scenario_missing_light_is_null(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    g_hw.light_taken = false;
    sensor_cycle_once(T0);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(strstr(g_cloud.last_body, "\"lux\":null") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"lux\":0") == NULL);
}

/* S3: the token belongs to another device. 403 device_mismatch: refused, not retried, not acked.
 * The sample stays in the sensor's buffer. */
static void scenario_device_mismatch_not_acked(void) {
    static const token_row_t tokens[] = { { "tok-000000000999", OTHER_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once(T0);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-000000000999");
    char scratch[512];
    sync_result_t r = SYNC_OK;
    int polls = 0;
    for (int i = 0; i < 3; i++) {                      /* a poll loop that obeys the retry rule */
        r = hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch);
        polls++;
        if (!sync_is_retryable(r)) break;
    }
    CHECK(r == SYNC_ERR_DEVICE_MISMATCH);
    CHECK(polls == 1);
    CHECK(g_cloud.calls == 1 && g_cloud.accepted == 0);
    CHECK(g_acks == 0);                                /* not acked */
    CHECK(g_buf.count == 1u);                          /* the sensor still holds the sample */
}

/* S4: no SNTP sync on the hub: nothing is sent and nothing is acked until the clock is set. */
static void scenario_no_clock_no_send(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once(T0);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    g_unix = 0;
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_NOT_SYNCED && sync_is_retryable(r));
    CHECK(g_cloud.calls == 0 && g_acks == 0 && g_buf.count == 1u);
    g_unix = T0;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_cloud.accepted == 1 && g_acks == 1 && g_buf.count == 0u);
}

/* S5: ack after ingest. A 503 keeps the sample; the next poll posts it again and only then acks it.
 * The ack is never written while the cloud did not answer 2xx. */
static void scenario_ack_after_ingest(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once(T0);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);

    g_cloud_next_status = 503;                          /* the cloud is down for this poll */
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_RETRY && sync_is_retryable(r));
    CHECK(g_acks == 0 && g_buf.count == 1u);            /* no ack, sample kept */

    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_acks == 1 && g_ack_status_bad == 0 && g_acked_ts == T0);
    CHECK(g_buf.count == 0u);
}

/* S6: the link refuses an unbonded read, and an empty sensor gives no data. Nothing is sent. */
static void scenario_unbonded_or_empty_sends_nothing(void) {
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

    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_NO_DATA);
    sensor_cycle_once(T0);
    g_bonded = false;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_ERR_LINK);
    CHECK(g_reads_refused == 1);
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

/* S8: FR-D04 buffer: 100 cycles with no hub. The buffer keeps 96 and counts 4 lost. The hub then
 * drains it one ack at a time: 96 are posted, oldest first, starting with the 5th sample. */
static void scenario_overflow_drains_oldest_first(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    for (uint32_t i = 0; i < 100u; i++) {
        sensor_cycle_once(T0 + i * 900u);
    }
    CHECK(g_buf.count == SAMPLE_BUF_CAP && g_buf.dropped == 4u);
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    client_init(&c, "tok-0a1b2c3d4e5f");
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
    CHECK(g_acked_ts == T0 + 99u * 900u);              /* the last one acked is the newest */
}

static void run(const char *name, void (*fn)(void)) {
    int before = g_failed;
    fn();
    printf("%s  %s\n", g_failed == before ? "ok  " : "FAIL", name);
}

int main(void) {
    printf("V2 host simulation (sensor + hub linked, mocked sensors, fake UART, bonded BLE, fake cloud)\n");
    run("S1 serial PAIR, three syncs, sensor_id on every batch, acks after 2xx", scenario_pair_then_sync);
    run("S2 missing light is null on the wire", scenario_missing_light_is_null);
    run("S3 device_mismatch refused, not retried, not acked", scenario_device_mismatch_not_acked);
    run("S4 no SNTP: nothing sent or acked until the clock is set", scenario_no_clock_no_send);
    run("S5 ack after ingest: a 503 keeps the sample, the ack follows a 2xx", scenario_ack_after_ingest);
    run("S6 unbonded read refused, empty sensor: nothing sent", scenario_unbonded_or_empty_sends_nothing);
    run("S7 pair window closes without a hub: not bonded", scenario_pair_window_closes);
    run("S8 96-sample buffer: overflow drops oldest, drain is oldest first", scenario_overflow_drains_oldest_first);
    printf("sim: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
