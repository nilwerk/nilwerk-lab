/* Hub sync: read a paired sensor over BLE, build the per-sensor batch and POST it to /ingest
 * (V2 plan 7.4, FR-D03, ADR-019 steps 4 and 5, ADR-019a decisions 1 to 5). Pure C, no ESP-IDF. */
#ifndef HUB_SYNC_H
#define HUB_SYNC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hub_claim.h"
#include "hub_ingest.h"
#include "hub_pairing.h"
#include "hub_poll.h"
#include "hub_port.h"
#include "hub_reading_json.h"

typedef enum {
    SYNC_OK = 0,
    SYNC_ERR_ARG,
    SYNC_NO_DATA,        /* sensor not in range: nothing sent, retry on the next poll */
    SYNC_ERR_LINK,       /* malformed line, bad ts, or the ack write failed (the sample is read again) */
    SYNC_ERR_NOT_SYNCED, /* SNTP clock not set: the encoder refuses, samples stay buffered */
    SYNC_ERR_RETRY,      /* transport or 5xx: keep the batch and retry */
    SYNC_ERR_REJECTED,   /* 400, 413, 426: the request is refused; the poll loop still retries at the next slot (A-242) */
    SYNC_ERR_AUTH,       /* 401 token_invalid or token_revoked: not retryable by sync_is_retryable; the poll loop still retries at the next slot (A-242) */
    SYNC_ERR_DEVICE_MISMATCH, /* 403 device_mismatch: the token is not this sensor's; not retryable by sync_is_retryable; the poll loop still retries at the next slot (A-242) */
    SYNC_ERR_BASE_REFUSED, /* the sensor already holds a base and refuses a new one: needs a factory reset */
    SYNC_ERR_NO_TOKEN     /* no per-sensor token in the store (not claimed yet, or paired after the claim); the poll loop still retries at the next slot (A-242) */
} sync_result_t;

/* Classifies a failure as one a retry can fix (NO_DATA, LINK, NOT_SYNCED, RETRY). This is a classification only:
 * the poll loop (hub_sync_poll_tick) retries every failed poll at the next 60 s slot, as A-242 requires, whatever
 * this returns. Product decision on the non-retryable classes is recorded for Arsany. */
bool sync_is_retryable(sync_result_t r);

/* Encodes one batch for one sensor and posts it. sensor_id is required and goes on the body (ADR-019a decision 2).
 * Maps the ingest result to sync_result_t. */
sync_result_t hub_sync_post_batch(const ingest_client_t *client, const char *sensor_id,
                                  const hub_sample_t *samples, size_t n_samples,
                                  const char *trigger, const char *fw, uint32_t sent_at,
                                  char *scratch, size_t scratch_cap);

/* Reads the oldest unacknowledged sample of the paired sensor in slot over the bonded link, posts it
 * with the stored sensor_id, and acks it only after ingest returned 2xx (ack-after-ingest rule). */
sync_result_t hub_sync_poll_sensor(const hub_port_t *port, const ingest_client_t *client,
                                   hub_pairing_t *pairing, int slot, const char *fw,
                                   char *scratch, size_t scratch_cap);

/* Poll step of the hub loop (V2 plan 7.4, A-242, FR-D03, ADR-019 steps 4 and 5). Enables paired slots and disables
 * freed ones, then polls the due slot with hub_sync_poll_sensor_tok and marks it polled whatever the answer. A failed
 * poll therefore waits for the next HUB_POLL_INTERVAL_MS slot (60 s), never retries at once. Returns the slot polled,
 * or -1 when none was due; *out is the poll result. */
int hub_sync_poll_tick(hub_poll_t *poll, const hub_port_t *port, const hub_token_store_t *store, const char *url,
                       ingest_transport_t transport, hub_pairing_t *pairing, uint32_t now, const char *fw,
                       char *scratch, size_t scratch_cap, sync_result_t *out);

/* Same as hub_sync_poll_sensor, but the bearer is this sensor's own token from the store, keyed by its
 * hw_id (ADR-019 step 5, A-232). A sensor without a stored token is not polled: nothing is read, posted
 * or acked (SYNC_ERR_NO_TOKEN). Late pairing (a sensor paired after the claim) is V2.1: the hub re-claims. */
sync_result_t hub_sync_poll_sensor_tok(const hub_port_t *port, const hub_token_store_t *store,
                                       const char *url, ingest_transport_t transport,
                                       hub_pairing_t *pairing, int slot, const char *fw,
                                       char *scratch, size_t scratch_cap);

#endif
