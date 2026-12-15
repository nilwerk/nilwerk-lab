/* Host unit tests for the V2 plant sensor: readings packing and pairing state machine.
 * Plain C, no framework. Build and run with: make -C projects/plant-monitor/v2/sensor test
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ble_adv.h"
#include "pairing.h"
#include "readings_pack.h"
#include "sample_buffer.h"
#include "sensor_cycle.h"
#include "sensor_store.h"
#include "uart_pair.h"

static int g_checks;
static int g_failed_checks;
static int g_tests;
static int g_failed_tests;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        g_checks++;                                                                   \
        if (!(cond)) {                                                                \
            g_failed_checks++;                                                        \
            fprintf(stderr, "  check failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__); \
        }                                                                             \
    } while (0)

#define RUN(fn)                                                  \
    do {                                                         \
        int before = g_failed_checks;                            \
        g_tests++;                                               \
        fn();                                                    \
        if (g_failed_checks != before) {                         \
            g_failed_tests++;                                    \
            printf("FAIL  %s\n", #fn);                           \
        } else {                                                 \
            printf("ok    %s\n", #fn);                           \
        }                                                        \
    } while (0)

/* ---------- readings packing ---------- */

static nwr_message_t full_message(void)
{
    nwr_message_t m;
    m.device_id = "nw-0123456789ab";
    m.seq = 42u;
    m.uptime_s = 3600u;
    m.readings.moisture_pct_valid = true;
    m.readings.moisture_pct = 37;
    m.readings.lux_valid = true;
    m.readings.lux = 1200u;
    m.readings.temp_c_valid = true;
    m.readings.temp_tenths = 215;
    return m;
}

static void test_pack_golden_line(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    const char *want =
        "{\"schema_version\":1,\"device_id\":\"nw-0123456789ab\",\"seq\":42,\"uptime_s\":3600,"
        "\"readings\":{\"moisture_pct\":37,\"lux\":1200,\"temp_c\":21.5}}\n";
    int n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n == (int)strlen(want));
    CHECK(strcmp(buf, want) == 0);
}

static void test_missing_sensor_is_null_not_zero(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.moisture_pct_valid = false;
    m.readings.moisture_pct = 0; /* must not leak into the output */
    m.readings.lux_valid = false;
    m.readings.lux = 0u;
    m.readings.temp_c_valid = false;
    m.readings.temp_tenths = 0;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"moisture_pct\":null") != NULL);
    CHECK(strstr(buf, "\"lux\":null") != NULL);
    CHECK(strstr(buf, "\"temp_c\":null") != NULL);
    CHECK(strstr(buf, "\"readings\":{\"moisture_pct\":null,\"lux\":null,"
                      "\"temp_c\":null}}\n") != NULL);
}

static void test_valid_zero_is_zero_not_null(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.moisture_pct = 0;
    m.readings.lux = 0u;
    m.readings.temp_tenths = 0;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"moisture_pct\":0,") != NULL);
    CHECK(strstr(buf, "\"lux\":0,") != NULL);
    CHECK(strstr(buf, "\"temp_c\":0.0}") != NULL);
}

static void test_negative_temperature_format(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.temp_tenths = -5;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temp_c\":-0.5}") != NULL);
    m.readings.temp_tenths = -400;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temp_c\":-40.0}") != NULL);
    m.readings.temp_tenths = 850;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temp_c\":85.0}") != NULL);
}

static void test_worst_case_line_within_1024(void)
{
    /* Longest valid message: 15-char device_id, max uint32 seq and uptime,
     * max-width readings. */
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.device_id = "nw-ffffffffffff";
    m.seq = 4294967295u;
    m.uptime_s = 4294967295u;
    m.readings.moisture_pct = 100;
    m.readings.lux = 200000u;
    m.readings.temp_tenths = -400;
    int n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(n <= (int)NWR_MAX_LINE_BYTES);
    CHECK(n == (int)strlen(buf));
    CHECK(buf[n - 1] == '\n');
}

static void test_limit_1024_rejects_over_limit(void)
{
    /* Same worst-case message: the limit guard must refuse it when the limit is
     * tighter, and must write nothing to the output. */
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.device_id = "nw-ffffffffffff";
    m.seq = 4294967295u;
    m.uptime_s = 4294967295u;
    m.readings.moisture_pct = 100;
    m.readings.lux = 200000u;
    m.readings.temp_tenths = -400;

    memset(buf, 'Z', sizeof buf);
    CHECK(nwr_pack_line_limit(&m, buf, sizeof buf, 100u) == NWR_ERR_TOO_LONG);
    CHECK(buf[0] == 'Z' && buf[sizeof buf - 1] == 'Z');

    /* The same message fits exactly at its own length and not one byte less. */
    int n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(nwr_pack_line_limit(&m, buf, sizeof buf, (size_t)n) == n);
    CHECK(nwr_pack_line_limit(&m, buf, sizeof buf, (size_t)n - 1u) == NWR_ERR_TOO_LONG);

    /* A limit above 1024 is a caller error, not a way around the byte limit. */
    CHECK(nwr_pack_line_limit(&m, buf, sizeof buf, NWR_MAX_LINE_BYTES + 1u) == NWR_ERR_ARG);
}

static void test_output_buffer_too_small_writes_nothing(void)
{
    char buf[16];
    nwr_message_t m = full_message();
    memset(buf, 'Z', sizeof buf);
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_TOO_LONG);
    CHECK(buf[0] == 'Z' && buf[sizeof buf - 1] == 'Z');
}

static void test_bad_device_id_rejected(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.device_id = NULL;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "";
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789abc"; /* 13 hex: wrong length */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789a"; /* 11 hex: wrong length */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789ABCDEF0"; /* too long, and upper case */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789AB"; /* upper case */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789ag"; /* 'g' is not hex */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "xx-0123456789ab"; /* wrong prefix */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "0123456789ab000"; /* no nw- prefix, right length */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "plant-01"; /* old v1-style id: not the device id form */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "nw-0123456789\"b"; /* quote would break the JSON */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);

    /* The accepted form packs. */
    m.device_id = "nw-0123456789ab";
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
}

/* FR-D01 / ADR-013 (5 Dec): an out-of-range reading is stored, not dropped. The
 * device packs its value as is, and the cloud marks it plausible=false. Only a
 * sensor that did not read is null. */
static void test_out_of_range_reading_packed_as_value(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    int n;

    m.readings.lux = 200001u; /* lux above 200000: packed as 200001 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"nw-0123456789ab\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"moisture_pct\":37,\"lux\":200001,\"temp_c\":21.5}}\n") == 0);

    m = full_message();
    m.readings.temp_tenths = 851; /* above 85.0 C: packed as 85.1 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"nw-0123456789ab\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"moisture_pct\":37,\"lux\":1200,\"temp_c\":85.1}}\n") == 0);

    m = full_message();
    m.readings.moisture_pct = 101; /* relative moisture above 100 %: packed as 101 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"nw-0123456789ab\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"moisture_pct\":101,\"lux\":1200,\"temp_c\":21.5}}\n") == 0);

    /* A missing sensor is still null, and a value out of range is never null. */
    m = full_message();
    m.readings.moisture_pct_valid = false;
    m.readings.moisture_pct = 101;
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "\"moisture_pct\":null,") != NULL);

    /* Bottom edges stay in range: -40.0 C and 0 % are kept as values. */
    m = full_message();
    m.readings.temp_tenths = -400;
    m.readings.moisture_pct = 0;
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "\"moisture_pct\":0,") != NULL);
    CHECK(strstr(buf, "\"temp_c\":-40.0}") != NULL);
}

/* ---------- pairing state machine ---------- */

static void test_init_states(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    CHECK(p.state == PAIR_IDLE);
    sensor_pairing_init(&p, true);
    CHECK(p.state == PAIR_BONDED);
}

static void test_hold_3s_enters_pair_mode(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 2999u);
    CHECK(p.state == PAIR_IDLE);
    pairing_tick(&p, 3000u);
    CHECK(p.state == PAIR_MODE);
}

static void test_hold_released_at_3s_without_tick_enters_pair_mode(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 1000u);
    pairing_button_up(&p, 4000u);
    CHECK(p.state == PAIR_MODE);
}

static void test_short_press_does_not_enter_pair_mode(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 500u);
    pairing_button_up(&p, 1000u);
    pairing_tick(&p, 10000u);
    CHECK(p.state == PAIR_IDLE);
    CHECK(!p.held);
}

static void test_hold_fires_once_per_press(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 3000u);
    CHECK(p.state == PAIR_MODE);
    pairing_tick(&p, 62999u); /* window started at 3000 ms, so it ends at 63000 ms */
    CHECK(p.state == PAIR_MODE);
    pairing_tick(&p, 63000u); /* window ends while still held */
    CHECK(p.state == PAIR_IDLE);
    pairing_tick(&p, 64000u); /* same press must not re-arm pair mode */
    CHECK(p.state == PAIR_IDLE);
    pairing_button_up(&p, 65000u);
    CHECK(p.state == PAIR_IDLE);
}

static void test_hold_across_uint32_wrap(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 0xFFFFFFF0u);
    pairing_tick(&p, 2983u); /* 2983 + 16 ms elapsed = 2999 ms */
    CHECK(p.state == PAIR_IDLE);
    pairing_tick(&p, 2984u); /* 3000 ms elapsed */
    CHECK(p.state == PAIR_MODE);
}

static void test_serial_pair_command(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    CHECK(!pairing_serial_line(&p, "STATUS", 0u));
    CHECK(p.state == PAIR_IDLE);
    CHECK(!pairing_serial_line(&p, "PAIRX", 0u));
    CHECK(!pairing_serial_line(&p, "PAI", 0u));
    CHECK(!pairing_serial_line(&p, "P", 0u));
    CHECK(!pairing_serial_line(&p, "", 0u));
    CHECK(!pairing_serial_line(&p, NULL, 0u));
    CHECK(p.state == PAIR_IDLE);
    CHECK(pairing_serial_line(&p, "PAIR\r\n", 100u));
    CHECK(p.state == PAIR_MODE);

    sensor_pairing_init(&p, false);
    CHECK(pairing_serial_line(&p, "pair", 0u));
    CHECK(p.state == PAIR_MODE);
}

/* A-215 item 5: the serial pair command runs at 115200 baud (hub asserts the same). */
static void test_pair_serial_baud_is_115200(void)
{
    CHECK(PAIR_SERIAL_BAUD == 115200u);
}

static void test_pair_mode_window_is_60s(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_serial_line(&p, "PAIR", 1000u);
    pairing_tick(&p, 60999u); /* 59999 ms elapsed */
    CHECK(p.state == PAIR_MODE);
    pairing_tick(&p, 61000u); /* 60000 ms elapsed */
    CHECK(p.state == PAIR_IDLE);
}

static void test_timeout_with_stored_bond_returns_to_bonded(void)
{
    pairing_t p;
    sensor_pairing_init(&p, true);
    pairing_serial_line(&p, "PAIR", 0u);
    pairing_tick(&p, 60000u);
    CHECK(p.state == PAIR_BONDED);
}

static void test_hub_pairing_flow_to_bonded(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    CHECK(!pairing_hub_paired(&p)); /* outside pair mode: refused */
    CHECK(!pairing_bond_stored(&p));
    pairing_serial_line(&p, "PAIR", 0u);
    CHECK(!pairing_bond_stored(&p)); /* not yet paired: refused */
    CHECK(pairing_hub_paired(&p));
    CHECK(p.state == PAIR_PAIRED);
    CHECK(pairing_bond_stored(&p));
    CHECK(p.state == PAIR_BONDED);
    CHECK(p.has_bond);
}

static void test_hub_pairing_not_undone_by_timeout(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    pairing_serial_line(&p, "PAIR", 0u);
    CHECK(pairing_hub_paired(&p));
    pairing_tick(&p, 120000u);
    CHECK(p.state == PAIR_PAIRED);
}

static void test_hold_repairs_when_bonded(void)
{
    pairing_t p;
    sensor_pairing_init(&p, true);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 3000u);
    CHECK(p.state == PAIR_MODE);
    CHECK(p.has_bond); /* old bond stays until replaced */
}

/* ---------- readings object (interfaces/hub-mqtt.md section 3, ADR-019 Amendment 14 Dec) ---------- */

static ble_adv_msg_t full_msg(void)
{
    ble_adv_msg_t m;
    memset(&m, 0, sizeof m);
    m.ts = 1765000000u;
    m.values.moisture_pct_valid = true;
    m.values.moisture_pct = 41;
    m.values.moisture_raw_valid = true;
    m.values.moisture_raw = 1900u;
    m.values.temp_c_valid = true;
    m.values.temp_tenths = 214;
    m.values.rh_pct_valid = true;
    m.values.rh_pct = 48u;
    m.values.lux_valid = true;
    m.values.lux = 320u;
    m.values.vbat_mv_valid = true;
    m.values.vbat_mv = 3920u;
    return m;
}

static void test_obj_golden_line_matches_hub_mqtt(void)
{
    char out[NWR_READING_MAX_BYTES + 1];
    ble_adv_msg_t m = full_msg();
    int n = ble_adv_pack(&m, out, sizeof out);
    CHECK(n > 0);
    CHECK(strcmp(out, "{\"v\":1,\"ts\":1765000000,\"moisture_pct\":41,\"moisture_raw\":1900,"
                      "\"temp_c\":21.4,\"rh_pct\":48,\"lux\":320,\"vbat_mv\":3920}") == 0);
    CHECK(n == (int)strlen(out));
}

/* The object carries no sensor_id, forecast_h or fw: the hub knows the sensor from its store. */
static void test_obj_has_no_hub_only_fields(void)
{
    char out[NWR_READING_MAX_BYTES + 1];
    ble_adv_msg_t m = full_msg();
    CHECK(ble_adv_pack(&m, out, sizeof out) > 0);
    CHECK(strstr(out, "sensor_id") == NULL);
    CHECK(strstr(out, "forecast_h") == NULL);
    CHECK(strstr(out, "\"fw\"") == NULL);
}

/* FR-D01: a reading not taken is null, never 0. A valid 0 stays 0. */
static void test_obj_null_not_zero(void)
{
    char out[NWR_READING_MAX_BYTES + 1];
    ble_adv_msg_t m;
    memset(&m, 0, sizeof m);
    m.ts = 1765000000u;
    CHECK(ble_adv_pack(&m, out, sizeof out) > 0);
    CHECK(strcmp(out, "{\"v\":1,\"ts\":1765000000,\"moisture_pct\":null,\"moisture_raw\":null,"
                      "\"temp_c\":null,\"rh_pct\":null,\"lux\":null,\"vbat_mv\":null}") == 0);

    m.values.moisture_pct_valid = true;      /* a real 0 % */
    m.values.moisture_pct = 0;
    CHECK(ble_adv_pack(&m, out, sizeof out) > 0);
    CHECK(strstr(out, "\"moisture_pct\":0,") != NULL);
}

static void test_obj_negative_temperature(void)
{
    char out[NWR_READING_MAX_BYTES + 1];
    ble_adv_msg_t m;
    memset(&m, 0, sizeof m);
    m.ts = 1765000000u;
    m.values.temp_c_valid = true;
    m.values.temp_tenths = -5;
    CHECK(ble_adv_pack(&m, out, sizeof out) > 0);
    CHECK(strstr(out, "\"temp_c\":-0.5") != NULL);
}

static void test_obj_no_time_and_bad_args(void)
{
    char out[NWR_READING_MAX_BYTES + 1];
    ble_adv_msg_t m = full_msg();
    m.ts = 0u;                                /* the sensor has no time: refused */
    CHECK(ble_adv_pack(&m, out, sizeof out) == NWR_ADV_ERR_ARG);
    m = full_msg();
    CHECK(ble_adv_pack(NULL, out, sizeof out) == NWR_ADV_ERR_ARG);
    CHECK(ble_adv_pack(&m, NULL, sizeof out) == NWR_ADV_ERR_ARG);
    CHECK(ble_adv_pack(&m, out, 0u) == NWR_ADV_ERR_ARG);
}

static void test_obj_too_small_buffer_refused(void)
{
    char out[16];
    ble_adv_msg_t m = full_msg();
    CHECK(ble_adv_pack(&m, out, sizeof out) == NWR_ADV_ERR_TOO_LONG);
}

/* ---------- sample buffer (FR-D04: 96 samples, oldest dropped; ack drops one seq) ---------- */

static sample_t mk_sample(uint32_t seq, int32_t moisture)
{
    sample_t s;
    memset(&s, 0, sizeof s);
    s.seq = seq;
    s.values.moisture_pct_valid = true;
    s.values.moisture_pct = moisture;
    return s;
}

static void test_buf_empty(void)
{
    sample_buffer_t b;
    sample_buffer_init(&b);
    sample_t s;
    CHECK(sample_buffer_oldest(&b, &s) == 0);
    CHECK(sample_buffer_ack_seq(&b, 1u) == 0);
    CHECK(b.count == 0u);
}

static void test_buf_fifo_and_ack_drops_only_that_seq(void)
{
    sample_buffer_t b;
    sample_buffer_init(&b);
    sample_t s;
    sample_t x1 = mk_sample(0u, 10), x2 = mk_sample(1u, 20), x3 = mk_sample(2u, 30);
    CHECK(sample_buffer_push(&b, &x1) == 0);
    CHECK(sample_buffer_push(&b, &x2) == 0);
    CHECK(sample_buffer_push(&b, &x3) == 0);
    CHECK(sample_buffer_oldest(&b, &s) == 1 && s.seq == 0u);
    CHECK(sample_buffer_ack_seq(&b, 9u) == 0);        /* not held: nothing dropped */
    CHECK(sample_buffer_ack_seq(&b, 1u) == 1);        /* the middle one only */
    CHECK(b.count == 2u);
    CHECK(sample_buffer_oldest(&b, &s) == 1 && s.seq == 0u);
    CHECK(sample_buffer_ack_seq(&b, 0u) == 1);
    CHECK(sample_buffer_oldest(&b, &s) == 1 && s.seq == 2u);  /* order kept after the gap closed */
    CHECK(sample_buffer_ack_seq(&b, 2u) == 1);
    CHECK(sample_buffer_oldest(&b, &s) == 0);
}

/* Reading does not drop: only an ack does. */
static void test_buf_read_does_not_drop(void)
{
    sample_buffer_t b;
    sample_buffer_init(&b);
    sample_t x = mk_sample(0u, 10), s;
    CHECK(sample_buffer_push(&b, &x) == 0);
    CHECK(sample_buffer_oldest(&b, &s) == 1);
    CHECK(sample_buffer_oldest(&b, &s) == 1 && s.seq == 0u);
    CHECK(b.count == 1u);
}

/* 96 slots: the 97th push drops the oldest and counts it (also before the first hub connection). */
static void test_buf_overflow_drops_oldest_and_counts(void)
{
    sample_buffer_t b;
    sample_buffer_init(&b);
    for (uint32_t i = 0; i < SAMPLE_BUF_CAP + 5u; i++) {
        sample_t x = mk_sample(i, (int32_t)i);
        CHECK(sample_buffer_push(&b, &x) == 0);
    }
    CHECK(b.count == SAMPLE_BUF_CAP);
    CHECK(b.dropped == 5u);
    sample_t s;
    CHECK(sample_buffer_oldest(&b, &s) == 1 && s.seq == 5u);
    CHECK(sample_buffer_push(&b, NULL) == -1);
}

/* ---------- sensor cycle, sample clock in flash, readings gate (ADR-019 step 1, PR #365 amendment) ---------- */

typedef struct {
    sensor_store_rec_t rec;
    bool present;
    int fail_load;
    int fail_save;
    int saves;
} fake_flash_t;

static int ff_load(void *ctx, sensor_store_rec_t *out)
{
    fake_flash_t *f = (fake_flash_t *)ctx;
    if (f->fail_load) {
        return -1;
    }
    if (!f->present) {
        out->magic = 0u;
        out->base = 0u;
        out->seq = 0u;
        return 0;
    }
    *out = f->rec;
    return 0;
}

static int ff_save(void *ctx, const sensor_store_rec_t *in)
{
    fake_flash_t *f = (fake_flash_t *)ctx;
    if (f->fail_save) {
        return -1;
    }
    f->rec = *in;
    f->present = true;
    f->saves++;
    return 0;
}

static sensor_flash_t ff_port(fake_flash_t *f)
{
    sensor_flash_t p;
    p.ctx = f;
    p.load = ff_load;
    p.save = ff_save;
    return p;
}

static void boot_store(sensor_store_t *st, fake_flash_t *f)
{
    sensor_flash_t p = ff_port(f);
    CHECK(sensor_store_load(st, &p) == 0);
}

/* A fake sensor source with a fixed moisture and an optional light reading. */
typedef struct {
    bool light;
} fake_source_t;

static int fake_source_read(void *ctx, ble_adv_values_t *out)
{
    fake_source_t *f = (fake_source_t *)ctx;
    out->moisture_pct_valid = true;
    out->moisture_pct = 37;
    if (f->light) {
        out->lux_valid = true;
        out->lux = 1200u;
    }
    return 0;
}

static sensor_source_t source_of(fake_source_t *f)
{
    sensor_source_t src;
    src.ctx = f;
    src.read = fake_source_read;
    return src;
}

static const sensor_link_t LINK_OK = { true, true };
static const sensor_link_t LINK_UNBONDED = { false, true };
static const sensor_link_t LINK_NOT_ENCRYPTED = { true, false };

#define BASE_TS 1765000000u

static void test_store_base_written_once(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_sample_ts(&st) == 0u);                 /* no base yet: no ts */
    CHECK(sensor_readings_write_base(&LINK_OK, &st, BASE_TS) == 0);
    CHECK(sensor_readings_write_base(&LINK_OK, &st, BASE_TS + 5u) == SENSOR_STORE_ERR_BASE_SET);
    CHECK(st.base == BASE_TS);
    CHECK(f.rec.base == BASE_TS);
    CHECK(sensor_readings_write_base(&LINK_OK, &st, 1000u) == SENSOR_STORE_ERR_BASE_SET);
}

/* Base handshake: the sensor reports seq_now (the seq the next sample gets), on a bonded link only. */
static void test_readings_seq_now_is_next_seq_and_gated(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    uint32_t seq_now = 99u;
    CHECK(sensor_readings_seq_now(&LINK_OK, &st, &seq_now) == 0 && seq_now == 2u);
    CHECK(sensor_readings_seq_now(&LINK_UNBONDED, &st, &seq_now) == SENSOR_ERR_NOT_BONDED);
    CHECK(sensor_readings_seq_now(&LINK_NOT_ENCRYPTED, &st, &seq_now) == SENSOR_ERR_NOT_BONDED);
}

static void test_store_base_below_min_refused(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, SENSOR_TS_MIN - 1u) == SENSOR_STORE_ERR_TIME);
    CHECK(st.base == 0u && f.saves == 0);
}

static void test_store_flash_failure_keeps_base_unset(void)
{
    fake_flash_t f = {0};
    f.fail_save = 1;
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == SENSOR_STORE_ERR_FLASH);
    CHECK(st.base == 0u);
}

/* ts is computed at read time: base + seq * 900. Three samples taken after the base. */
static void test_readings_ts_is_base_plus_seq_times_900(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == 0);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    for (uint32_t i = 0; i < 3u; i++) {
        CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    }
    CHECK(b.count == 3u && st.seq == 3u);
    CHECK(sensor_sample_ts(&st) == BASE_TS + 3u * 900u);
    char out[NWR_READING_MAX_BYTES + 1];
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000000,") != NULL);
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS) == 1);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000900,") != NULL);
}

/* Samples taken before the first hub connection are kept (not dropped), and get their ts at read time,
 * once the base is written. */
static void test_pre_connection_samples_kept_and_timed_at_read(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    CHECK(b.count == 2u && st.seq == 2u && f.saves == 2);   /* kept, seq saved */
    char out[NWR_READING_MAX_BYTES + 1];
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) == 0); /* no base: nothing served */
    CHECK(b.count == 2u);

    CHECK(sensor_readings_write_base(&LINK_OK, &st, BASE_TS + 50u) == 0);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000050,") != NULL);      /* seq 0 -> base + 0 */
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS + 50u) == 1);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000950,") != NULL);      /* seq 1 -> base + 900 */
}

/* A reboot keeps the seq: a sample taken after reboot gets the next seq, not a reused one. */
static void test_store_reboot_keeps_seq(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == 0);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);

    sensor_store_t after;
    boot_store(&after, &f);
    CHECK(after.base == BASE_TS && after.seq == 2u);
    CHECK(sensor_cycle_sample(&src, &b, &after) == 0);
    sample_t x;
    CHECK(sample_buffer_oldest(&b, &x) == 1 && x.seq == 0u);
    CHECK(b.count == 3u);
}

/* A record that does not validate reads as unset. */
static void test_store_bad_record_reads_unset(void)
{
    fake_flash_t f = {0};
    f.present = true;
    f.rec.magic = 0xDEADBEEFu;
    f.rec.base = BASE_TS;
    f.rec.seq = 1u;
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(st.base == 0u && st.seq == 0u);

    f.rec.magic = SENSOR_STORE_MAGIC;
    f.rec.seq = SENSOR_SEQ_MAX + 1u;                     /* out of range */
    boot_store(&st, &f);
    CHECK(st.base == 0u && st.seq == 0u);

    f.rec.seq = 1u;
    f.rec.base = 1000u;                                  /* a base below the minimum */
    boot_store(&st, &f);
    CHECK(st.base == 0u && st.seq == 0u);
}

/* Flash refuses the seq save: no sample is stored and the seq is not used. */
static void test_cycle_seq_save_failure_stores_nothing(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    f.fail_save = 1;
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == NWR_ADV_ERR_ARG);
    CHECK(b.count == 0u && st.seq == 0u);
}

/* Missing light stays null on the wire. The read does not drop the sample. */
static void test_readings_read_null_and_not_dropped(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == 0);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    char out[NWR_READING_MAX_BYTES + 1];
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000000") != NULL);
    CHECK(strstr(out, "\"lux\":null") != NULL);
    CHECK(strstr(out, "\"lux\":0") == NULL);
    CHECK(b.count == 1u);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
}

/* Ack drops only its sample (by ts). The next read serves the next one. */
static void test_readings_ack_then_next_sample(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == 0);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { true };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    char out[NWR_READING_MAX_BYTES + 1];
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000000") != NULL);
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS) == 1);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) > 0);
    CHECK(strstr(out, "\"ts\":1765000900") != NULL);
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS + 900u) == 1);
    CHECK(sensor_readings_read(&LINK_OK, &st, &b, out, sizeof out) == 0);
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS + 7u) == 0); /* not a sample ts: nothing dropped */
}

/* ADR-019 step 1: the readings are served only over a bonded, encrypted link. */
static void test_readings_gate_refuses_unbonded_and_unencrypted(void)
{
    fake_flash_t f = {0};
    sensor_store_t st;
    boot_store(&st, &f);
    CHECK(sensor_base_write(&st, BASE_TS) == 0);
    sample_buffer_t b;
    sample_buffer_init(&b);
    fake_source_t fs = { false };
    sensor_source_t src = source_of(&fs);
    CHECK(sensor_cycle_sample(&src, &b, &st) == 0);
    char out[NWR_READING_MAX_BYTES + 1];

    const sensor_link_t *bad[] = { &LINK_UNBONDED, &LINK_NOT_ENCRYPTED };
    for (size_t i = 0; i < 2u; i++) {
        CHECK(sensor_readings_read(bad[i], &st, &b, out, sizeof out) == SENSOR_ERR_NOT_BONDED);
        CHECK(sensor_readings_ack(bad[i], &st, &b, BASE_TS) == SENSOR_ERR_NOT_BONDED);
        CHECK(sensor_readings_write_base(bad[i], &st, BASE_TS + 1u) == SENSOR_ERR_NOT_BONDED);
    }
    CHECK(sensor_readings_read(NULL, &st, &b, out, sizeof out) == SENSOR_ERR_NOT_BONDED);
    CHECK(b.count == 1u);
    CHECK(st.base == BASE_TS);
    CHECK(sensor_readings_ack(&LINK_OK, &st, &b, BASE_TS) == 1);
    CHECK(b.count == 0u);
}

/* ---------- serial pair command over UART (A-215 item 5, A-215 (2)) ---------- */

typedef struct {
    uint32_t baud_set;
    int baud_calls;
    int baud_fail;
    const char *in;      /* bytes the fake UART has waiting */
    size_t pos;
} fake_uart_t;

static int fake_set_baud(void *ctx, uint32_t baud)
{
    fake_uart_t *u = (fake_uart_t *)ctx;
    u->baud_calls++;
    u->baud_set = baud;
    return u->baud_fail;
}

static int fake_read_byte(void *ctx, uint8_t *out)
{
    fake_uart_t *u = (fake_uart_t *)ctx;
    if (u->in == NULL || u->in[u->pos] == '\0') {
        return 0;
    }
    *out = (uint8_t)u->in[u->pos++];
    return 1;
}

static uart_port_t fake_uart_port(fake_uart_t *u)
{
    uart_port_t p;
    p.ctx = u;
    p.set_baud = fake_set_baud;
    p.read_byte = fake_read_byte;
    return p;
}

static void test_uart_init_sets_115200(void)
{
    fake_uart_t u = {0};
    uart_port_t port = fake_uart_port(&u);
    uart_pair_t up;
    CHECK(uart_pair_init(&up, &port) == 0);
    CHECK(u.baud_calls == 1);
    CHECK(u.baud_set == 115200u);
    CHECK(u.baud_set == PAIR_SERIAL_BAUD);

    u.baud_fail = -1;                                  /* the port refuses the baud */
    CHECK(uart_pair_init(&up, &port) == -1);
}

static void test_uart_pair_command_enters_pair_mode(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    fake_uart_t u = {0};
    uart_port_t port = fake_uart_port(&u);
    uart_pair_t up;
    CHECK(uart_pair_init(&up, &port) == 0);

    u.in = "PAIR\r\n";                                 /* CRLF: the empty line after \r is ignored */
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == true);
    CHECK(p.state == PAIR_MODE);

    sensor_pairing_init(&p, false);
    u.in = "pair\n";                                   /* any case */
    u.pos = 0u;
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == true);
    CHECK(p.state == PAIR_MODE);
}

static void test_uart_other_lines_do_nothing(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    fake_uart_t u = {0};
    uart_port_t port = fake_uart_port(&u);
    uart_pair_t up;
    CHECK(uart_pair_init(&up, &port) == 0);

    u.in = "PAIRX\nhello\n\n";
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == false);
    CHECK(p.state == PAIR_IDLE);

    u.in = NULL;                                       /* nothing waiting */
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == false);
    CHECK(p.state == PAIR_IDLE);
}

/* A command split across two polls still counts, and a too-long line is dropped whole. */
static void test_uart_split_and_overflow_lines(void)
{
    pairing_t p;
    sensor_pairing_init(&p, false);
    fake_uart_t u = {0};
    uart_port_t port = fake_uart_port(&u);
    uart_pair_t up;
    CHECK(uart_pair_init(&up, &port) == 0);

    u.in = "PA";
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == false);
    u.in = "IR\n";
    u.pos = 0u;
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == true);
    CHECK(p.state == PAIR_MODE);

    sensor_pairing_init(&p, false);
    /* 40 characters that start with PAIR: over the 32-byte line, so never a command. */
    u.in = "PAIR                                    \n";
    u.pos = 0u;
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == false);
    CHECK(p.state == PAIR_IDLE);
    CHECK(up.len == 0u && !up.overflow);               /* state reset for the next line */

    u.in = "PAIR\n";
    u.pos = 0u;
    CHECK(uart_pair_poll(&up, &port, &p, 1000u) == true);
    CHECK(p.state == PAIR_MODE);
}

int main(void)
{
    printf("V2 sensor host tests\n");
    RUN(test_pack_golden_line);
    RUN(test_missing_sensor_is_null_not_zero);
    RUN(test_valid_zero_is_zero_not_null);
    RUN(test_negative_temperature_format);
    RUN(test_worst_case_line_within_1024);
    RUN(test_limit_1024_rejects_over_limit);
    RUN(test_output_buffer_too_small_writes_nothing);
    RUN(test_bad_device_id_rejected);
    RUN(test_out_of_range_reading_packed_as_value);
    RUN(test_init_states);
    RUN(test_obj_golden_line_matches_hub_mqtt);
    RUN(test_obj_has_no_hub_only_fields);
    RUN(test_obj_null_not_zero);
    RUN(test_obj_negative_temperature);
    RUN(test_obj_no_time_and_bad_args);
    RUN(test_obj_too_small_buffer_refused);
    RUN(test_buf_empty);
    RUN(test_buf_fifo_and_ack_drops_only_that_seq);
    RUN(test_buf_read_does_not_drop);
    RUN(test_buf_overflow_drops_oldest_and_counts);
    RUN(test_store_base_written_once);
    RUN(test_readings_seq_now_is_next_seq_and_gated);
    RUN(test_store_base_below_min_refused);
    RUN(test_store_flash_failure_keeps_base_unset);
    RUN(test_readings_ts_is_base_plus_seq_times_900);
    RUN(test_pre_connection_samples_kept_and_timed_at_read);
    RUN(test_store_reboot_keeps_seq);
    RUN(test_store_bad_record_reads_unset);
    RUN(test_cycle_seq_save_failure_stores_nothing);
    RUN(test_readings_read_null_and_not_dropped);
    RUN(test_readings_ack_then_next_sample);
    RUN(test_readings_gate_refuses_unbonded_and_unencrypted);
    RUN(test_uart_init_sets_115200);
    RUN(test_uart_pair_command_enters_pair_mode);
    RUN(test_uart_other_lines_do_nothing);
    RUN(test_uart_split_and_overflow_lines);
    RUN(test_hold_3s_enters_pair_mode);
    RUN(test_hold_released_at_3s_without_tick_enters_pair_mode);
    RUN(test_short_press_does_not_enter_pair_mode);
    RUN(test_hold_fires_once_per_press);
    RUN(test_hold_across_uint32_wrap);
    RUN(test_serial_pair_command);
    RUN(test_pair_serial_baud_is_115200);
    RUN(test_pair_mode_window_is_60s);
    RUN(test_timeout_with_stored_bond_returns_to_bonded);
    RUN(test_hub_pairing_flow_to_bonded);
    RUN(test_hub_pairing_not_undone_by_timeout);
    RUN(test_hold_repairs_when_bonded);

    printf("\ntests: %d run, %d failed; checks: %d run, %d failed\n", g_tests,
           g_failed_tests, g_checks, g_failed_checks);
    return g_failed_tests == 0 ? 0 : 1;
}
