#include "sensor_cycle.h"

#include <string.h>

int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, uint32_t ts)
{
    sample_t s;
    int rc;

    if (src == NULL || src->read == NULL || buf == NULL || ts == 0u) {
        return NWR_ADV_ERR_ARG;
    }
    memset(&s.values, 0, sizeof s.values); /* every *_valid starts false: null, never 0 */
    s.ts = ts;
    rc = src->read(src->ctx, &s.values);
    if (rc < 0) {
        return rc;
    }
    return sample_buffer_push(buf, &s) == 0 ? 0 : NWR_ADV_ERR_ARG;
}

int sensor_readings_read(const sample_buffer_t *buf, char *out, size_t cap)
{
    sample_t s;
    ble_adv_msg_t msg;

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

size_t sensor_readings_ack(sample_buffer_t *buf, uint32_t ts)
{
    return sample_buffer_ack(buf, ts);
}
