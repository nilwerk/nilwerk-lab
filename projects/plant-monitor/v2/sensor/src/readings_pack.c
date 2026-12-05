/* V2 plant sensor: readings packing. See readings_pack.h for the contract. */
#include "readings_pack.h"

#include <string.h>

/* Append-only writer over a local buffer. Sets ok=false on overflow and stops. */
typedef struct {
    char *p;
    size_t left;
    bool ok;
} wr_t;

static void w_ch(wr_t *w, char c)
{
    if (!w->ok) {
        return;
    }
    if (w->left == 0) {
        w->ok = false;
        return;
    }
    *w->p++ = c;
    w->left--;
}

static void w_str(wr_t *w, const char *s)
{
    while (*s != '\0') {
        w_ch(w, *s++);
    }
}

static void w_u32(wr_t *w, uint32_t v)
{
    char tmp[10];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    while (n > 0) {
        w_ch(w, tmp[--n]);
    }
}

static void w_i32(wr_t *w, int32_t v)
{
    if (v < 0) {
        w_ch(w, '-');
        w_u32(w, (uint32_t)(-(int64_t)v));
    } else {
        w_u32(w, (uint32_t)v);
    }
}

/* Writes tenths of a degree as d.d (one decimal, sign kept for -0.x). */
static void w_tenths(wr_t *w, int32_t t)
{
    if (t < 0) {
        w_ch(w, '-');
        t = -t;
    }
    w_u32(w, (uint32_t)t / 10u);
    w_ch(w, '.');
    w_ch(w, (char)('0' + (t % 10)));
}

static bool device_id_ok(const char *id)
{
    size_t n = 0;
    if (id == NULL) {
        return false;
    }
    for (; id[n] != '\0'; n++) {
        char c = id[n];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '-';
        if (!ok || n >= NWR_DEVICE_ID_MAX) {
            return false;
        }
    }
    return n > 0;
}

/*
 * FR-D01 (owner, 5 Dec): an out-of-range reading drops only that reading. Its
 * valid flag is cleared, so it is packed as JSON null (never 0). The other
 * readings in the line are kept.
 */
static void drop_out_of_range(nwr_readings_t *r)
{
    if (r->soil_valid && (r->soil_moisture_pct < 0 || r->soil_moisture_pct > 100)) {
        r->soil_valid = false;
    }
    if (r->light_valid && r->light_lux > 200000u) {
        r->light_valid = false;
    }
    if (r->temp_valid && (r->temperature_tenths < -400 || r->temperature_tenths > 850)) {
        r->temp_valid = false;
    }
}

int nwr_pack_line_limit(const nwr_message_t *msg, char *out, size_t out_cap, size_t max_bytes)
{
    /* Staging buffer: the limit is at most NWR_MAX_LINE_BYTES, plus the NUL. */
    char stage[NWR_MAX_LINE_BYTES + 1];
    wr_t w;
    size_t len;
    nwr_readings_t r;

    if (msg == NULL || out == NULL || out_cap == 0u || max_bytes == 0u ||
        max_bytes > NWR_MAX_LINE_BYTES || !device_id_ok(msg->device_id)) {
        return NWR_ERR_ARG;
    }
    r = msg->readings;
    drop_out_of_range(&r);

    w.p = stage;
    w.left = max_bytes;
    w.ok = true;

    w_str(&w, "{\"schema_version\":");
    w_u32(&w, NWR_SCHEMA_VERSION);
    w_str(&w, ",\"device_id\":\"");
    w_str(&w, msg->device_id);
    w_str(&w, "\",\"seq\":");
    w_u32(&w, msg->seq);
    w_str(&w, ",\"uptime_s\":");
    w_u32(&w, msg->uptime_s);
    w_str(&w, ",\"readings\":{\"soil_moisture_pct\":");
    if (r.soil_valid) {
        w_i32(&w, r.soil_moisture_pct);
    } else {
        w_str(&w, "null");
    }
    w_str(&w, ",\"light_lux\":");
    if (r.light_valid) {
        w_u32(&w, r.light_lux);
    } else {
        w_str(&w, "null");
    }
    w_str(&w, ",\"temperature_c\":");
    if (r.temp_valid) {
        w_tenths(&w, r.temperature_tenths);
    } else {
        w_str(&w, "null");
    }
    w_str(&w, "}}");
    w_ch(&w, '\n');

    if (!w.ok) {
        return NWR_ERR_TOO_LONG;
    }
    len = (size_t)(w.p - stage);
    if (len + 1u > out_cap) {
        return NWR_ERR_TOO_LONG;
    }
    memcpy(out, stage, len);
    out[len] = '\0';
    return (int)len;
}

int nwr_pack_line(const nwr_message_t *msg, char *out, size_t out_cap)
{
    return nwr_pack_line_limit(msg, out, out_cap, NWR_MAX_LINE_BYTES);
}
