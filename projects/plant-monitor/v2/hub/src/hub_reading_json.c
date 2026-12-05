#include "hub_reading_json.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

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

static bool device_id_ok(const char *id) {
    size_t n = id ? strlen(id) : 0;
    if (n == 0 || n > HUB_DEVICE_ID_MAX) return false;
    for (size_t i = 0; i < n; i++) {
        char c = id[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '-' || c == '_';
        if (!ok) return false;
    }
    return true;
}

static bool put_int_field(char *buf, size_t cap, size_t *len, const char *key, bool present,
                          int32_t v) {
    if (!present) return put(buf, cap, len, "\"%s\":null", key);
    return put(buf, cap, len, "\"%s\":%" PRId32, key, v);
}

/* Fixed two decimals from an integer in hundredths, no float formatting. */
static bool put_centi_field(char *buf, size_t cap, size_t *len, const char *key, bool present,
                            int32_t centi) {
    if (!present) return put(buf, cap, len, "\"%s\":null", key);
    int64_t u = centi < 0 ? -(int64_t)centi : (int64_t)centi;
    return put(buf, cap, len, "\"%s\":%s%" PRId64 ".%02" PRId64, key, centi < 0 ? "-" : "",
               u / 100, u % 100);
}

int reading_json_encode(char *buf, size_t cap, const char *device_id, uint32_t seq,
                        uint32_t uptime_s, const hub_readings_t *r) {
    size_t len = 0;
    if (!buf || cap == 0 || !r || !device_id_ok(device_id)) return -1;
    buf[0] = '\0';
    bool ok =
        put(buf, cap, &len,
            "{\"schema_version\":%d,\"device_id\":\"%s\",\"seq\":%" PRIu32 ",\"uptime_s\":%" PRIu32
            ",\"readings\":{",
            HUB_READING_SCHEMA_VERSION, device_id, seq, uptime_s) &&
        put_int_field(buf, cap, &len, "moisture_pct", r->moisture_present, r->moisture_pct) &&
        put(buf, cap, &len, ",") &&
        put_centi_field(buf, cap, &len, "temp_c", r->temp_present, r->temp_centi_c) &&
        put(buf, cap, &len, ",") &&
        put_int_field(buf, cap, &len, "lux", r->lux_present, r->lux) &&
        put(buf, cap, &len, ",") &&
        put_int_field(buf, cap, &len, "vbat_mv", r->vbat_present, r->vbat_mv) &&
        put(buf, cap, &len, "}}");
    return ok ? (int)len : -1;
}
