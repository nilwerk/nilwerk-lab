#include "hub_link.h"

#include <stdbool.h>
#include <string.h>

typedef struct {
    const char *p;
} cursor_t;

static void skip_ws(cursor_t *c) {
    while (*c->p == ' ' || *c->p == '\t' || *c->p == '\r' || *c->p == '\n') c->p++;
}

static bool eat(cursor_t *c, char ch) {
    skip_ws(c);
    if (*c->p != ch) return false;
    c->p++;
    return true;
}

/* A key: no escapes are sent, so a backslash is refused. */
static bool read_key(cursor_t *c, const char **start, size_t *len) {
    skip_ws(c);
    if (*c->p != '"') return false;
    c->p++;
    *start = c->p;
    while (*c->p != '"') {
        if (*c->p == '\0' || *c->p == '\\') return false;
        c->p++;
    }
    *len = (size_t)(c->p - *start);
    c->p++;
    return true;
}

/* Integer, up to 10 digits, optional minus. */
static bool read_int(cursor_t *c, int64_t *out) {
    bool neg = *c->p == '-';
    if (neg) c->p++;
    int64_t v = 0;
    int digits = 0;
    while (*c->p >= '0' && *c->p <= '9') {
        v = v * 10 + (*c->p - '0');
        c->p++;
        if (++digits > 10) return false;
    }
    if (digits == 0) return false;
    *out = neg ? -v : v;
    return true;
}

/* Decimal with at most two places, in hundredths: 41.2 -> 4120, 21 -> 2100, -3 -> -300. */
static bool read_centi(cursor_t *c, int32_t *out) {
    bool neg = *c->p == '-';
    if (neg) c->p++;
    int64_t whole = 0;
    int digits = 0;
    while (*c->p >= '0' && *c->p <= '9') {
        whole = whole * 10 + (*c->p - '0');
        c->p++;
        if (++digits > 6) return false;
    }
    if (digits == 0) return false;
    int64_t frac = 0;
    if (*c->p == '.') {
        c->p++;
        int fd = 0;
        while (*c->p >= '0' && *c->p <= '9') {
            if (fd >= 2) return false; /* more than two decimals: refused, not rounded */
            frac = frac * 10 + (*c->p - '0');
            c->p++;
            fd++;
        }
        if (fd == 0) return false;
        if (fd == 1) frac *= 10;
    }
    int64_t v = whole * 100 + frac;
    *out = (int32_t)(neg ? -v : v);
    return true;
}

static bool key_is(const char *k, size_t n, const char *name) {
    return strlen(name) == n && memcmp(k, name, n) == 0;
}

int hub_link_parse(const char *line, uint32_t *ts_out, hub_readings_t *out) {
    if (!line || !ts_out || !out) return -1;
    if (strlen(line) > HUB_LINK_MAX_BYTES) return -1;
    memset(out, 0, sizeof *out);
    *ts_out = 0;

    cursor_t c = { line };
    bool have_v = false, have_ts = false;
    if (!eat(&c, '{')) return -1;
    skip_ws(&c);
    if (*c.p == '}') return -1;
    for (;;) {
        const char *k;
        size_t kn;
        if (!read_key(&c, &k, &kn) || !eat(&c, ':')) return -1;
        skip_ws(&c);
        if (strncmp(c.p, "null", 4) == 0) {
            c.p += 4; /* absent: the field stays not present, never 0 */
            if (key_is(k, kn, "v") || key_is(k, kn, "ts")) return -1; /* required, cannot be null */
            if (!(key_is(k, kn, "moisture_pct") || key_is(k, kn, "moisture_raw") || key_is(k, kn, "temp_c") ||
                  key_is(k, kn, "rh_pct") || key_is(k, kn, "lux") || key_is(k, kn, "vbat_mv")))
                return -1;
        } else if (key_is(k, kn, "v")) {
            int64_t v;
            if (!read_int(&c, &v) || v != 1) return -1;
            have_v = true;
        } else if (key_is(k, kn, "ts")) {
            int64_t t;
            if (!read_int(&c, &t) || t < 0 || t > 0xFFFFFFFFLL) return -1;
            *ts_out = (uint32_t)t;
            have_ts = true;
        } else if (key_is(k, kn, "moisture_pct")) {
            if (!read_centi(&c, &out->moisture_centi)) return -1;
            out->moisture_present = true;
        } else if (key_is(k, kn, "rh_pct")) {
            if (!read_centi(&c, &out->rh_centi)) return -1;
            out->rh_present = true;
        } else if (key_is(k, kn, "lux")) {
            if (!read_centi(&c, &out->lux_centi)) return -1;
            out->lux_present = true;
        } else if (key_is(k, kn, "temp_c")) {
            if (!read_centi(&c, &out->temp_centi_c)) return -1;
            out->temp_present = true;
        } else if (key_is(k, kn, "vbat_mv")) {
            int64_t v;
            if (!read_int(&c, &v) || v < 0 || v > 100000) return -1;
            out->vbat_mv = (int32_t)v;
            out->vbat_present = true;
        } else if (key_is(k, kn, "moisture_raw")) {
            int64_t v; /* sent for retraining; not carried in the hub report */
            if (!read_int(&c, &v)) return -1;
        } else {
            return -1; /* unknown key, including sensor_id and forecast_h: the object is fixed */
        }
        if (eat(&c, ',')) continue;
        if (eat(&c, '}')) break;
        return -1;
    }
    skip_ws(&c);
    if (*c.p != '\0') return -1;
    return (have_v && have_ts) ? 0 : -1;
}
