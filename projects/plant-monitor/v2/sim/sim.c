/* V2 host simulation: sensor and hub code linked together, with mocked sensors, a fake UART,
 * a fake BLE link and a fake cloud. Host C only: not QEMU, not hardware, no BLE radio.
 * Runs the real modules: sensor pairing, uart_pair, sensor_cycle, ble_adv; hub pairing store,
 * hub_link, hub_sync, hub_ingest, hub_reading_json.
 * The fake cloud applies the ingest rule: the token's hw_id must equal the body sensor_id
 * (ADR-019a decision 2), else 403 device_mismatch. Requirements: FR-D01, FR-D03, ADR-019 steps 4-5. */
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
#define OTHER_LINK_ID "nw-0a1b2c3d4e60"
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

/* ---- fake BLE link: the sensor's advertisement as the hub reads it ---- */
static char g_adv[NWR_ADV_MAX_BYTES + 1];
static size_t g_adv_len;
static int g_link_mode;   /* 0 advertised line, 1 sensor not in range, 2 another sensor answers */
static const char *g_other_line;

static int adv_capture(void *ctx, const char *data, size_t len) {
    (void)ctx;
    memcpy(g_adv, data, len);
    g_adv[len] = '\0';
    g_adv_len = len;
    return 0;
}

static int sim_ble_read(void *ctx, const char *sensor_id, char *buf, size_t cap) {
    (void)ctx; (void)sensor_id;
    const char *line = g_adv;
    size_t n = g_adv_len;
    if (g_link_mode == 1) return 0;
    if (g_link_mode == 2) { line = g_other_line; n = strlen(g_other_line); }
    if (n + 1 > cap) return -1;
    memcpy(buf, line, n + 1);
    return (int)n;
}

/* ---- fake cloud: token -> hw_id, the server's device_mismatch rule ---- */
typedef struct { const char *token; const char *hw_id; } token_row_t;
static const token_row_t *g_tokens;
static struct { int calls; int accepted; int sid_once_ok; int last_status; char last_body[512]; } g_cloud;

static int cloud_post(void *ctx, const char *url, const char *token, const char *body, size_t len) {
    (void)ctx; (void)url; (void)len;
    g_cloud.calls++;
    strncpy(g_cloud.last_body, body, sizeof g_cloud.last_body - 1);
    g_cloud.last_body[sizeof g_cloud.last_body - 1] = '\0';
    const token_row_t *row = NULL;
    for (int i = 0; g_tokens[i].token; i++) {
        if (strcmp(g_tokens[i].token, token) == 0) row = &g_tokens[i];
    }
    if (!row) {
        g_cloud.last_status = 401;                                   /* token_invalid */
    } else {
        char key[64];
        snprintf(key, sizeof key, "\"sensor_id\":\"%s\"", row->hw_id);
        const char *first = strstr(body, "\"sensor_id\":\"");
        const char *second = first ? strstr(first + 1, "\"sensor_id\":\"") : NULL;
        bool once = first && !second;                                /* top level, once */
        bool same = first && strncmp(first, key, strlen(key)) == 0;
        if (once) g_cloud.sid_once_ok += same ? 1 : 0;
        g_cloud.last_status = same ? 200 : 403;                      /* 403 device_mismatch */
    }
    if (g_cloud.last_status == 200) g_cloud.accepted++;
    return g_cloud.last_status;
}

static uint32_t g_unix;
static uint32_t sim_unix_now(void *ctx) { (void)ctx; return g_unix; }

static void make_port(hub_port_t *port) {
    memset(port, 0, sizeof *port);
    port->ble.read_line = sim_ble_read;
    port->clock.unix_now = sim_unix_now;
}

static void reset_world(const token_row_t *tokens) {
    memset(&g_cloud, 0, sizeof g_cloud);
    g_tokens = tokens;
    g_link_mode = 0;
    g_hw.moisture = 40;
    g_hw.light_taken = true;
    g_hw.lux = 1200u;
    g_unix = T0;
}

/* The sensor reads its mocked sensors and advertises the readings line. */
static void sensor_cycle_once(void) {
    ble_adv_transport_t t = { NULL, adv_capture };
    sensor_source_t src = { NULL, mock_sensor_read };
    CHECK(sensor_cycle_advertise(&src, &t, SENSOR_ID) > 0);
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

/* S1: serial PAIR, the hub stores the advertised id, the bond is stored, then three syncs.
 * Every batch names the paired sensor_id once, at top level (ADR-019a decision 2). */
static void scenario_pair_then_sync(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);

    pairing_t sp;
    sensor_pairing_init(&sp, false);
    CHECK(serial_pair(&sp, "PAIR\r\n") == true);
    CHECK(sp.state == PAIR_MODE);

    hub_pairing_t hp;
    pairing_init(&hp);
    sensor_cycle_once();
    hub_readings_t r;
    char id[HUB_SENSOR_ID_BUF];
    CHECK(hub_link_parse(g_adv, &r, id, sizeof id) == 0);
    CHECK(strcmp(id, SENSOR_ID) == 0);
    CHECK(pairing_add(&hp, id) == PAIR_OK);
    CHECK(pairing_set_bonded(&hp, id, true) == PAIR_OK); /* BLE bonding itself is not modelled */

    CHECK(pairing_hub_paired(&sp));
    CHECK(pairing_bond_stored(&sp));
    CHECK(sp.state == PAIR_BONDED);

    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(&c, URL, "tok-0a1b2c3d4e5f", tr) == INGEST_OK);
    int slot = pairing_slot_of(&hp, SENSOR_ID);
    char scratch[512];
    for (int i = 0; i < 3; i++) {
        g_hw.moisture = 40 + i;
        sensor_cycle_once();
        g_unix = T0 + (uint32_t)i * 900u;
        CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_OK);
    }
    CHECK(g_cloud.calls == 3);
    CHECK(g_cloud.accepted == 3);
    CHECK(g_cloud.sid_once_ok == 3);                       /* sensor_id on every batch */
    CHECK(strstr(g_cloud.last_body, "\"sent_at\":1765001800") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"ts\":1765001800,\"moisture_pct\":42") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"temp_c\":21.40") != NULL);
}

/* S2: a sensor that sent no light value: lux is null on the wire, never 0 (FR-D01). */
static void scenario_missing_light_is_null(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    g_hw.light_taken = false;
    sensor_cycle_once();
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(&c, URL, "tok-0a1b2c3d4e5f", tr) == INGEST_OK);
    char scratch[512];
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(strstr(g_cloud.last_body, "\"lux\":null") != NULL);
    CHECK(strstr(g_cloud.last_body, "\"lux\":0") == NULL);
}

/* S3: the token belongs to another device. The cloud answers 403; the hub refuses and does not retry. */
static void scenario_device_mismatch_not_retried(void) {
    static const token_row_t tokens[] = { { "tok-000000000999", OTHER_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once();
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(&c, URL, "tok-000000000999", tr) == INGEST_OK);
    char scratch[512];
    sync_result_t r = SYNC_OK;
    int polls = 0;
    for (int i = 0; i < 3; i++) {                        /* a poll loop that obeys the retry rule */
        r = hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch);
        polls++;
        if (!sync_is_retryable(r)) break;
    }
    CHECK(r == SYNC_ERR_DEVICE_MISMATCH);
    CHECK(polls == 1);
    CHECK(g_cloud.calls == 1);                           /* one post, no retries */
    CHECK(g_cloud.accepted == 0);
    CHECK(pairing_is_paired(&hp, SENSOR_ID));            /* refusal does not change the store */
}

/* S4: no SNTP sync yet: nothing is sent until the clock is set. */
static void scenario_no_clock_no_send(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once();
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(&c, URL, "tok-0a1b2c3d4e5f", tr) == INGEST_OK);
    char scratch[512];
    g_unix = 0;
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_NOT_SYNCED && sync_is_retryable(r));
    CHECK(g_cloud.calls == 0);
    g_unix = T0;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, pairing_slot_of(&hp, SENSOR_ID), FW, scratch, sizeof scratch) == SYNC_OK);
    CHECK(g_cloud.accepted == 1);
}

/* S5, S6: another sensor answers, or the paired sensor is out of range. Nothing is sent. */
static void scenario_wrong_or_absent_sensor(void) {
    static const token_row_t tokens[] = { { "tok-0a1b2c3d4e5f", SENSOR_ID }, { NULL, NULL } };
    reset_world(tokens);
    hub_pairing_t hp;
    pairing_init(&hp);
    CHECK(pairing_add(&hp, SENSOR_ID) == PAIR_OK);
    sensor_cycle_once();
    hub_port_t port;
    make_port(&port);
    ingest_client_t c;
    ingest_transport_t tr = { cloud_post, NULL };
    CHECK(ingest_init(&c, URL, "tok-0a1b2c3d4e5f", tr) == INGEST_OK);
    char scratch[512];
    int slot = pairing_slot_of(&hp, SENSOR_ID);

    g_link_mode = 2;
    g_other_line = "{\"sensor_id\":\"" OTHER_LINK_ID "\",\"moisture_pct\":41}";
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_ERR_LINK);
    g_link_mode = 1;
    CHECK(hub_sync_poll_sensor(&port, &c, &hp, slot, FW, scratch, sizeof scratch) == SYNC_NO_DATA);
    CHECK(g_cloud.calls == 0);
}

/* S7: the sensor's pair window (60 s) closes with no hub: it is not bonded, and no pair is possible. */
static void scenario_pair_window_closes(void) {
    pairing_t sp;
    sensor_pairing_init(&sp, false);
    CHECK(serial_pair(&sp, "PAIR\n") == true);
    pairing_tick(&sp, 1000u + PAIR_WINDOW_MS);
    CHECK(sp.state == PAIR_IDLE);
    CHECK(!pairing_hub_paired(&sp));
}

static void run(const char *name, void (*fn)(void)) {
    int before = g_failed;
    fn();
    printf("%s  %s\n", g_failed == before ? "ok  " : "FAIL", name);
}

int main(void) {
    printf("V2 host simulation (sensor + hub linked, mocked sensors, fake BLE, fake UART, fake cloud)\n");
    run("S1 serial PAIR, hub pairs the id, three syncs with sensor_id on every batch", scenario_pair_then_sync);
    run("S2 missing light is null on the wire", scenario_missing_light_is_null);
    run("S3 device_mismatch refused, not retried", scenario_device_mismatch_not_retried);
    run("S4 no SNTP: nothing sent until the clock is set", scenario_no_clock_no_send);
    run("S5/S6 wrong sensor answers, or sensor absent: nothing sent", scenario_wrong_or_absent_sensor);
    run("S7 pair window closes without a hub: not bonded", scenario_pair_window_closes);
    printf("sim: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
