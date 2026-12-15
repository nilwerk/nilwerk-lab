/* Host unit tests for the V2 hub logic (V2 plan 7.4). No ESP-IDF, no board. */
#include <stdio.h>
#include <string.h>

#include "hub_forecast.h"
#include "hub_ingest.h"
#include "hub_link.h"
#include "hub_pair_cmd.h"
#include "hub_pairing.h"
#include "hub_poll.h"
#include "hub_port.h"
#include "hub_reading_json.h"
#include "hub_sensor_id.h"
#include "hub_sync.h"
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

/* A-215 item 5: the serial pair command runs at 115200 baud, in the hub and in the sensor (sensor test asserts the same). */
static void test_pair_serial_baud_is_115200(void) {
    CHECK(HUB_PAIR_SERIAL_BAUD == 115200u);
}

#define P_ID_A "nw-0a1b2c3d4e5f"
#define P_ID_B "nw-0a1b2c3d4e60"

static void test_pairing_add_and_remove(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_count(&p) == 0);
    CHECK(pairing_add(&p, P_ID_A) == PAIR_OK);
    CHECK(pairing_is_paired(&p, P_ID_A));
    CHECK(pairing_count(&p) == 1);
    CHECK(pairing_add(&p, P_ID_A) == PAIR_ERR_DUPLICATE);
    CHECK(pairing_remove(&p, P_ID_A) == PAIR_OK);
    CHECK(!pairing_is_paired(&p, P_ID_A));
    CHECK(pairing_count(&p) == 0);
    CHECK(pairing_remove(&p, P_ID_A) == PAIR_ERR_NOT_FOUND);
}

/* ADR-019 Amendment (A-226), ADR-019a decision 2 (option a): the id is stored at pairing: the caller's buffer may change afterwards, the stored id does not. */
static void test_pairing_stores_nw_id_and_posts_it(void) {
    char buf[512];
    hub_pairing_t p;
    pairing_init(&p);
    char mine[16];
    memcpy(mine, P_ID_B, sizeof mine);
    CHECK(pairing_add(&p, mine) == PAIR_OK);
    mine[4] = 'X';                                   /* the caller reuses its buffer */
    int slot = pairing_slot_of(&p, P_ID_B);
    CHECK(slot >= 0);
    const hub_sensor_t *e = pairing_get(&p, slot);
    CHECK(e != NULL && strcmp(e->sensor_id, P_ID_B) == 0);
    /* the hub post takes the stored id as sensor_id */
    hub_sample_t s = {0};
    s.ts = 1765000000u;
    s.r.moisture_present = true;
    s.r.moisture_centi = 4100;
    hub_report_t rep = {1765000000u, "scheduled", "0.3.1", &s, 1, false, 0, e->sensor_id};
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strstr(buf, "\"sensor_id\":\"nw-0a1b2c3d4e60\"") != NULL);
    CHECK(strstr(buf, "\"sensor_id\":\"nw-0X1b2c3d4e60\"") == NULL);
}

/* ADR-019 Amendment (A-226), ADR-019a decision 2 (option a): an advertised id that is not "nw-" + 12 lower-case hex is refused at pairing. */
static void test_pairing_refuses_bad_format(void) {
    hub_pairing_t p;
    pairing_init(&p);
    const char *bad[] = {NULL, "", "0a1b2c3d4e5f", "NW-0a1b2c3d4e5f", "nw-0A1B2C3D4E5F",
                         "nw-0a1b2c3d4e5", "nw-0a1b2c3d4e5fa", "nw-0a1b2c3d4e5g",
                         "nw-0a1b2c3d4e5f ", "nw-0a1b2c3d4e5\"", "sensor-1"};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        CHECK(pairing_add(&p, bad[i]) == PAIR_ERR_INVALID);
        CHECK(pairing_is_paired(&p, bad[i]) == false);
    }
    CHECK(pairing_count(&p) == 0);                   /* nothing stored */
    CHECK(pairing_add(&p, P_ID_A) == PAIR_OK);      /* a good id still pairs */
}

static void test_pairing_rejects_full(void) {
    hub_pairing_t p;
    pairing_init(&p);
    char id[16];
    for (unsigned i = 1; i <= HUB_MAX_SENSORS; i++) {
        snprintf(id, sizeof id, "nw-%012x", i);
        CHECK(pairing_add(&p, id) == PAIR_OK);
    }
    CHECK(pairing_count(&p) == HUB_MAX_SENSORS);
    CHECK(pairing_add(&p, "nw-000000000999") == PAIR_ERR_FULL);
    snprintf(id, sizeof id, "nw-%012x", 3u);
    CHECK(pairing_remove(&p, id) == PAIR_OK);
    CHECK(pairing_add(&p, "nw-000000000999") == PAIR_OK); /* freed slot is reused */
    CHECK(pairing_slot_of(&p, "nw-000000000999") == 2);
}

static void test_pairing_bonded_flag(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, P_ID_A) == PAIR_OK);
    CHECK(!pairing_is_bonded(&p, P_ID_A));
    CHECK(pairing_set_bonded(&p, P_ID_A, true) == PAIR_OK);
    CHECK(pairing_is_bonded(&p, P_ID_A));
    CHECK(pairing_remove(&p, P_ID_A) == PAIR_OK);
    CHECK(pairing_add(&p, P_ID_A) == PAIR_OK);
    CHECK(!pairing_is_bonded(&p, P_ID_A)); /* re-pairing starts unbonded */
    CHECK(pairing_set_bonded(&p, P_ID_B, true) == PAIR_ERR_NOT_FOUND);
    CHECK(pairing_get(&p, pairing_slot_of(&p, P_ID_A)) != NULL);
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

/* ---- report JSON (device-report schema) ------------------------------ */

#define T0 1765000000u /* 2025-12-06, past the schema minimum */
#define T_SID "nw-0a1b2c3d4e5f" /* per-sensor id, nw- plus 12 lower-case hex (A-196, A-203) */

/* A-203 / ADR-019a decision 2: every hub post carries a top-level sensor_id in that form. */
static void test_json_sensor_id_on_every_hub_post(void) {
    char buf[512];
    hub_sample_t s = {0};
    s.ts = T0;
    s.r.moisture_present = true;
    s.r.moisture_centi = 4100;
    hub_report_t rep = {T0, "scheduled", "0.3.1", &s, 1, false, 0, T_SID};
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strstr(buf, "\"fw\":\"0.3.1\",\"sensor_id\":\"nw-0a1b2c3d4e5f\",\"forecast_h\":null,\"samples\":[") != NULL);
    CHECK(strstr(strstr(buf, "\"sensor_id\"") + 1, "\"sensor_id\"") == NULL); /* once, top level only */
    CHECK(strstr(buf, "{\"ts\":1765000000,\"moisture_pct\":41") != NULL);   /* sample has no sensor_id */

    /* the id form: nw- plus exactly 12 lower-case hex, no escaping needed */
    CHECK(report_sensor_id_ok("nw-0a1b2c3d4e5f"));
    CHECK(report_sensor_id_ok("nw-000000000000"));
    CHECK(!report_sensor_id_ok(NULL));
    CHECK(!report_sensor_id_ok(""));
    CHECK(!report_sensor_id_ok("nw-0A1B2C3D4E5F")); /* upper case */
    CHECK(!report_sensor_id_ok("nw-0a1b2c3d4e5"));  /* 11 hex */
    CHECK(!report_sensor_id_ok("nw-0a1b2c3d4e5fa")); /* 13 hex */
    CHECK(!report_sensor_id_ok("0a1b2c3d4e5f"));    /* no prefix */
    CHECK(!report_sensor_id_ok("nw-0a1b2c3d4e5g")); /* not hex */
    CHECK(!report_sensor_id_ok("nw-0a1b2c3d4e5\"")); /* quote would break the JSON */

    /* a missing or malformed id: the encoder refuses, so no body goes out without sensor_id */
    const char *bad[] = {NULL, "", "nw-0A1B2C3D4E5F", "nw-0a1b2c3d4e5", "sensor-1", "nw-0a1b2c3d4e5\""};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        rep.sensor_id = bad[i];
        CHECK(report_json_encode(buf, sizeof buf, &rep) == -1);
    }
}

static void test_json_null_not_zero(void) {
    char buf[512];
    hub_sample_t s = {0};
    s.ts = T0;                       /* all readings missing */
    hub_report_t rep = {T0, "scheduled", "0.3.1", &s, 1, false, 0, T_SID};
    int n = report_json_encode(buf, sizeof buf, &rep);
    CHECK(n > 0);
    CHECK(strcmp(buf, "{\"v\":1,\"sent_at\":1765000000,\"trigger\":\"scheduled\",\"fw\":\"0.3.1\",\"sensor_id\":\"nw-0a1b2c3d4e5f\","
                      "\"forecast_h\":null,\"samples\":[{\"ts\":1765000000,\"moisture_pct\":null,"
                      "\"temp_c\":null,\"rh_pct\":null,\"lux\":null,\"vbat_mv\":null}]}") == 0);
    CHECK(strstr(buf, "\"moisture_pct\":0") == NULL);
    CHECK(strstr(buf, "\"temp_c\":0") == NULL);
    CHECK(strstr(buf, "\"rh_pct\":0") == NULL);
    CHECK(strstr(buf, "\"forecast_h\":0") == NULL);   /* no forecast is null, never 0 hours */
}

/* Theo (ADR-019a decision 3): rh_pct is restored; a valid 0 % is kept, a missing one is null. */
static void test_json_rh_and_forecast(void) {
    char buf[400];
    hub_sample_t s[2] = {{0}, {0}};
    s[0].ts = T0;
    s[0].r.rh_present = true; s[0].r.rh_centi = 0;     /* a real 0 %RH */
    s[1].ts = T0 + 900u;
    hub_report_t rep = {T0 + 900u, "scheduled", "0.3.1", s, 2, false, 0, T_SID};
    rep.forecast_present = true; rep.forecast_h = 72; /* 72 h or more */
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strstr(buf, "\"forecast_h\":72,\"samples\"") != NULL);
    CHECK(strstr(buf, "{\"ts\":1765000000,\"moisture_pct\":null,\"temp_c\":null,\"rh_pct\":0,") != NULL);
    CHECK(strstr(buf, "{\"ts\":1765000900,\"moisture_pct\":null,\"temp_c\":null,\"rh_pct\":null,") != NULL);
    rep.forecast_h = 73;                              /* above schema maximum: refused */
    CHECK(report_json_encode(buf, sizeof buf, &rep) == -1);
    rep.forecast_h = -1;
    CHECK(report_json_encode(buf, sizeof buf, &rep) == -1);
    rep.forecast_present = false;                     /* the hub's case: no hours, sent as null */
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strstr(buf, "\"forecast_h\":null,\"samples\"") != NULL);
}

static void test_json_full_and_partial(void) {
    char buf[512];
    hub_sample_t s[2] = {{0}, {0}};
    s[0].ts = T0;
    s[0].r.moisture_present = true; s[0].r.moisture_centi = 4100;
    s[0].r.temp_present = true;     s[0].r.temp_centi_c = 2140;
    s[0].r.rh_present = true;       s[0].r.rh_centi = 5800;
    s[0].r.lux_present = true;      s[0].r.lux_centi = 32000;
    s[0].r.vbat_present = true;     s[0].r.vbat_mv = 3920;
    s[1].ts = T0 + 900u;
    s[1].r.temp_present = true;     s[1].r.temp_centi_c = -5; /* -0.05 C */
    hub_report_t rep = {T0 + 900u, "critical", "0.3.1", s, 2, false, 0, T_SID};
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strcmp(buf, "{\"v\":1,\"sent_at\":1765000900,\"trigger\":\"critical\",\"fw\":\"0.3.1\",\"sensor_id\":\"nw-0a1b2c3d4e5f\","
                      "\"forecast_h\":null,\"samples\":["
                      "{\"ts\":1765000000,\"moisture_pct\":41,\"temp_c\":21.40,\"rh_pct\":58,"
                      "\"lux\":320,\"vbat_mv\":3920},"
                      "{\"ts\":1765000900,\"moisture_pct\":null,\"temp_c\":-0.05,\"rh_pct\":null,"
                      "\"lux\":null,\"vbat_mv\":null}]}") == 0);
}

static void test_json_only_schema_keys(void) {
    char buf[512];
    hub_sample_t s = {0};
    s.ts = T0;
    hub_report_t rep = {T0, "reconnect", "1.0", &s, 1, false, 0, T_SID};
    CHECK(report_json_encode(buf, sizeof buf, &rep) > 0);
    CHECK(strstr(buf, "\"device_id\"") == NULL);  /* not in device-report.schema.json */
    CHECK(strstr(buf, "\"seq\"") == NULL);
    CHECK(strstr(buf, "\"readings\"") == NULL);
    CHECK(strstr(buf, "\"schema_version\"") == NULL);
    CHECK(strncmp(buf, "{\"v\":1,", 7) == 0);
}

static void test_json_rejects_bad_input(void) {
    char buf[512];
    hub_sample_t s = {0};
    s.ts = T0;
    hub_report_t ok = {T0, "scheduled", "0.3.1", &s, 1, false, 0, T_SID};
    CHECK(report_json_encode(buf, sizeof buf, &ok) > 0);
    CHECK(report_json_encode(NULL, 0, &ok) == -1);
    CHECK(report_json_encode(buf, sizeof buf, NULL) == -1);
    CHECK(report_json_encode(buf, 40, &ok) == -1);              /* too small, never truncated */

    hub_report_t r = ok;
    r.trigger = "hourly";                                       /* not in the enum */
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.trigger = NULL;
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.fw = "0.3\"1";                                    /* would need escaping */
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.fw = "";
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.fw = "0123456789abcdef0123456789abcdef0";          /* 33 chars */
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.n_samples = 0;
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r = ok; r.n_samples = HUB_REPORT_MAX_SAMPLES + 1;
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
}

static void test_json_refuses_before_sntp_sync(void) {
    char buf[512];
    hub_sample_t s = {0};
    s.ts = T0;
    hub_report_t r = {0, "scheduled", "0.3.1", &s, 1, false, 0, T_SID}; /* sent_at 0: no SNTP yet */
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    r.sent_at = T0;
    s.ts = 1000u;                                               /* sample from a boot clock */
    CHECK(report_json_encode(buf, sizeof buf, &r) == -1);
    s.ts = HUB_UNIX_TS_MIN;                                     /* exactly the minimum: allowed */
    CHECK(report_json_encode(buf, sizeof buf, &r) > 0);
}

static void test_json_sample_count_bounds(void) {
    static hub_sample_t many[HUB_REPORT_MAX_SAMPLES];
    static char buf[20000];
    for (size_t i = 0; i < HUB_REPORT_MAX_SAMPLES; i++) many[i].ts = T0 + (uint32_t)i * 900u;
    hub_report_t r = {T0 + 900u * 191u, "reconnect", "0.3.1", many, HUB_REPORT_MAX_SAMPLES, false, 0, T_SID};
    CHECK(report_json_encode(buf, sizeof buf, &r) > 0);
    CHECK(strstr(buf, "\"ts\":1765171900,") != NULL);          /* last sample, oldest first */
}

/* ---- forecast --------------------------------------------------------- */

static void test_forecast_thresholds(void) {
    CHECK(FORECAST_DRY_SOON_MOISTURE_PCT == 30);
    CHECK(forecast_from_moisture(true, 2900) == FORECAST_DRY_SOON);
    CHECK(forecast_from_moisture(true, 3000) == FORECAST_OK);   /* at threshold: not below */
    CHECK(forecast_from_moisture(true, 3100) == FORECAST_OK);
    CHECK(forecast_from_moisture(true, 0) == FORECAST_DRY_SOON); /* a real 0 % reading */
    CHECK(forecast_from_moisture(true, 10000) == FORECAST_OK);
}

static void test_forecast_missing_is_unknown(void) {
    CHECK(forecast_from_moisture(false, 0) == FORECAST_UNKNOWN); /* null is not dry */
    CHECK(forecast_from_moisture(false, 5000) == FORECAST_UNKNOWN);
    CHECK(forecast_from_moisture(true, -1) == FORECAST_UNKNOWN);
    CHECK(forecast_from_moisture(true, 10100) == FORECAST_UNKNOWN);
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

/* AC-09 (plan 7.4): null shows "no data" on the OLED; a null never becomes 0. */
static void test_ui_null_shows_no_data_not_zero(void) {
    char b[16];
    CHECK(ui_format_reading(b, sizeof b, false, 0, " %") == 7);
    CHECK(strcmp(b, "no data") == 0);
    CHECK(strcmp(b, "0 %") != 0);
    CHECK(ui_format_reading(b, sizeof b, false, 0, " lx") == 7);
    CHECK(strcmp(b, "no data") == 0);
    CHECK(ui_format_reading(b, sizeof b, false, 0, " mV") == 7);
    CHECK(strcmp(b, "no data") == 0);
    /* a valid zero stays a value */
    CHECK(ui_format_reading(b, sizeof b, true, 0, " %") == 3);
    CHECK(strcmp(b, "0 %") == 0);
    CHECK(ui_format_reading(b, sizeof b, true, 41, " %") == 4);
    CHECK(strcmp(b, "41 %") == 0);
    /* does not fit, or bad arguments: -1, nothing to show */
    CHECK(ui_format_reading(b, 4, false, 0, "") == -1);
    CHECK(ui_format_reading(NULL, sizeof b, false, 0, "") == -1);
    CHECK(ui_format_reading(b, sizeof b, true, 1, NULL) == -1);
}

/* ---- ingest client ---------------------------------------------------- */

typedef struct {
    int calls;
    int fail;
    char url[128];
    char token[64];
    size_t body_len;
    char body[512];
    int status;
} fake_transport_t;

static int fake_post(void *ctx, const char *url, const char *token, const char *body,
                     size_t body_len) {
    fake_transport_t *f = (fake_transport_t *)ctx;
    f->calls++;
    strncpy(f->url, url, sizeof f->url - 1);
    strncpy(f->token, token, sizeof f->token - 1);
    f->body_len = body_len;
    strncpy(f->body, body, sizeof f->body - 1);
    if (f->status) return f->status;   /* HTTP status the fake cloud answers with */
    return f->fail ? -1 : 200;         /* -1: no response at all */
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
    CHECK(ingest_post(&c, "{\"v\":1}", 7) == INGEST_OK);
    CHECK(f.calls == 1);
    CHECK(strcmp(f.url, "https://cloud.example/ingest") == 0);
    CHECK(strcmp(f.token, "tok123") == 0);
    CHECK(f.body_len == 7);

    f.fail = 1;
    CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_TRANSPORT);
    f.fail = 0;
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

/* A device-report body is refused over plain HTTP at the client, and never reaches the
 * transport. Covers the path the hub really uses: encode, then post. */
static void test_report_post_refuses_plain_http(void) {
    fake_transport_t f = {0};
    ingest_client_t c;
    char body[320];
    hub_sample_t s = {0};
    s.ts = 1765000000u;
    s.r.moisture_present = true; s.r.moisture_centi = 4100;
    hub_report_t rep = {1765000000u, "scheduled", "0.3.1", &s, 1, false, 0, T_SID};
    int n = report_json_encode(body, sizeof body, &rep);
    CHECK(n > 0);

    CHECK(ingest_init(&c, "http://cloud.example/ingest", "tok123", fake_iface(&f)) ==
          INGEST_ERR_INSECURE);
    CHECK(ingest_init(&c, "https://cloud.example/ingest", "tok123", fake_iface(&f)) == INGEST_OK);
    CHECK(ingest_post(&c, body, (size_t)n) == INGEST_OK);
    CHECK(f.calls == 1 && f.body_len == (size_t)n);

    c.url = "http://cloud.example/ingest";                      /* altered after init */
    CHECK(ingest_post(&c, body, (size_t)n) == INGEST_ERR_INSECURE);
    CHECK(f.calls == 1);                                        /* still only the first post */
}

/* ---- FR-D03 / ADR-019 decision 1 and step 4: readings object, sync, ack-after-ingest ---- */

#define SYNC_SID "nw-0a1b2c3d4e5f"
#define SYNC_TS  1765000000u
#define SYNC_URL "https://cloud.example/ingest"
#define LINE_OK "{\"v\":1,\"ts\":1765000000,\"moisture_pct\":41.2,\"moisture_raw\":1900,\"temp_c\":21.4,\"rh_pct\":48,\"lux\":320,\"vbat_mv\":3920}"

/* Fake bonded link. Every read and ack is recorded in one sequence, to check ack-after-ingest. */
typedef struct {
    int reads;
    int ret;                 /* read result: >0 length, 0 no sample, <0 link error */
    char line[HUB_LINK_MAX_BYTES + 1];
    char peer[HUB_SENSOR_ID_BUF];   /* the device the bonded link is connected to */
    int base_writes;
    uint32_t base_val;
    uint32_t seq_now;        /* the sensor's seq_now for the base handshake */
    int seq_ret;             /* 0 ok, <0 link error */
    int base_ret;            /* 0 written, 1 refused (already set), <0 link error */
    int acks;
    uint32_t acked_ts;
    int ack_ret;             /* 0 accepted */
    int status_at_ack;       /* the cloud's last answer when the ack was written */
} fake_ble_t;

static int g_last_cloud_status;  /* the cloud's answer to the last post, shared with the ack check */

static int fake_read_line(void *ctx, const char *sensor_id, char *buf, size_t cap, char *peer_id) {
    fake_ble_t *b = (fake_ble_t *)ctx;
    (void)sensor_id;
    b->reads++;
    strcpy(peer_id, b->peer);
    if (b->ret <= 0) return b->ret;
    if (strlen(b->line) + 1 > cap) return -1;
    strcpy(buf, b->line);
    return (int)strlen(b->line);
}

static int fake_read_seq_now(void *ctx, const char *sensor_id, uint32_t *seq_now) {
    fake_ble_t *b = (fake_ble_t *)ctx;
    (void)sensor_id;
    if (b->seq_ret != 0) return b->seq_ret;
    *seq_now = b->seq_now;
    return 0;
}

static int fake_write_base(void *ctx, const char *sensor_id, uint32_t base) {
    fake_ble_t *b = (fake_ble_t *)ctx;
    (void)sensor_id;
    b->base_writes++;
    b->base_val = base;
    return b->base_ret;
}

static int fake_write_ack(void *ctx, const char *sensor_id, uint32_t ts) {
    fake_ble_t *b = (fake_ble_t *)ctx;
    (void)sensor_id;
    b->acks++;
    b->acked_ts = ts;
    b->status_at_ack = g_last_cloud_status;
    return b->ack_ret;
}

typedef struct {
    uint32_t now;
} fake_clock_t;

static uint32_t fake_unix_now(void *ctx) {
    return ((fake_clock_t *)ctx)->now;
}

static void setup_port(hub_port_t *port, fake_ble_t *b, fake_clock_t *clk) {
    memset(port, 0, sizeof *port);
    port->ble.read_line = fake_read_line;
    port->ble.write_ack = fake_write_ack;
    port->ble.write_base = fake_write_base;
    port->ble.read_seq_now = fake_read_seq_now;
    port->ble.ctx = b;
    port->clock.unix_now = fake_unix_now;
    port->clock.ctx = clk;
}

typedef struct {
    int calls;
    int status;
    char body[512];
    char token[64];
} fake_cloud_t;

static int fake_cloud_post(void *ctx, const char *url, const char *token, const char *body,
                           size_t body_len) {
    fake_cloud_t *f = (fake_cloud_t *)ctx;
    (void)url;
    (void)body_len;
    f->calls++;
    strncpy(f->token, token, sizeof f->token - 1);
    strncpy(f->body, body, sizeof f->body - 1);
    g_last_cloud_status = f->status;
    return f->status;
}

static void setup_cloud_client(ingest_client_t *c, fake_cloud_t *cloud, int status) {
    ingest_transport_t t = { fake_cloud_post, cloud };
    cloud->status = status;
    CHECK(ingest_init(c, SYNC_URL, "tok123", t) == INGEST_OK);
}

static void test_link_parse_hub_mqtt_object(void) {
    hub_readings_t r;
    uint32_t ts = 0;
    CHECK(hub_link_parse(LINE_OK, &ts, &r) == 0);
    CHECK(ts == SYNC_TS);
    CHECK(r.moisture_present && r.moisture_centi == 4120);   /* 41.2 kept, not rounded */
    CHECK(r.temp_present && r.temp_centi_c == 2140);
    CHECK(r.rh_present && r.rh_centi == 4800);
    CHECK(r.lux_present && r.lux_centi == 32000);
    CHECK(r.vbat_present && r.vbat_mv == 3920);
}

/* FR-D01: a null is absent, never 0. */
static void test_link_parse_null_is_absent_not_zero(void) {
    hub_readings_t r;
    uint32_t ts = 0;
    const char *line = "{\"v\":1,\"ts\":1765000000,\"moisture_pct\":null,\"moisture_raw\":null,\"temp_c\":-3,"
                       "\"rh_pct\":null,\"lux\":null,\"vbat_mv\":null}";
    CHECK(hub_link_parse(line, &ts, &r) == 0);
    CHECK(!r.moisture_present && !r.rh_present && !r.lux_present && !r.vbat_present);
    CHECK(r.temp_present && r.temp_centi_c == -300);
    CHECK(hub_link_parse("{\"v\":1,\"ts\":1765000000,\"temp_c\":21.456}", &ts, &r) == -1); /* 3 decimals: refused */
}

/* The object is fixed: no sensor_id, no forecast_h, no fw, no other keys, v must be 1, ts required. */
static void test_link_parse_refuses_bad_objects(void) {
    hub_readings_t r;
    uint32_t ts = 0;
    const char *bad[] = {
        "",
        "not json",
        "{\"ts\":1765000000,\"moisture_pct\":41}",               /* no v */
        "{\"v\":1,\"moisture_pct\":41}",                         /* no ts */
        "{\"v\":2,\"ts\":1765000000}",                           /* wrong version */
        "{\"v\":1,\"ts\":null}",                                 /* ts cannot be null */
        "{\"v\":1,\"ts\":1765000000,\"sensor_id\":\"nw-0a1b2c3d4e5f\"}", /* not in the object */
        "{\"v\":1,\"ts\":1765000000,\"forecast_h\":36}",         /* hub-only field */
        "{\"v\":1,\"ts\":1765000000,\"fw\":\"0.1.0\"}",          /* hub-only field */
        "{\"v\":1,\"ts\":1765000000,\"moisture_pct\":\"41\"}",   /* string where a number goes */
        "{\"v\":1,\"ts\":1765000000,\"lux\":1234567890123}",     /* ts-sized number, lux refused by range */
        "{\"v\":1,\"ts\":1765000000} trailing",
        "{\"v\":1,\"ts\":1765000000,}",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        CHECK(hub_link_parse(bad[i], &ts, &r) == -1);
    }
}

static void test_link_parse_length_limit(void) {
    char big[HUB_LINK_MAX_BYTES + 64];
    memset(big, ' ', sizeof big - 1);
    big[sizeof big - 1] = '\0';
    big[0] = '{';
    hub_readings_t r;
    uint32_t ts = 0;
    CHECK(hub_link_parse(big, &ts, &r) == -1);
}

static void test_ingest_status_mapping(void) {
    fake_cloud_t cl = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cl, 200); CHECK(ingest_post(&c, "{}", 2) == INGEST_OK);
    cl.status = 401; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_AUTH);
    cl.status = 403; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_DEVICE_MISMATCH);
    cl.status = 400; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_HTTP);
    cl.status = 413; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_HTTP);
    cl.status = 426; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_HTTP);
    cl.status = 503; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_TRANSPORT);
    cl.status = -1; CHECK(ingest_post(&c, "{}", 2) == INGEST_ERR_TRANSPORT);
}

/* A poll reads the oldest unacked sample over the bonded link, posts it with the stored sensor_id,
 * then acks it. Every batch names the sensor once at top level. */
static void test_sync_poll_posts_sensor_id_then_acks(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);

    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];

    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_OK);
    CHECK(cloud.calls == 1);
    CHECK(strcmp(cloud.token, "tok123") == 0);
    CHECK(strstr(cloud.body, "\"sensor_id\":\"nw-0a1b2c3d4e5f\"") != NULL);
    CHECK(strstr(cloud.body, "\"ts\":1765000000,\"moisture_pct\":41.2") != NULL);
    CHECK(strstr(cloud.body, "\"sent_at\":1765000005") != NULL);
    CHECK(ble.acks == 1 && ble.acked_ts == SYNC_TS);
}

/* Ack-after-ingest: the ack is written only after the cloud returned 2xx, never before. */
/* ADR-019 step 1 (sample clock base): the hub writes the sample clock base once, at its first connection,
 * before it reads anything. A later poll does not write it again. */
static void test_sync_writes_base_once_at_first_connection(void)
{
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(!pairing_is_base_set(&p, SYNC_SID));
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];

    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_OK);
    CHECK(ble.base_writes == 1 && ble.base_val == SYNC_TS + 5u);
    CHECK(pairing_is_base_set(&p, SYNC_SID));
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_OK);
    CHECK(ble.base_writes == 1);                         /* written once, not again */
}

/* Base formula (ADR-019 step 1): base = hub_now - seq_now * 900. With seq_now 2 at hub time T0+50, base is T0-1750. */
static void test_sync_base_formula_uses_seq_now(void)
{
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    ble.seq_now = 2u;
    fake_clock_t clk = { SYNC_TS + 50u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 0;
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_NO_DATA);
    CHECK(ble.base_writes == 1 && ble.base_val == 1764998250u);

    /* A hub clock too early for the formula: nothing written. */
    hub_pairing_t q;
    pairing_init(&q);
    CHECK(pairing_add(&q, SYNC_SID) == PAIR_OK);
    fake_ble_t b2 = {0};
    strcpy(b2.peer, SYNC_SID);
    b2.seq_now = 2u;
    fake_clock_t c2 = { HUB_UNIX_TS_MIN + 100u };      /* now - 1800 is below the minimum */
    hub_port_t p2;
    setup_port(&p2, &b2, &c2);
    CHECK(hub_sync_poll_sensor(&p2, &c, &q, pairing_slot_of(&q, SYNC_SID), "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_NOT_SYNCED);
    CHECK(b2.base_writes == 0);

    /* A link error reading seq_now: retryable, base not set. */
    hub_pairing_t r;
    pairing_init(&r);
    CHECK(pairing_add(&r, SYNC_SID) == PAIR_OK);
    fake_ble_t b3 = {0};
    strcpy(b3.peer, SYNC_SID);
    b3.seq_ret = -1;
    fake_clock_t c3 = { SYNC_TS };
    hub_port_t p3;
    setup_port(&p3, &b3, &c3);
    sync_result_t rr = hub_sync_poll_sensor(&p3, &c, &r, pairing_slot_of(&r, SYNC_SID), "0.1.0-dev", scratch, sizeof scratch);
    CHECK(rr == SYNC_ERR_LINK && sync_is_retryable(rr));
    CHECK(!pairing_is_base_set(&r, SYNC_SID) && b3.base_writes == 0);
}

/* The sensor refuses a second base: not retryable, nothing is read or sent, and the store stays unset. */
static void test_sync_base_refused_is_not_retried(void)
{
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    ble.base_ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_BASE_REFUSED && !sync_is_retryable(r));
    CHECK(ble.reads == 0 && cloud.calls == 0 && ble.acks == 0);
    CHECK(!pairing_is_base_set(&p, SYNC_SID));
}

/* A link error on the base write is retryable: the base is not set, so the next poll writes it again. */
static void test_sync_base_link_error_is_retryable(void)
{
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    ble.base_ret = -1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_LINK && sync_is_retryable(r));
    CHECK(!pairing_is_base_set(&p, SYNC_SID) && cloud.calls == 0);
    ble.base_ret = 0;
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_OK);
    CHECK(ble.base_writes == 2 && pairing_is_base_set(&p, SYNC_SID));
}

/* No SNTP on the hub: the base cannot be chosen, so nothing is written and nothing is read. */
static void test_sync_base_needs_clock(void)
{
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { 0u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_NOT_SYNCED);
    CHECK(ble.base_writes == 0 && ble.reads == 0);
}

static void test_ack_only_after_ingest_succeeds(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    char scratch[512];

    /* 2xx: the ack is written after the post, and the cloud's last answer at that moment was 2xx. */
    setup_cloud_client(&c, &cloud, 200);
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_OK);
    CHECK(ble.acks == 1 && ble.status_at_ack == 200);

    /* Each refusal or failure: no ack, so the sensor keeps the sample. */
    int before = ble.acks;
    int codes[] = { 503, 400, 401, 403, -1 };
    for (size_t i = 0; i < sizeof codes / sizeof codes[0]; i++) {
        setup_cloud_client(&c, &cloud, codes[i]);
        sync_result_t r = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
        CHECK(r != SYNC_OK);
    }
    CHECK(ble.acks == before);                     /* no ack for any refused or failed post */
    CHECK(cloud.calls == 6);                       /* one 2xx, then five failures */
}

/* An ack that fails after a good post is a retryable error. The sample is read and sent again;
 * the cloud keys on (device, ts), so the resend is harmless. */
static void test_ack_failure_is_retryable(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    ble.ack_ret = -1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];
    sync_result_t r = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_LINK && sync_is_retryable(r));
    CHECK(cloud.calls == 1 && ble.acks == 1);
}

/* Nothing to send, a bad object, or no SNTP sync: nothing is posted and nothing is acked. */
static void test_sync_refuses_to_send_without_valid_data(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);

    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    char scratch[512];

    ble.ret = 0;                                   /* not in range, or no sample */
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_NO_DATA);

    ble.ret = -1;                                  /* link error */
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_LINK);

    ble.ret = 1;
    strcpy(ble.peer, "nw-000000000999");                  /* the bond is to another sensor */
    strcpy(ble.line, LINE_OK);
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_LINK);
    CHECK(cloud.calls == 0 && ble.acks == 0);             /* peer not the stored sensor: nothing sent */
    strcpy(ble.peer, SYNC_SID);
    strcpy(ble.line, "{\"v\":1,\"moisture_pct\":41}");   /* no ts */
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_LINK);

    strcpy(ble.line, LINE_OK);
    clk.now = 0;                                   /* no SNTP sync yet */
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_NOT_SYNCED);

    CHECK(cloud.calls == 0 && ble.acks == 0);      /* nothing reached the cloud or the sensor */
    CHECK(sync_is_retryable(SYNC_NO_DATA) && sync_is_retryable(SYNC_ERR_NOT_SYNCED));
}

/* ADR-019a decision 5: a 403 device_mismatch is refused, not retried, and not acked. */
static void test_sync_device_mismatch_is_refused_not_retried(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 403);
    char scratch[512];

    sync_result_t r = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(r == SYNC_ERR_DEVICE_MISMATCH);
    CHECK(!sync_is_retryable(r));
    CHECK(cloud.calls == 1 && ble.acks == 0);
    CHECK(pairing_is_paired(&p, SYNC_SID));        /* the store is not changed by a refusal */
}

static void test_sync_auth_and_transport_classes(void) {
    hub_pairing_t p;
    pairing_init(&p);
    CHECK(pairing_add(&p, SYNC_SID) == PAIR_OK);
    CHECK(pairing_set_base_set(&p, SYNC_SID, true) == PAIR_OK); /* base written at an earlier connection */
    int slot = pairing_slot_of(&p, SYNC_SID);
    fake_ble_t ble = {0};
    strcpy(ble.peer, SYNC_SID);
    fake_clock_t clk = { SYNC_TS + 5u };
    hub_port_t port;
    setup_port(&port, &ble, &clk);
    ble.ret = 1;
    strcpy(ble.line, LINE_OK);
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    char scratch[512];

    setup_cloud_client(&c, &cloud, 401);
    sync_result_t a = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(a == SYNC_ERR_AUTH && !sync_is_retryable(a));

    setup_cloud_client(&c, &cloud, 503);
    sync_result_t t = hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch);
    CHECK(t == SYNC_ERR_RETRY && sync_is_retryable(t));

    setup_cloud_client(&c, &cloud, 400);
    CHECK(hub_sync_poll_sensor(&port, &c, &p, slot, "0.1.0-dev", scratch, sizeof scratch) == SYNC_ERR_REJECTED);
}

/* Batch build: several samples go in one body per sensor, and the id is top-level only. */
static void test_sync_batch_of_samples_one_sensor_id(void) {
    fake_cloud_t cloud = {0};
    ingest_client_t c;
    setup_cloud_client(&c, &cloud, 200);
    hub_sample_t s[3] = {0};
    for (int i = 0; i < 3; i++) {
        s[i].ts = SYNC_TS + (uint32_t)i * 900u;
        s[i].r.moisture_present = true;
        s[i].r.moisture_centi = (40 + i) * 100;
    }
    char scratch[512];
    CHECK(hub_sync_post_batch(&c, SYNC_SID, s, 3, "reconnect", "0.1.0-dev", SYNC_TS + 2700u,
                              scratch, sizeof scratch) == SYNC_OK);
    CHECK(strstr(cloud.body, "\"trigger\":\"reconnect\"") != NULL);
    CHECK(strstr(strstr(cloud.body, "\"sensor_id\"") + 1, "\"sensor_id\"") == NULL);
    CHECK(strstr(cloud.body, "\"ts\":1765001800,\"moisture_pct\":42") != NULL);
    CHECK(hub_sync_post_batch(&c, NULL, s, 3, "scheduled", "0.1.0-dev", SYNC_TS, scratch, sizeof scratch) == SYNC_ERR_ARG);
    CHECK(hub_sync_post_batch(&c, "nw-0A1B2C3D4E5F", s, 3, "scheduled", "0.1.0-dev", SYNC_TS, scratch, sizeof scratch) == SYNC_ERR_ARG);
    CHECK(cloud.calls == 1);
}


/* ---- serial pair command + bonded pairing read (A-220, A-226, A-233, A-191) ---- */

typedef struct {
    int rc;                     /* pair_read_id result */
    char id[32];                /* what the peer returns (may be malformed) */
    int calls;
    int forgets;
} fake_pair_t;

static int fake_pair_read_id(void *ctx, char *id_out) {
    fake_pair_t *f = (fake_pair_t *)ctx;
    f->calls++;
    if (f->rc == 0) memcpy(id_out, f->id, HUB_SENSOR_ID_BUF); /* a hostile peer id may be unterminated */
    return f->rc;
}

static void fake_forget_bond(void *ctx) {
    ((fake_pair_t *)ctx)->forgets++;
}

static void setup_pair_port(hub_port_t *port, fake_pair_t *f) {
    memset(port, 0, sizeof *port);
    port->ble.pair_read_id = fake_pair_read_id;
    port->ble.forget_bond = fake_forget_bond;
    port->ble.ctx = f;
}

static void test_pair_cmd_pairs_and_bonds(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; int ev = 0;
    strcpy(f.id, P_ID_A);
    setup_pair_port(&port, &f);
    pairing_init(&p);
    CHECK(hub_pair_cmd_handle(&port, &p, "pair\r\n", reply, sizeof reply, &ev) == PCMD_OK);
    CHECK(strcmp(reply, "ok " P_ID_A) == 0);
    CHECK(ev == UI_EV_PAIR_DONE);
    CHECK(pairing_is_paired(&p, P_ID_A));
    CHECK(pairing_is_bonded(&p, P_ID_A));     /* A-191: stored as bonded */
    CHECK(f.calls == 1 && f.forgets == 0);
    CHECK(hub_pair_cmd_handle(&port, &p, "  pair ", reply, sizeof reply, NULL) == PCMD_ERR_DUPLICATE);
    CHECK(strcmp(reply, "err already_paired") == 0);
    CHECK(pairing_count(&p) == 1);
}

/* A-226: the id read from the peer is checked before it is stored; a bad id pairs nothing and drops the bond. */
static void test_pair_cmd_refuses_bad_peer_id(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; int ev = 0;
    const char *bad[] = {"", "nw-0A1B2C3D4E5F", "nw-0a1b2c3d4e5", "sensor-1", "nw-0a1b2c3d4e5f\"x"};
    setup_pair_port(&port, &f);
    pairing_init(&p);
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        memset(f.id, 0, sizeof f.id);
        strcpy(f.id, bad[i]);
        CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, &ev) == PCMD_ERR_BAD_ID);
        CHECK(strcmp(reply, "err bad_sensor_id") == 0);
        CHECK(ev == -1);
    }
    CHECK(f.forgets == (int)(sizeof bad / sizeof bad[0]));
    CHECK(pairing_count(&p) == 0);
    /* unterminated 16-byte id from a hostile peer: still refused, no overread */
    memset(f.id, 'a', HUB_SENSOR_ID_BUF);
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, &ev) == PCMD_ERR_BAD_ID);
}

/* A-191, A-233: a link that is not encrypted and bonded is refused, nothing is stored. */
static void test_pair_cmd_refuses_unbonded_link(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; int ev = 0;
    strcpy(f.id, P_ID_A);
    f.rc = 1;
    setup_pair_port(&port, &f);
    pairing_init(&p);
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, &ev) == PCMD_ERR_NOT_BONDED);
    CHECK(strcmp(reply, "err link_not_encrypted_or_bonded") == 0);
    CHECK(pairing_count(&p) == 0 && ev == -1);
}

static void test_pair_cmd_timeout_and_link_error(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; int ev = 0;
    setup_pair_port(&port, &f);
    pairing_init(&p);
    f.rc = 2;
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, &ev) == PCMD_ERR_TIMEOUT);
    CHECK(ev == UI_EV_PAIR_TIMEOUT);
    f.rc = -1;
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, &ev) == PCMD_ERR_LINK);
    CHECK(strcmp(reply, "err link_error") == 0 && ev == -1);
    CHECK(pairing_count(&p) == 0);
}

static void test_pair_cmd_full_drops_bond(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; char id[16];
    setup_pair_port(&port, &f);
    pairing_init(&p);
    for (unsigned i = 1; i <= HUB_MAX_SENSORS; i++) {
        snprintf(id, sizeof id, "nw-%012x", i);
        CHECK(pairing_add(&p, id) == PAIR_OK);
    }
    strcpy(f.id, P_ID_A);
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, NULL) == PCMD_ERR_FULL);
    CHECK(strcmp(reply, "err hub_full") == 0);
    CHECK(f.forgets == 1);
    CHECK(pairing_count(&p) == HUB_MAX_SENSORS && !pairing_is_paired(&p, P_ID_A));
}

static void test_pair_cmd_refuses_other_lines(void) {
    hub_port_t port; fake_pair_t f = {0}; hub_pairing_t p; char reply[64]; char longline[80];
    strcpy(f.id, P_ID_A);
    setup_pair_port(&port, &f);
    pairing_init(&p);
    const char *other[] = {"", "pairx", "PAIR", "pair nw-0a1b2c3d4e5f", "unpair", "pai"};
    for (size_t i = 0; i < sizeof other / sizeof other[0]; i++) {
        CHECK(hub_pair_cmd_handle(&port, &p, other[i], reply, sizeof reply, NULL) == PCMD_ERR_UNKNOWN);
        CHECK(strcmp(reply, "err unknown_command") == 0);
    }
    memset(longline, ' ', sizeof longline - 1);
    longline[sizeof longline - 1] = '\0';
    memcpy(longline + 70, "pair", 4);
    CHECK(hub_pair_cmd_handle(&port, &p, longline, reply, sizeof reply, NULL) == PCMD_ERR_UNKNOWN);
    CHECK(f.calls == 0 && pairing_count(&p) == 0);       /* no BLE activity for a refused line */
    CHECK(hub_pair_cmd_handle(NULL, &p, "pair", reply, sizeof reply, NULL) == PCMD_ERR_ARG);
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, 8, NULL) == PCMD_ERR_ARG);
    port.ble.pair_read_id = NULL;
    CHECK(hub_pair_cmd_handle(&port, &p, "pair", reply, sizeof reply, NULL) == PCMD_ERR_NO_ADAPTER);
}

int main(void) {
    test_pair_serial_baud_is_115200();
    test_pairing_add_and_remove();
    test_pairing_stores_nw_id_and_posts_it();
    test_pairing_refuses_bad_format();
    test_pairing_rejects_full();
    test_pairing_bonded_flag();
    test_poll_interval();
    test_poll_order_and_disable();
    test_poll_wraparound();
    test_json_null_not_zero();
    test_json_rh_and_forecast();
    test_json_full_and_partial();
    test_json_only_schema_keys();
    test_json_rejects_bad_input();
    test_json_refuses_before_sntp_sync();
    test_json_sample_count_bounds();
    test_json_sensor_id_on_every_hub_post();
    test_forecast_thresholds();
    test_forecast_missing_is_unknown();
    test_touch_transitions();
    test_touch_ignores_irrelevant_events();
    test_ui_null_shows_no_data_not_zero();
    test_ingest_refuses_plain_http();
    test_report_post_refuses_plain_http();
    test_ingest_post_over_tls_interface();
    test_ingest_token_required();
    test_link_parse_hub_mqtt_object();
    test_link_parse_null_is_absent_not_zero();
    test_link_parse_refuses_bad_objects();
    test_link_parse_length_limit();
    test_ingest_status_mapping();
    test_sync_poll_posts_sensor_id_then_acks();
    test_ack_only_after_ingest_succeeds();
    test_ack_failure_is_retryable();
    test_sync_refuses_to_send_without_valid_data();
    test_sync_device_mismatch_is_refused_not_retried();
    test_sync_auth_and_transport_classes();
    test_sync_batch_of_samples_one_sensor_id();
    test_sync_writes_base_once_at_first_connection();
    test_sync_base_refused_is_not_retried();
    test_sync_base_link_error_is_retryable();
    test_sync_base_needs_clock();
    test_sync_base_formula_uses_seq_now();

    test_pair_cmd_pairs_and_bonds();
    test_pair_cmd_refuses_bad_peer_id();
    test_pair_cmd_refuses_unbonded_link();
    test_pair_cmd_timeout_and_link_error();
    test_pair_cmd_full_drops_bond();
    test_pair_cmd_refuses_other_lines();

    printf("hub host tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
