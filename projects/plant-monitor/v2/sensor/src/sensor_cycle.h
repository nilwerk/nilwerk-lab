/*
 * V2 plant sensor: one readings cycle and the readings characteristic (ADR-019 decision 1,
 * ADR-019 Amendment 14 Dec). Each cycle reads the sensors through a source interface and stores the
 * sample. The characteristic read returns the oldest unacknowledged sample as the hub-mqtt object.
 * The hub's ack for a ts drops that sample. A missing reading stays null (FR-D01).
 * The source is the driver layer: no soil, light or temperature driver is in the repo yet.
 */
#ifndef NWR_SENSOR_CYCLE_H
#define NWR_SENSOR_CYCLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_adv.h"
#include "sample_buffer.h"
#include "sensor_store.h"

typedef struct {
    void *ctx;
    /* Fills every *_valid flag and value it measured. A reading not taken stays *_valid = false.
     * Returns 0, or < 0 when the cycle must not store a sample. */
    int (*read)(void *ctx, ble_adv_values_t *out);
} sensor_source_t;

/* One cycle: ts = base + seq * 900 from the store (no base yet: nothing stored). seq is advanced and
 * saved before the sample is stored. Returns 0, or a negative code (nothing stored). */
int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, sensor_store_t *store);

/* The link the hub reads on. The readings are served only when bonded AND encrypted (ADR-019 step 1).
 * The BLE stack fills this from the connection state; nothing else may set it. */
typedef struct {
    bool bonded;
    bool encrypted;
} sensor_link_t;

#define SENSOR_ERR_NOT_BONDED (-5) /* the link is not bonded and encrypted: refused, nothing served */

/* Characteristic read: the oldest unacknowledged sample as the hub-mqtt object (NUL-terminated).
 * Returns the length (> 0), 0 when no sample is waiting, SENSOR_ERR_NOT_BONDED, or another < 0 on error. */
int sensor_readings_read(const sensor_link_t *link, const sample_buffer_t *buf, char *out, size_t cap);

/* Characteristic write from the hub: the base, once, on a bonded and encrypted link. */
int sensor_readings_write_base(const sensor_link_t *link, sensor_store_t *store, uint32_t base);

/* Characteristic write from the hub: ack for ts, after ingest succeeded, on a bonded and encrypted link.
 * Drops only that sample. Returns 1 if it was dropped, 0 if not held, SENSOR_ERR_NOT_BONDED when refused. */
int sensor_readings_ack(const sensor_link_t *link, sample_buffer_t *buf, uint32_t ts);

#endif /* NWR_SENSOR_CYCLE_H */
