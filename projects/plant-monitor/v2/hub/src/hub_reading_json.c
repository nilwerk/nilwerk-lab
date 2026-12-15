#include "hub_reading_json.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "hub_sensor_id.h"

/* Appends formatted text. Invariant: *len < cap after every success, so cap - *len >= 1. */
static bool put(char *buf, size_t cap, size_t *len, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf + *len, cap - *len, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= cap - *len) return false;
    *len += (size_t)n;
    return true;
}

static bool trigger_ok(const char *t) {
    return t && (strcmp(t, "scheduled") == 0 || strcmp(t, "critical") == 0 ||
                 strcmp(t, "reconnect") == 0);
}

/* fw is written without escaping, so only characters that need no escaping are allowed. */
static bool fw_ok(const char *fw) {
    size_t n = fw ? strlen(fw) : 0;
    if (n == 0 || n > HUB_FW_MAX) return false;
    for (size_t i = 0; i < n; i++) {
        char c = fw[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '-' || c == '_' || c == '.';
        if (!ok) return false;
    }
    return true;
}

/* Writes ,"key":value, or ,"key":null when the reading is missing. */
static bool put_int_field(char *buf, size_t cap, size_t *len, const char *key, bool present,
                          int32_t v) {
    if (!present) return put(buf, cap, len, ",\"%s\":null", key);
    return put(buf, cap, len, ",\"%s\":%" PRId32, key, v);
}

/* Fixed two decimals from an integer in hundredths, no float formatting. */
static bool put_centi_field(char *buf, size_t cap, size_t *len, const char *key, bool present,
                            int32_t centi) {
    if (!present) return put(buf, cap, len, ",\"%s\":null", key);
    int64_t u = centi < 0 ? -(int64_t)centi : (int64_t)centi;
    return put(buf, cap, len, ",\"%s\":%s%" PRId64 ".%02" PRId64, key, centi < 0 ? "-" : "",
               u / 100, u % 100);
}

/* Number in hundredths with the fewest decimals: 4100 -> "41", 4120 -> "41.2", 4125 -> "41.25". */
static bool put_dec_field(char *buf, size_t cap, size_t *len, const char *key, bool present,
                          int32_t centi) {
    if (!present) return put(buf, cap, len, ",\"%s\":null", key);
    int64_t u = centi < 0 ? -(int64_t)centi : (int64_t)centi;
    const char *sign = centi < 0 ? "-" : "";
    int64_t ip = u / 100, fp = u % 100;
    if (fp == 0) return put(buf, cap, len, ",\"%s\":%s%" PRId64, key, sign, ip);
    if (fp % 10 == 0) return put(buf, cap, len, ",\"%s\":%s%" PRId64 ".%" PRId64, key, sign, ip, fp / 10);
    return put(buf, cap, len, ",\"%s\":%s%" PRId64 ".%02" PRId64, key, sign, ip, fp);
}

static bool put_sample(char *buf, size_t cap, size_t *len, const hub_sample_t *s) {
    return put(buf, cap, len, "{\"ts\":%" PRIu32, s->ts) &&
           put_dec_field(buf, cap, len, "moisture_pct", s->r.moisture_present, s->r.moisture_centi) &&
           put_centi_field(buf, cap, len, "temp_c", s->r.temp_present, s->r.temp_centi_c) &&
           put_dec_field(buf, cap, len, "rh_pct", s->r.rh_present, s->r.rh_centi) &&
           put_dec_field(buf, cap, len, "lux", s->r.lux_present, s->r.lux_centi) &&
           put_int_field(buf, cap, len, "vbat_mv", s->r.vbat_present, s->r.vbat_mv) &&
           put(buf, cap, len, "}");
}

int report_json_encode(char *buf, size_t cap, const hub_report_t *rep) {
    size_t len = 0;
    if (!buf || cap == 0 || !rep || !rep->samples) return -1;
    if (rep->n_samples == 0 || rep->n_samples > HUB_REPORT_MAX_SAMPLES) return -1;
    if (!trigger_ok(rep->trigger) || !fw_ok(rep->fw)) return -1;
    if (!report_sensor_id_ok(rep->sensor_id)) return -1; /* A-203: hub posts always name the sensor */
    if (rep->sent_at < HUB_UNIX_TS_MIN) return -1; /* no SNTP sync yet: keep buffering */
    for (size_t i = 0; i < rep->n_samples; i++) {
        if (rep->samples[i].ts < HUB_UNIX_TS_MIN) return -1;
    }
    if (rep->forecast_present && (rep->forecast_h < 0 || rep->forecast_h > 72)) return -1;
    buf[0] = '\0';
    bool ok = put(buf, cap, &len, "{\"v\":%d,\"sent_at\":%" PRIu32 ",\"trigger\":\"%s\","
                                  "\"fw\":\"%s\",\"sensor_id\":\"%s\"",
                  HUB_REPORT_SCHEMA_VERSION, rep->sent_at, rep->trigger, rep->fw, rep->sensor_id);
    ok = ok && put_int_field(buf, cap, &len, "forecast_h", rep->forecast_present, rep->forecast_h);
    ok = ok && put(buf, cap, &len, ",\"samples\":[");
    for (size_t i = 0; ok && i < rep->n_samples; i++) {
        if (i > 0) ok = put(buf, cap, &len, ",");
        if (ok) ok = put_sample(buf, cap, &len, &rep->samples[i]);
    }
    ok = ok && put(buf, cap, &len, "]}");
    return ok ? (int)len : -1;
}
