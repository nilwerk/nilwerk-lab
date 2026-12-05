#include "hub_poll.h"

#include <string.h>

static bool valid_slot(int slot) {
    return slot >= 0 && slot < (int)HUB_MAX_SENSORS;
}

/* Wrap-safe: true when now has reached or passed due. */
static bool is_due(uint32_t now_ms, uint32_t due_ms) {
    return (int32_t)(now_ms - due_ms) >= 0;
}

void poll_init(hub_poll_t *s) {
    if (s) memset(s, 0, sizeof *s);
}

void poll_enable(hub_poll_t *s, int slot, uint32_t now_ms) {
    if (!s || !valid_slot(slot)) return;
    s->enabled[slot] = true;
    s->next_due_ms[slot] = now_ms;
}

void poll_disable(hub_poll_t *s, int slot) {
    if (!s || !valid_slot(slot)) return;
    s->enabled[slot] = false;
}

int poll_next_due(const hub_poll_t *s, uint32_t now_ms) {
    int best = -1;
    if (!s) return -1;
    for (int i = 0; i < (int)HUB_MAX_SENSORS; i++) {
        if (!s->enabled[i] || !is_due(now_ms, s->next_due_ms[i])) continue;
        if (best < 0 || (int32_t)(s->next_due_ms[i] - s->next_due_ms[best]) < 0) best = i;
    }
    return best;
}

void poll_mark_polled(hub_poll_t *s, int slot, uint32_t now_ms) {
    if (!s || !valid_slot(slot) || !s->enabled[slot]) return;
    s->next_due_ms[slot] = now_ms + HUB_POLL_INTERVAL_MS;
}
