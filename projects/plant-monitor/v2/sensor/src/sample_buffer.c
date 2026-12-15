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
        b->head = (b->head + 1u) % SAMPLE_BUF_CAP; /* overwrite the oldest: 96-sample rule */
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

size_t sample_buffer_ack_seq(sample_buffer_t *b, uint32_t seq)
{
    if (b == NULL) {
        return 0u;
    }
    for (size_t i = 0u; i < b->count; i++) {
        size_t idx = (b->head + i) % SAMPLE_BUF_CAP;
        if (b->slots[idx].seq != seq) {
            continue;
        }
        /* Close the gap: shift the newer samples one slot towards the head, keeping their order. */
        for (size_t j = i; j + 1u < b->count; j++) {
            b->slots[(b->head + j) % SAMPLE_BUF_CAP] = b->slots[(b->head + j + 1u) % SAMPLE_BUF_CAP];
        }
        b->count--;
        return 1u;
    }
    return 0u;
}
