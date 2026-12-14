#include "sensor_cycle.h"

#include <string.h>

int sensor_cycle_advertise(const sensor_source_t *src, const ble_adv_transport_t *t, const char *sensor_id)
{
    ble_adv_msg_t msg;
    int rc;

    if (src == NULL || src->read == NULL || t == NULL || sensor_id == NULL) {
        return NWR_ADV_ERR_ARG;
    }
    memset(&msg.values, 0, sizeof msg.values); /* every *_valid starts false: null, never 0 */
    msg.sensor_id = sensor_id;
    rc = src->read(src->ctx, &msg.values);
    if (rc < 0) {
        return rc;
    }
    return ble_adv_publish(t, &msg);
}
