/* Host unit tests for the V2 hub logic (V2 plan 7.4). No ESP-IDF, no board. */
#include <stdio.h>
#include <string.h>

#include "hub_forecast.h"
#include "hub_ingest.h"
#include "hub_pairing.h"
#include "hub_poll.h"
#include "hub_reading_json.h"
#include "hub_ui_fsm.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (cond) {                                                                 \
            g_pass++;                                                               \
        } else {                                                                    \
            g_fail++;                                                               \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                           \
    } while (0)

/* ---- pairing ---------------------------------------------------------- */

static void test_pairing_add_and_remove(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_count(&p) == 0);
    CHECK(pairing_add(&p, 0x1001) == PAIR_OK);
    CHECK(pairing_is_paired(&p, 0x1001));
    CHECK(pairing_count(&p) == 1);
    CHECK(pairing_add(&p, 0x1001) == PAIR_ERR_DUPLICATE);
    CHECK(pairing_remove(&p, 0x1001) == PAIR_OK);
    CHECK(!pairing_is_paired(&p, 0x1001));
    CHECK(pairing_count(&p) == 0);
    CHECK(pairing_remove(&p, 0x1001) == PAIR_ERR_NOT_FOUND);
}

static void test_pairing_rejects_zero_and_full(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, 0) == PAIR_ERR_INVALID);
    CHECK(pairing_add(NULL, 5) == PAIR_ERR_INVALID);
    for (uint32_t i = 1; i <= HUB_MAX_SENSORS; i++) CHECK(pairing_add(&p, i) == PAIR_OK);
    CHECK(pairing_count(&p) == HUB_MAX_SENSORS);
    CHECK(pairing_add(&p, 999) == PAIR_ERR_FULL);
    CHECK(pairing_remove(&p, 3) == PAIR_OK);
    CHECK(pairing_add(&p, 999) == PAIR_OK); /* freed slot is reused */
    CHECK(pairing_slot_of(&p, 999) == 2);
}

static void test_pairing_bonded_flag(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, 7) == PAIR_OK);
    CHECK(!pairing_is_bonded(&p, 7));
    CHECK(pairing_set_bonded(&p, 7, true) == PAIR_OK);
    CHECK(pairing_is_bonded(&p, 7));
    CHECK(pairing_remove(&p, 7) == PAIR_OK);
    CHECK(pairing_add(&p, 7) == PAIR_OK);
    CHECK(!pairing_is_bonded(&p, 7)); /* re-pairing starts unbonded */
    CHECK(pairing_set_bonded(&p, 8, true) == PAIR_ERR_NOT_FOUND);
    CHECK(pairing_get(&p, pairing_slot_of(&p, 7)) != NULL);
    CHECK(pairing_get(&p, 5) == NULL);
    CHECK(pairing_get(&p, -1) == NULL);
}

/* ---- poll scheduler --------------------------------------------------- */

static void test_poll_interval(void) {
    hub_poll_t s;
    poll_init(&s);
    CHECK(poll_next_due(&s, 0) == -1); /* nothing enabled */
    poll_enable(&s, 0, 1000);
    CHECK(poll_next_due(&s, 1000) == 0); /* first poll due at once */
    poll_mark_polled(&s, 0, 1000);
    CHECK(poll_next_due(&s, 1000 + HUB_POLL_INTERVAL_MS - 1) == -1);
    CHECK(poll_next_due(&s, 1000 + HUB_POLL_INTERVAL_MS) == 0);
    CHECK(HUB_POLL_INTERVAL_MS == 60000u);
}

static void test_poll_order_and_disable(void) {
    hub_poll_t s;
    poll_init(&s);
    poll_enable(&s, 2, 100);
    poll_enable(&s, 1, 200);
    CHECK(poll_next_due(&s, 300) == 2); /* earliest due first */
    poll_mark_polled(&s, 2, 300);
    CHECK(poll_next_due(&s, 300) == 1);
    poll_disable(&s, 1);
    CHECK(poll_next_due(&s, 300) == -1);
}

static void test_poll_wraparound(void) {
    hub_poll_t s;
    uint32_t t = 0xFFFFFFF0u;
    poll_init(&s);
    poll_enable(&s, 0, t);
    poll_mark_polled(&s, 0, t); /* next due = t + 60000, wraps past 2^32 */
    CHECK(poll_next_due(&s, t + HUB_POLL_INTERVAL_MS - 1) == -1);
    CHECK(poll_next_due(&s, t + HUB_POLL_INTERVAL_MS) == 0);
    /* Numerically larger than the wrapped due time, but still 15 ms before it: not due yet. */
    CHECK(poll_next_due(&s, 0xFFFFFFFFu) == -1);
}

/* ---- reading JSON ----------------------------------------------------- */

static void test_json_null_not_zero(void) {
    char buf[256];
    hub_readings_t r;
    memset(&r, 0, sizeof r); /* all fields "missing" */
    int n = reading_json_encode(buf, sizeof buf, "nw-0a1b2c3d4e5f", 1, 60, &r);
    CHECK(n > 0);
    CHECK(strcmp(buf, "{\"schema_version\":1,\"device_id\":\"nw-0a1b2c3d4e5f\",\"seq\":1,"
                      "\"uptime_s\":60,\"readings\":{\"moisture_pct\":null,\"temp_c\":null,"
                      "\"lux\":null,\"vbat_mv\":null}}") == 0);
    CHECK(strstr(buf, "\"moisture_pct\":0") == NULL);
    CHECK(strstr(buf, "\"temp_c\":0") == NULL);
}

static void test_json_full_and_partial(void) {
    char buf[256];
    hub_readings_t r = {0};
    r.moisture_present = true; r.moisture_pct = 41;
    r.temp_present = true;     r.temp_centi_c = 2140;
    r.lux_present = true;      r.lux = 320;
    r.vbat_present = true;     r.vbat_mv = 3920;
    CHECK(reading_json_encode(buf, sizeof buf, "nw-0a1b2c3d4e5f", 7, 3600, &r) > 0);
    CHECK(strcmp(buf, "{\"schema_version\":1,\"device_id\":\"nw-0a1b2c3d4e5f\",\"seq\":7,"
                      "\"uptime_s\":3600,\"readings\":{\"moisture_pct\":41,\"temp_c\":21.40,"
                      "\"lux\":320,\"vbat_mv\":3920}}") == 0);

    hub_readings_t p = {0};
    p.temp_present = true; p.temp_centi_c = -5; /* -0.05 C, sign and leading zero */
    CHECK(reading_json_encode(buf, sizeof buf, "dev_1", 0, 0, &p) > 0);
    CHECK(strstr(buf, "\"moisture_pct\":null,\"temp_c\":-0.05,\"lux\":null") != NULL);
}

static void test_json_rejects_bad_input(void) {
    char buf[256];
    hub_readings_t r = {0};
    CHECK(reading_json_encode(buf, sizeof buf, "bad id", 0, 0, &r) == -1);   /* space */
    CHECK(reading_json_encode(buf, sizeof buf, "a\"b", 0, 0, &r) == -1);      /* quote */
    CHECK(reading_json_encode(buf, sizeof buf, "", 0, 0, &r) == -1);
    CHECK(reading_json_encode(buf, sizeof buf,
                              "0123456789abcdef0123456789abcdef0", 0, 0, &r) == -1); /* 33 */
    CHECK(reading_json_encode(buf, sizeof buf, NULL, 0, 0, &r) == -1);
    CHECK(reading_json_encode(buf, sizeof buf, "dev", 0, 0, NULL) == -1);
    CHECK(reading_json_encode(buf, 20, "dev", 0, 0, &r) == -1);              /* too small */
    CHECK(reading_json_encode(NULL, 0, "dev", 0, 0, &r) == -1);
}

/* ---- forecast --------------------------------------------------------- */

static void test_forecast_thresholds(void) {
    CHECK(FORECAST_DRY_SOON_MOISTURE_PCT == 30);
    CHECK(forecast_from_moisture(true, 29) == FORECAST_DRY_SOON);
    CHECK(forecast_from_moisture(true, 30) == FORECAST_OK);   /* at threshold: not below */
    CHECK(forecast_from_moisture(true, 31) == FORECAST_OK);
    CHECK(forecast_from_moisture(true, 0) == FORECAST_DRY_SOON); /* a real 0 % reading */
    CHECK(forecast_from_moisture(true, 100) == FORECAST_OK);
}

static void test_forecast_missing_is_unknown(void) {
    CHECK(forecast_from_moisture(false, 0) == FORECAST_UNKNOWN); /* null is not dry */
    CHECK(forecast_from_moisture(false, 50) == FORECAST_UNKNOWN);
    CHECK(forecast_from_moisture(true, -1) == FORECAST_UNKNOWN);
    CHECK(forecast_from_moisture(true, 101) == FORECAST_UNKNOWN);
}

/* ---- touch UI state machine ------------------------------------------- */

static void test_touch_transitions(void) {
    CHECK(ui_next(UI_HOME, UI_EV_TAP_SENSORS) == UI_SENSOR_LIST);
    CHECK(ui_next(UI_SENSOR_LIST, UI_EV_TAP_PAIR) == UI_PAIR_MODE);
    CHECK(ui_next(UI_PAIR_MODE, UI_EV_PAIR_DONE) == UI_SENSOR_LIST);
    CHECK(ui_next(UI_PAIR_MODE, UI_EV_PAIR_TIMEOUT) == UI_SENSOR_LIST);
    CHECK(ui_next(UI_PAIR_MODE, UI_EV_TAP_BACK) == UI_SENSOR_LIST);
    CHECK(ui_next(UI_SENSOR_LIST, UI_EV_TAP_BACK) == UI_HOME);
}

static void test_touch_ignores_irrelevant_events(void) {
    CHECK(ui_next(UI_HOME, UI_EV_TAP_BACK) == UI_HOME);
    CHECK(ui_next(UI_HOME, UI_EV_TAP_PAIR) == UI_HOME);     /* no pair from home */
    CHECK(ui_next(UI_HOME, UI_EV_PAIR_DONE) == UI_HOME);
    CHECK(ui_next(UI_SENSOR_LIST, UI_EV_PAIR_DONE) == UI_SENSOR_LIST);
    CHECK(ui_next(UI_PAIR_MODE, UI_EV_TAP_PAIR) == UI_PAIR_MODE);
    CHECK(ui_next(UI_PAIR_MODE, UI_EV_TAP_SENSORS) == UI_PAIR_MODE);
}

/* ---- ingest client ---------------------------------------------------- */

typedef struct {
    int calls;
    int fail;
    char url[128];
    char token[64];
    size_t body_len;
} fake_transport_t;

static int fake_post(void *ctx, const char *url, const char *token, const char *body,
                     size_t body_len) {
    fake_transport_t *f = (fake_transport_t *)ctx;
    f->calls++;
    strncpy(f->url, url, sizeof f->url - 1);
    strncpy(f->token, token, sizeof f->token - 1);
    f->body_len = body_len;
    (void)body;
    return f->fail;
}

static ingest_transport_t fake_iface(fake_transport_t *f) {
    ingest_transport_t t = { fake_post, f };
    return t;
}

static void test_ingest_refuses_plain_http(void) {
    fake_transport_t f = {0};
    ingest_client_t c;
    CHECK(ingest_init(&c, "http://cloud.example/ingest", "tok123", fake_iface(&f)) ==
          INGEST_ERR_INSECURE);
    CHECK(ingest_init(&c, "HTTPS://cloud.example/ingest", "tok123", fake_iface(&f)) ==
          INGEST_ERR_INSECURE); /* strict scheme check, fail closed */
    CHECK(ingest_init(&c, "https://", "tok123", fake_iface(&f)) == INGEST_ERR_INSECURE);
    CHECK(ingest_init(&c, NULL, "tok123", fake_iface(&f)) == INGEST_ERR_INSECURE);

    /* A client altered after init is still refused at post time, and nothing is sent. */
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "tok123", fake_iface(&f)) == INGEST_OK);
    c.url = "http://cloud.example/ingest";
    CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_INSECURE);
    CHECK(f.calls == 0);
}

static void test_ingest_post_over_tls_interface(void) {
    fake_transport_t f = {0};
    ingest_client_t c;
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "tok123", fake_iface(&f)) == INGEST_OK);
    CHECK(ingest_post(&c, "{\"schema_version\":1}", 19) == INGEST_OK);
    CHECK(f.calls == 1);
    CHECK(strcmp(f.url, "https://cloud.example/ingest") == 0);
    CHECK(strcmp(f.token, "tok123") == 0);
    CHECK(f.body_len == 19);

    f.fail = 1;
    CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_TRANSPORT);
    CHECK(ingest_post(&c, NULL, 0) == INGEST_ERR_ARG);
}

static void test_ingest_token_required(void) {
    fake_transport_t f = {0};
    ingest_client_t c;
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "", fake_iface(&f)) == INGEST_ERR_NO_TOKEN);
    CHECK(ingest_init(&c, "https://cloud.example/ingest", NULL, fake_iface(&f)) == INGEST_ERR_NO_TOKEN);
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "REPLACE_ME", fake_iface(&f)) ==
          INGEST_ERR_NO_TOKEN);
    CHECK(f.calls == 0);

    /* Token cleared after init is refused at post time, and nothing is sent. */
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "tok123", fake_iface(&f)) == INGEST_OK);
    c.token = "REPLACE_ME";
    CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_NO_TOKEN);
    c.token = "";
    CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_NO_TOKEN);
    CHECK(f.calls == 0);
}

int main(void) {
    test_pairing_add_and_remove();
    test_pairing_rejects_zero_and_full();
    test_pairing_bonded_flag();
    test_poll_interval();
    test_poll_order_and_disable();
    test_poll_wraparound();
    test_json_null_not_zero();
    test_json_full_and_partial();
    test_json_rejects_bad_input();
    test_forecast_thresholds();
    test_forecast_missing_is_unknown();
    test_touch_transitions();
    test_touch_ignores_irrelevant_events();
    test_ingest_refuses_plain_http();
    test_ingest_post_over_tls_interface();
    test_ingest_token_required();

    printf("hub host tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
