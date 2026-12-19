/* Hub poll scheduler (V2 plan 7.4). Pure C, no ESP-IDF.
 * Slot index matches the pairing store (hub_pairing.h). Times are milliseconds from any
 * monotonic clock; comparisons are wrap-safe. */
#ifndef HUB_POLL_H
#define HUB_POLL_H

#include <stdbool.h>
#include <stdint.h>

#include "hub_pairing.h"

/* Each paired sensor is polled once a minute (accepted by Arsany 19 Dec, A-242). A failed poll retries at the next slot. */
#define HUB_POLL_INTERVAL_MS 60000u

typedef struct {
    bool     enabled[HUB_MAX_SENSORS];
    uint32_t next_due_ms[HUB_MAX_SENSORS];
} hub_poll_t;

void poll_init(hub_poll_t *s);
/* Enable a slot; its first poll is due at once. */
void poll_enable(hub_poll_t *s, int slot, uint32_t now_ms);
void poll_disable(hub_poll_t *s, int slot);
/* Slot of the enabled sensor that is due and was due longest ago, or -1 if none is due. */
int poll_next_due(const hub_poll_t *s, uint32_t now_ms);
/* Call after a poll attempt: the next poll is due HUB_POLL_INTERVAL_MS later. */
void poll_mark_polled(hub_poll_t *s, int slot, uint32_t now_ms);

#endif
