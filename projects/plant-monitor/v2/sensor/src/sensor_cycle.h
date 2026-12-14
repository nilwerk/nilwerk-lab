/*
 * V2 plant sensor: one readings cycle and the readings characteristic (ADR-019 step 1, PR #365 amendment).
 * Each cycle reads the sensors and stores the sample with its seq, before the hub has connected too.
 * The characteristic read returns the oldest unacknowledged sample as the hub-mqtt object; its ts is
 * computed at read time (base + seq * 900) and nothing is served before the base exists.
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

/* The link the hub reads on. The readings are served only when bonded AND encrypted (ADR-019 step 1).
 * The BLE stack fills this from the connection state; nothing else may set it. */
typedef struct {
    bool bonded;
    bool encrypted;
} sensor_link_t;

#define SENSOR_ERR_NOT_BONDED (-5) /* the link is not bonded and encrypted: refused, nothing served */

/* One cycle: read the sensors, take seq (saved to flash), store the sample. Works before the base
 * exists. Returns 0, or a negative code (nothing stored). */
int sensor_cycle_sample(const sensor_source_t *src, sample_buffer_t *buf, sensor_store_t *store);

/* Characteristic read: the oldest unacknowledged sample as the hub-mqtt object, with ts = base + seq * 900
 * (NUL-terminated). Returns the length (> 0), 0 when no sample is waiting or no base exists yet,
 * SENSOR_ERR_NOT_BONDED, or another < 0 on error. Does not drop the sample. */
int sensor_readings_read(const sensor_link_t *link, const sensor_store_t *store, const sample_buffer_t *buf,
                         char *out, size_t cap);

/* Base handshake, sensor side: returns seq_now, the seq the next sample gets, on a bonded and encrypted link.
 * The hub computes base = hub_now - seq_now * 900 and writes it back (ADR-019 step 1, PR #365 amendment).
 * Returns 0 and sets *seq_now, or SENSOR_ERR_NOT_BONDED. */
int sensor_readings_seq_now(const sensor_link_t *link, const sensor_store_t *store, uint32_t *seq_now);

/* Characteristic write from the hub: the base, once, on a bonded and encrypted link. */
int sensor_readings_write_base(const sensor_link_t *link, sensor_store_t *store, uint32_t base);

/* Characteristic write from the hub: ack for ts, after ingest succeeded, on a bonded and encrypted link.
 * Maps ts to seq and drops only that sample. Returns 1 if dropped, 0 if not held, SENSOR_ERR_NOT_BONDED
 * when refused. */
int sensor_readings_ack(const sensor_link_t *link, const sensor_store_t *store, sample_buffer_t *buf, uint32_t ts);

#endif /* NWR_SENSOR_CYCLE_H */
