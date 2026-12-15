#include "sensor_cycle.h"

#include <string.h>

static bool link_ok(const sensor_link_t *link)
{
    return link != NULL && link->bonded && link->encrypted;
}

int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, sensor_store_t *store)
{
    sample_t s;
    ble_adv_values_t values;
    int rc;

    if (src == NULL || src->read == NULL || buf == NULL || store == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    memset(&values, 0, sizeof values); /* every *_valid starts false: null, never 0 */
    rc = src->read(src->ctx, &values);
    if (rc < 0) {
        return rc;
    }
    s.seq = store->seq;                /* the seq this sample gets */
    if (sensor_seq_advance(store) != 0) {
        return NWR_ADV_ERR_ARG;        /* seq not saved: no sample stored, the seq is not used */
    }
    s.values = values;
    return sample_buffer_push(buf, &s) == 0 ? 0 : NWR_ADV_ERR_ARG;
}

int sensor_readings_read(const sensor_link_t *link, const sensor_store_t *store, const sample_buffer_t *buf,
                         char *out, size_t cap)
{
    sample_t s;
    ble_adv_msg_t msg;

    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    if (store == NULL || buf == NULL || out == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    if (sample_buffer_oldest(buf, &s) == 0) {
        return 0;
    }
    msg.ts = sensor_ts_of_seq(store, s.seq);
    if (msg.ts == 0u) {
        return 0;                      /* no base from the hub yet: nothing to serve */
    }
    msg.values = s.values;
    return ble_adv_pack(&msg, out, cap);
}

int sensor_readings_seq_now(const sensor_link_t *link, const sensor_store_t *store, uint32_t *seq_now)
{
    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    if (store == NULL || seq_now == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    *seq_now = store->seq;
    return 0;
}

int sensor_readings_write_base(const sensor_link_t *link, sensor_store_t *store, uint32_t base)
{
    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    return sensor_base_write(store, base);
}

int sensor_readings_ack(const sensor_link_t *link, const sensor_store_t *store, sample_buffer_t *buf, uint32_t ts)
{
    uint32_t seq;
    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    if (store == NULL || buf == NULL || store->base == 0u || ts < store->base) {
        return 0;                      /* nothing can be held under this ts */
    }
    if ((ts - store->base) % SENSOR_SAMPLE_PERIOD_S != 0u) {
        return 0;
    }
    seq = (ts - store->base) / SENSOR_SAMPLE_PERIOD_S;
    return (int)sample_buffer_ack_seq(buf, seq);
}
