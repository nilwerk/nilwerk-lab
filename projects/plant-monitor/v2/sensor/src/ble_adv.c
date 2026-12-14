/* V2 plant sensor: hub-mqtt readings object. See ble_adv.h for the contract. */
#include "ble_adv.h"

#include <string.h>

/* Append-only writer over a local buffer. Sets ok=false on overflow and stops. */
typedef struct {
    char *p;
    size_t left;
    bool ok;
} adv_wr_t;

static void a_ch(adv_wr_t *w, char c)
{
    if (!w->ok) {
        return;
    }
    if (w->left == 0u) {
        w->ok = false;
        return;
    }
    *w->p++ = c;
    w->left--;
}

static void a_str(adv_wr_t *w, const char *s)
{
    while (*s != '\0') {
        a_ch(w, *s++);
    }
}

static void a_u32(adv_wr_t *w, uint32_t v)
{
    char tmp[10];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    while (n > 0) {
        a_ch(w, tmp[--n]);
    }
}

static void a_i32(adv_wr_t *w, int32_t v)
{
    if (v < 0) {
        a_ch(w, '-');
        a_u32(w, (uint32_t)(-(int64_t)v));
    } else {
        a_u32(w, (uint32_t)v);
    }
}

/* Tenths of a degree as d.d (one decimal, sign kept for -0.x). */
static void a_tenths(adv_wr_t *w, int32_t t)
{
    if (t < 0) {
        a_ch(w, '-');
        t = -t;
    }
    a_u32(w, (uint32_t)t / 10u);
    a_ch(w, '.');
    a_u32(w, (uint32_t)t % 10u);
}

static void a_int_field(adv_wr_t *w, const char *key, bool valid, int32_t v)
{
    a_str(w, ",\"");
    a_str(w, key);
    a_str(w, "\":");
    if (valid) {
        a_i32(w, v);
    } else {
        a_str(w, "null");
    }
}

int ble_adv_pack(const ble_adv_msg_t *msg, char *out, size_t out_cap)
{
    adv_wr_t w;
    const ble_adv_values_t *v;
    size_t len;

    if (msg == NULL || out == NULL || out_cap == 0u || msg->ts == 0u) {
        return NWR_ADV_ERR_ARG;
    }
    v = &msg->values;
    w.p = out;
    w.left = out_cap - 1u; /* keep room for the NUL */
    w.ok = true;

    a_str(&w, "{\"v\":1,\"ts\":");
    a_u32(&w, msg->ts);
    a_int_field(&w, "moisture_pct", v->moisture_pct_valid, v->moisture_pct);
    a_str(&w, ",\"moisture_raw\":");
    if (v->moisture_raw_valid) {
        a_u32(&w, v->moisture_raw);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",\"temp_c\":");
    if (v->temp_c_valid) {
        a_tenths(&w, v->temp_tenths);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",\"rh_pct\":");
    if (v->rh_pct_valid) {
        a_u32(&w, v->rh_pct);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",\"lux\":");
    if (v->lux_valid) {
        a_u32(&w, v->lux);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",\"vbat_mv\":");
    if (v->vbat_mv_valid) {
        a_u32(&w, v->vbat_mv);
    } else {
        a_str(&w, "null");
    }
    a_ch(&w, '}');
    if (!w.ok) {
        return NWR_ADV_ERR_TOO_LONG;
    }
    *w.p = '\0';
    len = (size_t)(w.p - out);
    if (len > NWR_READING_MAX_BYTES) {
        return NWR_ADV_ERR_TOO_LONG;
    }
    return (int)len;
}
