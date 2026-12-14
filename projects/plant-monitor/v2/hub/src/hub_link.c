#include "hub_link.h"

#include <stdbool.h>
#include <string.h>

#include "hub_pairing.h"
#include "hub_sensor_id.h"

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

/* A key or string value: no escapes are sent by the sensor, so a backslash is refused. */
static bool read_string(cursor_t *c, const char **start, size_t *len) {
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

/* Integer of up to 9 digits, optional minus. */
static bool read_int(cursor_t *c, int32_t *out) {
    bool neg = *c->p == '-';
    if (neg) c->p++;
    int64_t v = 0;
    int digits = 0;
    while (*c->p >= '0' && *c->p <= '9') {
        v = v * 10 + (*c->p - '0');
        c->p++;
        if (++digits > 9) return false;
    }
    if (digits == 0) return false;
    *out = (int32_t)(neg ? -v : v);
    return true;
}

/* Decimal with at most two places, returned in hundredths: "21.4" -> 2140, "-3" -> -300. */
static bool read_centi(cursor_t *c, int32_t *out) {
    bool neg = *c->p == '-';
    if (neg) c->p++;
    int64_t whole = 0;
    int digits = 0;
    while (*c->p >= '0' && *c->p <= '9') {
        whole = whole * 10 + (*c->p - '0');
        c->p++;
        if (++digits > 4) return false;
    }
    if (digits == 0) return false;
    int64_t frac = 0;
    if (*c->p == '.') {
        c->p++;
        int fd = 0;
        while (*c->p >= '0' && *c->p <= '9') {
            if (fd >= 2) return false;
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

int hub_link_parse(const char *line, hub_readings_t *out, char *sensor_id_out, size_t sensor_id_cap) {
    if (!line || !out || !sensor_id_out || sensor_id_cap < HUB_SENSOR_ID_BUF) return -1;
    if (strlen(line) > HUB_LINK_MAX_BYTES) return -1;
    memset(out, 0, sizeof *out);
    sensor_id_out[0] = '\0';

    cursor_t c = { line };
    if (!eat(&c, '{')) return -1;
    skip_ws(&c);
    if (*c.p == '}') return -1; /* no sensor_id */
    for (;;) {
        const char *k;
        size_t kn;
        if (!read_string(&c, &k, &kn) || !eat(&c, ':')) return -1;
        skip_ws(&c);
        bool is_null = strncmp(c.p, "null", 4) == 0;
        if (is_null) {
            c.p += 4; /* absent: the field stays not present, never 0 */
        } else if (key_is(k, kn, "sensor_id")) {
            const char *v;
            size_t vn;
            if (!read_string(&c, &v, &vn) || vn >= HUB_SENSOR_ID_BUF) return -1;
            memcpy(sensor_id_out, v, vn);
            sensor_id_out[vn] = '\0';
        } else if (key_is(k, kn, "temp_c")) {
            if (!read_centi(&c, &out->temp_centi_c)) return -1;
            out->temp_present = true;
        } else if (key_is(k, kn, "moisture_pct") || key_is(k, kn, "moisture_raw") ||
                   key_is(k, kn, "rh_pct") || key_is(k, kn, "lux") || key_is(k, kn, "vbat_mv")) {
            int32_t v;
            if (!read_int(&c, &v)) return -1;
            if (key_is(k, kn, "moisture_pct")) { out->moisture_pct = v; out->moisture_present = true; }
            else if (key_is(k, kn, "rh_pct")) { out->rh_pct = v; out->rh_present = true; }
            else if (key_is(k, kn, "lux")) { out->lux = v; out->lux_present = true; }
            else if (key_is(k, kn, "vbat_mv")) { out->vbat_mv = v; out->vbat_present = true; }
            /* moisture_raw: sent by the sensor, not carried in the hub report (ADR-019a decision 3) */
        } else {
            return -1; /* unknown key: refuse, the contract is fixed */
        }
        if (eat(&c, ',')) continue;
        if (eat(&c, '}')) break;
        return -1;
    }
    skip_ws(&c);
    if (*c.p != '\0') return -1;
    return report_sensor_id_ok(sensor_id_out) ? 0 : -1;
}
