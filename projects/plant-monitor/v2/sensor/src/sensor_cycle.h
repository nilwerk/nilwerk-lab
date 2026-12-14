/*
 * V2 plant sensor: one readings cycle. Reads the sensors through a source interface and
 * advertises the result with ble_adv (ADR-019a decision 3). A missing reading stays null (FR-D01).
 * The source is the driver layer: no soil, light or temperature driver exists in the repo yet
 * (the CH571F SDK is not in the repo), so the real source is not written here.
 */
#ifndef NWR_SENSOR_CYCLE_H
#define NWR_SENSOR_CYCLE_H

#include "ble_adv.h"

typedef struct {
    void *ctx;
    /* Fills every *_valid flag and value it measured. A reading that was not taken stays *_valid = false.
     * Returns 0, or < 0 when the cycle must not advertise at all. */
    int (*read)(void *ctx, ble_adv_values_t *out);
} sensor_source_t;

/* One cycle: read, then advertise under sensor_id. Returns the payload length, or a negative code. */
int sensor_cycle_advertise(const sensor_source_t *src, const ble_adv_transport_t *t, const char *sensor_id);

#endif /* NWR_SENSOR_CYCLE_H */
