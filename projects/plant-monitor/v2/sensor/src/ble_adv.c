/* V2 plant sensor: BLE readings advertisement. See ble_adv.h for the contract. */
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
    a_ch(w, (char)('0' + (t % 10)));
}

/* "nw-" followed by exactly 12 lower-case hex digits (ADR-019a decision 2). */
static bool sensor_id_ok(const char *id)
{
    size_t i;
    if (id == NULL || strlen(id) != NWR_SENSOR_ID_LEN) {
        return false;
    }
    if (id[0] != 'n' || id[1] != 'w' || id[2] != '-') {
        return false;
    }
    for (i = 3u; i < NWR_SENSOR_ID_LEN; i++) {
        char c = id[i];
        bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!hex) {
            return false;
        }
    }
    return true;
}

static void a_key_u32(adv_wr_t *w, const char *key, bool valid, uint32_t v)
{
    a_str(w, key);
    if (valid) {
        a_u32(w, v);
    } else {
        a_str(w, "null");
    }
}

int ble_adv_pack(const ble_adv_msg_t *msg, char *out, size_t out_cap)
{
    /* Staging buffer: the payload is at most NWR_ADV_MAX_BYTES, plus the NUL. */
    char stage[NWR_ADV_MAX_BYTES + 1];
    adv_wr_t w;
    size_t len;
    const ble_adv_values_t *v;

    if (msg == NULL || out == NULL || out_cap == 0u || !sensor_id_ok(msg->sensor_id)) {
        return NWR_ADV_ERR_ARG;
    }
    v = &msg->values;

    w.p = stage;
    w.left = NWR_ADV_MAX_BYTES;
    w.ok = true;

    a_str(&w, "{\"sensor_id\":\"");
    a_str(&w, msg->sensor_id);
    a_str(&w, "\",\"moisture_pct\":");
    if (v->moisture_pct_valid) {
        a_i32(&w, v->moisture_pct);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",");
    a_key_u32(&w, "\"moisture_raw\":", v->moisture_raw_valid, v->moisture_raw);
    a_str(&w, ",\"temp_c\":");
    if (v->temp_c_valid) {
        a_tenths(&w, v->temp_tenths);
    } else {
        a_str(&w, "null");
    }
    a_str(&w, ",");
    a_key_u32(&w, "\"rh_pct\":", v->rh_pct_valid, v->rh_pct);
    a_str(&w, ",");
    a_key_u32(&w, "\"lux\":", v->lux_valid, v->lux);
    a_str(&w, ",");
    a_key_u32(&w, "\"vbat_mv\":", v->vbat_mv_valid, v->vbat_mv);
    a_ch(&w, '}');

    if (!w.ok) {
        return NWR_ADV_ERR_TOO_LONG;
    }
    len = (size_t)(w.p - stage);
    if (len + 1u > out_cap) {
        return NWR_ADV_ERR_TOO_LONG;
    }
    memcpy(out, stage, len);
    out[len] = '\0';
    return (int)len;
}

int ble_adv_publish(const ble_adv_transport_t *t, const ble_adv_msg_t *msg)
{
    char buf[NWR_ADV_MAX_BYTES + 1];
    int n;

    if (t == NULL || t->set_adv_data == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    n = ble_adv_pack(msg, buf, sizeof buf);
    if (n < 0) {
        return n;
    }
    if (t->set_adv_data(t->ctx, buf, (size_t)n) != 0) {
        return NWR_ADV_ERR_TRANSPORT;
    }
    return n;
}
