/* Host unit tests for the V2 plant sensor: readings packing and pairing state machine.
 * Plain C, no framework. Build and run with: make -C projects/plant-monitor/v2/sensor test
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "pairing.h"
#include "readings_pack.h"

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
    m.device_id = "plant-01";
    m.seq = 42u;
    m.uptime_s = 3600u;
    m.readings.soil_valid = true;
    m.readings.soil_moisture_pct = 37;
    m.readings.light_valid = true;
    m.readings.light_lux = 1200u;
    m.readings.temp_valid = true;
    m.readings.temperature_tenths = 215;
    return m;
}

static void test_pack_golden_line(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    const char *want =
        "{\"schema_version\":1,\"device_id\":\"plant-01\",\"seq\":42,\"uptime_s\":3600,"
        "\"readings\":{\"soil_moisture_pct\":37,\"light_lux\":1200,\"temperature_c\":21.5}}\n";
    int n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n == (int)strlen(want));
    CHECK(strcmp(buf, want) == 0);
}

static void test_missing_sensor_is_null_not_zero(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.soil_valid = false;
    m.readings.soil_moisture_pct = 0; /* must not leak into the output */
    m.readings.light_valid = false;
    m.readings.light_lux = 0u;
    m.readings.temp_valid = false;
    m.readings.temperature_tenths = 0;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"soil_moisture_pct\":null") != NULL);
    CHECK(strstr(buf, "\"light_lux\":null") != NULL);
    CHECK(strstr(buf, "\"temperature_c\":null") != NULL);
    CHECK(strstr(buf, "\"readings\":{\"soil_moisture_pct\":null,\"light_lux\":null,"
                      "\"temperature_c\":null}}\n") != NULL);
}

static void test_valid_zero_is_zero_not_null(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.soil_moisture_pct = 0;
    m.readings.light_lux = 0u;
    m.readings.temperature_tenths = 0;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"soil_moisture_pct\":0,") != NULL);
    CHECK(strstr(buf, "\"light_lux\":0,") != NULL);
    CHECK(strstr(buf, "\"temperature_c\":0.0}") != NULL);
}

static void test_negative_temperature_format(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.readings.temperature_tenths = -5;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temperature_c\":-0.5}") != NULL);
    m.readings.temperature_tenths = -400;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temperature_c\":-40.0}") != NULL);
    m.readings.temperature_tenths = 850;
    CHECK(nwr_pack_line(&m, buf, sizeof buf) > 0);
    CHECK(strstr(buf, "\"temperature_c\":85.0}") != NULL);
}

static void test_worst_case_line_within_1024(void)
{
    /* Longest valid message: 32-char device_id, max uint32 seq and uptime,
     * max-width readings. */
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    m.device_id = "abcdefghijklmnopqrstuvwxyz012345";
    m.seq = 4294967295u;
    m.uptime_s = 4294967295u;
    m.readings.soil_moisture_pct = 100;
    m.readings.light_lux = 200000u;
    m.readings.temperature_tenths = -400;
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
    m.device_id = "abcdefghijklmnopqrstuvwxyz012345";
    m.seq = 4294967295u;
    m.uptime_s = 4294967295u;
    m.readings.soil_moisture_pct = 100;
    m.readings.light_lux = 200000u;
    m.readings.temperature_tenths = -400;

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
    m.device_id = "abcdefghijklmnopqrstuvwxyz0123456"; /* 33 chars */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
    m.device_id = "plant\"01"; /* quote would break the JSON */
    CHECK(nwr_pack_line(&m, buf, sizeof buf) == NWR_ERR_ARG);
}

/* FR-D01 / ADR-013 (5 Dec): an out-of-range reading is stored, not dropped. The
 * device packs its value as is, and the cloud marks it plausible=false. Only a
 * sensor that did not read is null. */
static void test_out_of_range_reading_packed_as_value(void)
{
    char buf[NWR_MAX_LINE_BYTES + 1];
    nwr_message_t m = full_message();
    int n;

    m.readings.light_lux = 200001u; /* lux above 200000: packed as 200001 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"plant-01\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"soil_moisture_pct\":37,\"light_lux\":200001,\"temperature_c\":21.5}}\n") == 0);

    m = full_message();
    m.readings.temperature_tenths = 851; /* above 85.0 C: packed as 85.1 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"plant-01\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"soil_moisture_pct\":37,\"light_lux\":1200,\"temperature_c\":85.1}}\n") == 0);

    m = full_message();
    m.readings.soil_moisture_pct = 101; /* relative moisture above 100 %: packed as 101 */
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf,
                 "{\"schema_version\":1,\"device_id\":\"plant-01\",\"seq\":42,\"uptime_s\":3600,"
                 "\"readings\":{\"soil_moisture_pct\":101,\"light_lux\":1200,\"temperature_c\":21.5}}\n") == 0);

    /* A missing sensor is still null, and a value out of range is never null. */
    m = full_message();
    m.readings.soil_valid = false;
    m.readings.soil_moisture_pct = 101;
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "\"soil_moisture_pct\":null,") != NULL);

    /* Bottom edges stay in range: -40.0 C and 0 % are kept as values. */
    m = full_message();
    m.readings.temperature_tenths = -400;
    m.readings.soil_moisture_pct = 0;
    n = nwr_pack_line(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "\"soil_moisture_pct\":0,") != NULL);
    CHECK(strstr(buf, "\"temperature_c\":-40.0}") != NULL);
}

/* ---------- pairing state machine ---------- */

static void test_init_states(void)
{
    pairing_t p;
    pairing_init(&p, false);
    CHECK(p.state == PAIR_IDLE);
    pairing_init(&p, true);
    CHECK(p.state == PAIR_BONDED);
}

static void test_hold_3s_enters_pair_mode(void)
{
    pairing_t p;
    pairing_init(&p, false);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 2999u);
    CHECK(p.state == PAIR_IDLE);
    pairing_tick(&p, 3000u);
    CHECK(p.state == PAIR_MODE);
}

static void test_hold_released_at_3s_without_tick_enters_pair_mode(void)
{
    pairing_t p;
    pairing_init(&p, false);
    pairing_button_down(&p, 1000u);
    pairing_button_up(&p, 4000u);
    CHECK(p.state == PAIR_MODE);
}

static void test_short_press_does_not_enter_pair_mode(void)
{
    pairing_t p;
    pairing_init(&p, false);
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
    pairing_init(&p, false);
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
    pairing_init(&p, false);
    pairing_button_down(&p, 0xFFFFFFF0u);
    pairing_tick(&p, 2983u); /* 2983 + 16 ms elapsed = 2999 ms */
    CHECK(p.state == PAIR_IDLE);
    pairing_tick(&p, 2984u); /* 3000 ms elapsed */
    CHECK(p.state == PAIR_MODE);
}

static void test_serial_pair_command(void)
{
    pairing_t p;
    pairing_init(&p, false);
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

    pairing_init(&p, false);
    CHECK(pairing_serial_line(&p, "pair", 0u));
    CHECK(p.state == PAIR_MODE);
}

static void test_pair_mode_window_is_60s(void)
{
    pairing_t p;
    pairing_init(&p, false);
    pairing_serial_line(&p, "PAIR", 1000u);
    pairing_tick(&p, 60999u); /* 59999 ms elapsed */
    CHECK(p.state == PAIR_MODE);
    pairing_tick(&p, 61000u); /* 60000 ms elapsed */
    CHECK(p.state == PAIR_IDLE);
}

static void test_timeout_with_stored_bond_returns_to_bonded(void)
{
    pairing_t p;
    pairing_init(&p, true);
    pairing_serial_line(&p, "PAIR", 0u);
    pairing_tick(&p, 60000u);
    CHECK(p.state == PAIR_BONDED);
}

static void test_hub_pairing_flow_to_bonded(void)
{
    pairing_t p;
    pairing_init(&p, false);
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
    pairing_init(&p, false);
    pairing_serial_line(&p, "PAIR", 0u);
    CHECK(pairing_hub_paired(&p));
    pairing_tick(&p, 120000u);
    CHECK(p.state == PAIR_PAIRED);
}

static void test_hold_repairs_when_bonded(void)
{
    pairing_t p;
    pairing_init(&p, true);
    pairing_button_down(&p, 0u);
    pairing_tick(&p, 3000u);
    CHECK(p.state == PAIR_MODE);
    CHECK(p.has_bond); /* old bond stays until replaced */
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
    RUN(test_hold_3s_enters_pair_mode);
    RUN(test_hold_released_at_3s_without_tick_enters_pair_mode);
    RUN(test_short_press_does_not_enter_pair_mode);
    RUN(test_hold_fires_once_per_press);
    RUN(test_hold_across_uint32_wrap);
    RUN(test_serial_pair_command);
    RUN(test_pair_mode_window_is_60s);
    RUN(test_timeout_with_stored_bond_returns_to_bonded);
    RUN(test_hub_pairing_flow_to_bonded);
    RUN(test_hub_pairing_not_undone_by_timeout);
    RUN(test_hold_repairs_when_bonded);

    printf("\ntests: %d run, %d failed; checks: %d run, %d failed\n", g_tests,
           g_failed_tests, g_checks, g_failed_checks);
    return g_failed_tests == 0 ? 0 : 1;
}
