/*
 * V2 plant sensor: store of unacknowledged samples (FR-D04: up to 96 after 24 h offline).
 * The hub reads the oldest unacknowledged sample, posts it, and writes an ack for its ts only after
 * ingest succeeded (ack-after-ingest, 14 Dec). Ack(ts) drops only the sample with that ts (ADR-019 step 1).
 * Overflow drops the oldest sample and counts it. Pure C, host-testable.
 */
#ifndef NWR_SAMPLE_BUFFER_H
#define NWR_SAMPLE_BUFFER_H

#include <stddef.h>
#include <stdint.h>

#include "ble_adv.h"

#define SAMPLE_BUF_CAP 96u /* FR-D04: 96 samples = 24 h at one per 15 min */

typedef struct {
    uint32_t ts;
    ble_adv_values_t values;
} sample_t;

typedef struct {
    sample_t slots[SAMPLE_BUF_CAP];
    size_t head;      /* index of the oldest sample */
    size_t count;     /* unacknowledged samples held */
    uint32_t dropped; /* samples lost to overflow, since boot */
} sample_buffer_t;

void sample_buffer_init(sample_buffer_t *b);
/* Appends a sample. When full, the oldest sample is dropped and counted. Returns 0, or -1 for a null argument. */
int sample_buffer_push(sample_buffer_t *b, const sample_t *s);
/* Copies the oldest unacknowledged sample. Returns 1, or 0 when the buffer is empty. */
int sample_buffer_oldest(const sample_buffer_t *b, sample_t *out);
/* Drops only the sample with ts == ack_ts (ADR-019 step 1: the hub acks one sample). Returns 1 if dropped, else 0. */
size_t sample_buffer_ack(sample_buffer_t *b, uint32_t ack_ts);

#endif /* NWR_SAMPLE_BUFFER_H */
