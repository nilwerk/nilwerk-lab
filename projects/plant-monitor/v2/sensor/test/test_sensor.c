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
#include "sensor_cycle.h"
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

/* ---------- BLE readings advertisement (ADR-019a) ---------- */

/* Fake BLE transport: records the last payload handed to set_adv_data. */
typedef struct {
    size_t calls;
    size_t last_len;
    char last[NWR_ADV_MAX_BYTES + 1];
    int fail;
} fake_ble_t;

static int fake_set_adv_data(void *ctx, const char *data, size_t len)
{
    fake_ble_t *f = (fake_ble_t *)ctx;
    f->calls++;
    if (f->fail != 0 || len > NWR_ADV_MAX_BYTES) {
        return -1;
    }
    memcpy(f->last, data, len);
    f->last[len] = '\0';
    f->last_len = len;
    return 0;
}

static ble_adv_transport_t fake_transport(fake_ble_t *f)
{
    ble_adv_transport_t t;
    t.ctx = f;
    t.set_adv_data = fake_set_adv_data;
    return t;
}

static ble_adv_msg_t full_adv(void)
{
    ble_adv_msg_t m;
    m.sensor_id = "nw-0a1b2c3d4e5f";
    m.values.moisture_pct_valid = true;
    m.values.moisture_pct = 37;
    m.values.moisture_raw_valid = true;
    m.values.moisture_raw = 2310u;
    m.values.temp_c_valid = true;
    m.values.temp_tenths = 215;
    m.values.rh_pct_valid = true;
    m.values.rh_pct = 58u;
    m.values.lux_valid = true;
    m.values.lux = 1200u;
    m.values.vbat_mv_valid = true;
    m.values.vbat_mv = 3870u;
    return m;
}

/* Every value not sent by the sensor: flags false, values left at 0 on purpose. */
static ble_adv_msg_t all_missing_adv(void)
{
    ble_adv_msg_t m;
    memset(&m, 0, sizeof m);
    m.sensor_id = "nw-0a1b2c3d4e5f";
    return m;
}

static void test_adv_golden_payload(void)
{
    char buf[NWR_ADV_MAX_BYTES + 1];
    ble_adv_msg_t m = full_adv();
    const char *want =
        "{\"sensor_id\":\"nw-0a1b2c3d4e5f\",\"moisture_pct\":37,\"moisture_raw\":2310,"
        "\"temp_c\":21.5,\"rh_pct\":58,\"lux\":1200,\"vbat_mv\":3870}";
    int n = ble_adv_pack(&m, buf, sizeof buf);
    CHECK(n == (int)strlen(want));
    CHECK(strcmp(buf, want) == 0);
}

/* ADR-019a: a reading the sensor did not send is null, never 0. */
static void test_adv_null_stays_null_not_zero(void)
{
    char buf[NWR_ADV_MAX_BYTES + 1];
    ble_adv_msg_t m = all_missing_adv();
    int n = ble_adv_pack(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "\"moisture_pct\":null") != NULL);
    CHECK(strstr(buf, "\"moisture_raw\":null") != NULL);
    CHECK(strstr(buf, "\"temp_c\":null") != NULL);
    CHECK(strstr(buf, "\"rh_pct\":null") != NULL);
    CHECK(strstr(buf, "\"lux\":null") != NULL);
    CHECK(strstr(buf, "\"vbat_mv\":null") != NULL);
    CHECK(strstr(buf, ":0") == NULL);
    CHECK(strstr(buf, ":0.0") == NULL);
}

/* Only the sensor's own zero is a 0; a missing reading next to it stays null. */
static void test_adv_valid_zero_is_zero_missing_is_null(void)
{
    char buf[NWR_ADV_MAX_BYTES + 1];
    ble_adv_msg_t m = all_missing_adv();
    m.values.moisture_pct_valid = true;
    m.values.moisture_pct = 0;
    m.values.lux_valid = true;
    m.values.lux = 0u;
    CHECK(ble_adv_pack(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"moisture_pct\":0,") != NULL);
    CHECK(strstr(buf, "\"lux\":0,") != NULL);
    CHECK(strstr(buf, "\"temp_c\":null") != NULL);
    CHECK(strstr(buf, "\"vbat_mv\":null}") != NULL);
}

/* The null-not-zero rule holds on the air path: what the transport receives. */
static void test_adv_null_reaches_transport_as_null(void)
{
    fake_ble_t f;
    ble_adv_transport_t t;
    ble_adv_msg_t m = all_missing_adv();
    int n;

    memset(&f, 0, sizeof f);
    t = fake_transport(&f);
    n = ble_adv_publish(&t, &m);
    CHECK(n > 0);
    CHECK(f.calls == 1u);
    CHECK(f.last_len == (size_t)n);
    CHECK(strstr(f.last, "\"moisture_pct\":null") != NULL);
    CHECK(strstr(f.last, "\"temp_c\":null") != NULL);
    CHECK(strstr(f.last, "\"lux\":null") != NULL);
    CHECK(strstr(f.last, ":0") == NULL);
}

static void test_adv_sensor_id_format(void)
{
    char buf[NWR_ADV_MAX_BYTES + 1];
    ble_adv_msg_t m = full_adv();

    m.sensor_id = "nw-0123456789ab";
    CHECK(ble_adv_pack(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"sensor_id\":\"nw-0123456789ab\"") != NULL);

    m.sensor_id = "nw-0123456789a";     /* 11 hex */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = "nw-0123456789abc";   /* 13 hex */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = "nw-0123456789AB";    /* upper case */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = "xx-0123456789ab";    /* wrong prefix */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = "nw-0123456789ag";    /* not hex */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = "nw-0123456789\"b";   /* quote would break the JSON */
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
    m.sensor_id = NULL;
    CHECK(ble_adv_pack(&m, buf, sizeof buf) == NWR_ADV_ERR_ARG);
}

static void test_adv_limits_and_buffer(void)
{
    char small[16];
    char buf[NWR_ADV_MAX_BYTES + 1];
    ble_adv_msg_t m = full_adv();
    int n;

    /* Output buffer too small: error, nothing written. */
    memset(small, 'Z', sizeof small);
    CHECK(ble_adv_pack(&m, small, sizeof small) == NWR_ADV_ERR_TOO_LONG);
    CHECK(small[0] == 'Z' && small[sizeof small - 1] == 'Z');

    /* Worst case values (widest digits, all sent) stay within the payload limit. */
    m.values.moisture_pct = -2147483647;
    m.values.temp_tenths = -400;
    m.values.moisture_raw = 4294967295u;
    m.values.rh_pct = 4294967295u;
    m.values.lux = 4294967295u;
    m.values.vbat_mv = 4294967295u;
    n = ble_adv_pack(&m, buf, sizeof buf);
    CHECK(n > 0 && (size_t)n <= NWR_ADV_MAX_BYTES);
}

static void test_adv_publish_errors(void)
{
    fake_ble_t f;
    ble_adv_transport_t t;
    ble_adv_msg_t m = full_adv();
    ble_adv_transport_t none = {NULL, NULL};

    memset(&f, 0, sizeof f);
    t = fake_transport(&f);

    f.fail = 1;
    CHECK(ble_adv_publish(&t, &m) == NWR_ADV_ERR_TRANSPORT);
    CHECK(f.calls == 1u);

    f.fail = 0;
    m.sensor_id = "nw-short";
    CHECK(ble_adv_publish(&t, &m) == NWR_ADV_ERR_ARG);
    CHECK(f.calls == 1u); /* bad payload never reaches the transport */

    m.sensor_id = "nw-0a1b2c3d4e5f";
    CHECK(ble_adv_publish(&t, NULL) == NWR_ADV_ERR_ARG);
    CHECK(ble_adv_publish(NULL, &m) == NWR_ADV_ERR_ARG);
    CHECK(ble_adv_publish(&none, &m) == NWR_ADV_ERR_ARG);
}

static void test_adv_pairing_untouched_by_adv_layer(void)
{
    /* Advertising a reading must not move the pairing state machine. */
    pairing_t p;
    fake_ble_t f;
    ble_adv_transport_t t;
    ble_adv_msg_t m = all_missing_adv();

    memset(&f, 0, sizeof f);
    t = fake_transport(&f);
    sensor_pairing_init(&p, false);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, PAIR_HOLD_MS);
    CHECK(p.state == PAIR_MODE);
    CHECK(ble_adv_publish(&t, &m) > 0);
    CHECK(p.state == PAIR_MODE);
    CHECK(!p.has_bond);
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

/* ---------- sensor readings cycle (ADR-019a decision 3, FR-D01) ---------- */

typedef struct {
    int reads;
    int rc;
    bool soil;   /* soil probe taken */
    bool light;  /* light sensor taken */
} fake_source_t;

static int fake_source_read(void *ctx, ble_adv_values_t *out)
{
    fake_source_t *s = (fake_source_t *)ctx;
    s->reads++;
    if (s->rc < 0) {
        return s->rc;
    }
    if (s->soil) {
        out->moisture_pct_valid = true;
        out->moisture_pct = 37;
    }
    if (s->light) {
        out->lux_valid = true;
        out->lux = 1200u;
    }
    return 0;
}

static sensor_source_t fake_source(fake_source_t *s)
{
    sensor_source_t src;
    src.ctx = s;
    src.read = fake_source_read;
    return src;
}

static void test_cycle_missing_reading_is_null_on_air(void)
{
    fake_source_t s = { 0, 0, true, false };          /* no light sensor taken */
    sensor_source_t src = fake_source(&s);
    fake_ble_t f = {0};
    ble_adv_transport_t t = fake_transport(&f);
    int n = sensor_cycle_advertise(&src, &t, "nw-0a1b2c3d4e5f");
    CHECK(n > 0);
    CHECK(f.calls == 1);
    CHECK(strstr(f.last, "\"moisture_pct\":37") != NULL);
    CHECK(strstr(f.last, "\"lux\":null") != NULL);     /* missing is null, never 0 */
    CHECK(strstr(f.last, "\"sensor_id\":\"nw-0a1b2c3d4e5f\"") != NULL);
}

static void test_cycle_source_failure_advertises_nothing(void)
{
    fake_source_t s = { 0, -1, true, true };
    sensor_source_t src = fake_source(&s);
    fake_ble_t f = {0};
    ble_adv_transport_t t = fake_transport(&f);
    CHECK(sensor_cycle_advertise(&src, &t, "nw-0a1b2c3d4e5f") == -1);
    CHECK(f.calls == 0);
    CHECK(sensor_cycle_advertise(&src, &t, NULL) == NWR_ADV_ERR_ARG);
    CHECK(f.calls == 0);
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
    RUN(test_uart_init_sets_115200);
    RUN(test_uart_pair_command_enters_pair_mode);
    RUN(test_uart_other_lines_do_nothing);
    RUN(test_uart_split_and_overflow_lines);
    RUN(test_cycle_missing_reading_is_null_on_air);
    RUN(test_cycle_source_failure_advertises_nothing);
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
    RUN(test_adv_golden_payload);
    RUN(test_adv_null_stays_null_not_zero);
    RUN(test_adv_valid_zero_is_zero_missing_is_null);
    RUN(test_adv_null_reaches_transport_as_null);
    RUN(test_adv_sensor_id_format);
    RUN(test_adv_limits_and_buffer);
    RUN(test_adv_publish_errors);
    RUN(test_adv_pairing_untouched_by_adv_layer);

    printf("\ntests: %d run, %d failed; checks: %d run, %d failed\n", g_tests,
           g_failed_tests, g_checks, g_failed_checks);
    return g_failed_tests == 0 ? 0 : 1;
}
