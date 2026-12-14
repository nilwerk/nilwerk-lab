#include "sensor_cycle.h"

#include <string.h>

int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, sensor_store_t *store)
{
    sample_t s;
    int rc;

    if (src == NULL || src->read == NULL || buf == NULL || store == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    s.ts = sensor_sample_ts(store);
    if (s.ts == 0u) {
        return NWR_ADV_ERR_ARG; /* no base from the hub yet: the sensor has no time */
    }
    memset(&s.values, 0, sizeof s.values); /* every *_valid starts false: null, never 0 */
    rc = src->read(src->ctx, &s.values);
    if (rc < 0) {
        return rc;
    }
    if (sensor_seq_advance(store) != 0) {
        return NWR_ADV_ERR_ARG; /* seq not saved: no sample stored, so the ts is not used */
    }
    return sample_buffer_push(buf, &s) == 0 ? 0 : NWR_ADV_ERR_ARG;
}

static bool link_ok(const sensor_link_t *link)
{
    return link != NULL && link->bonded && link->encrypted;
}

int sensor_readings_write_base(const sensor_link_t *link, sensor_store_t *store, uint32_t base)
{
    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    return sensor_base_write(store, base);
}

int sensor_readings_read(const sensor_link_t *link, const sample_buffer_t *buf, char *out, size_t cap)
{
    sample_t s;
    ble_adv_msg_t msg;

    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    if (buf == NULL || out == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    if (sample_buffer_oldest(buf, &s) == 0) {
        return 0;
    }
    msg.ts = s.ts;
    msg.values = s.values;
    return ble_adv_pack(&msg, out, cap);
}

int sensor_readings_ack(const sensor_link_t *link, sample_buffer_t *buf, uint32_t ts)
{
    if (!link_ok(link)) {
        return SENSOR_ERR_NOT_BONDED;
    }
    if (buf == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    return (int)sample_buffer_ack(buf, ts);
}
