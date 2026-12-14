/*
 * V2 plant sensor: one readings cycle and the readings characteristic (ADR-019 decision 1,
 * ADR-019 Amendment 14 Dec). Each cycle reads the sensors through a source interface and stores the
 * sample. The characteristic read returns the oldest unacknowledged sample as the hub-mqtt object.
 * The hub's ack for a ts drops that sample. A missing reading stays null (FR-D01).
 * The source is the driver layer: no soil, light or temperature driver is in the repo yet.
 */
#ifndef NWR_SENSOR_CYCLE_H
#define NWR_SENSOR_CYCLE_H

#include <stddef.h>
#include <stdint.h>

#include "ble_adv.h"
#include "sample_buffer.h"

typedef struct {
    void *ctx;
    /* Fills every *_valid flag and value it measured. A reading not taken stays *_valid = false.
     * Returns 0, or < 0 when the cycle must not store a sample. */
    int (*read)(void *ctx, ble_adv_values_t *out);
} sensor_source_t;

/* One cycle at unix time ts: read, then store the sample. Returns 0, or a negative code (nothing stored). */
int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, uint32_t ts);

/* Characteristic read: the oldest unacknowledged sample as the hub-mqtt object (NUL-terminated).
 * Returns the length (> 0), 0 when no sample is waiting, or < 0 on error. */
int sensor_readings_read(const sample_buffer_t *buf, char *out, size_t cap);

/* Characteristic write from the hub: ack for ts, after ingest succeeded. Returns the samples dropped. */
size_t sensor_readings_ack(sample_buffer_t *buf, uint32_t ts);

#endif /* NWR_SENSOR_CYCLE_H */
