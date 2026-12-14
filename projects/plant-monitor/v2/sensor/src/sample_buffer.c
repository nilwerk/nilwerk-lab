#include "sample_buffer.h"

#include <string.h>

void sample_buffer_init(sample_buffer_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof *b);
    }
}

int sample_buffer_push(sample_buffer_t *b, const sample_t *s)
{
    size_t idx;

    if (b == NULL || s == NULL) {
        return -1;
    }
    if (b->count == SAMPLE_BUF_CAP) {
        b->head = (b->head + 1u) % SAMPLE_BUF_CAP; /* overwrite the oldest */
        b->count--;
        b->dropped++;
    }
    idx = (b->head + b->count) % SAMPLE_BUF_CAP;
    b->slots[idx] = *s;
    b->count++;
    return 0;
}

int sample_buffer_oldest(const sample_buffer_t *b, sample_t *out)
{
    if (b == NULL || out == NULL || b->count == 0u) {
        return 0;
    }
    *out = b->slots[b->head];
    return 1;
}

size_t sample_buffer_ack(sample_buffer_t *b, uint32_t ack_ts)
{
    size_t dropped = 0u;

    if (b == NULL) {
        return 0u;
    }
    /* Samples are stored oldest first, so the ones to drop are at the head. */
    while (b->count > 0u && b->slots[b->head].ts <= ack_ts) {
        b->head = (b->head + 1u) % SAMPLE_BUF_CAP;
        b->count--;
        dropped++;
    }
    return dropped;
}
