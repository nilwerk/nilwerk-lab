#include "sensor_store.h"

#include <stddef.h>

int sensor_store_load(sensor_store_t *s, const sensor_flash_t *flash)
{
    sensor_store_rec_t rec = { 0u, 0u, 0u };
    if (s == NULL || flash == NULL || flash->load == NULL) {
        return SENSOR_STORE_ERR_ARG;
    }
    s->flash = *flash;
    if (flash->load(flash->ctx, &rec) != 0) {
        s->base = 0u;
        s->seq = 0u;
        return SENSOR_STORE_ERR_FLASH;
    }
    /* Persisted fields are validated after a reboot (playbook rule 9): unusable values read as unset. */
    if (rec.magic != SENSOR_STORE_MAGIC || rec.seq > SENSOR_SEQ_MAX ||
        (rec.base != 0u && rec.base < SENSOR_TS_MIN)) {
        s->base = 0u;
        s->seq = 0u;
        return 0;
    }
    s->base = rec.base;
    s->seq = rec.seq;
    return 0;
}

int sensor_base_write(sensor_store_t *s, uint32_t base)
{
    sensor_store_rec_t rec;
    if (s == NULL || s->flash.save == NULL) {
        return SENSOR_STORE_ERR_ARG;
    }
    if (s->base != 0u) {
        return SENSOR_STORE_ERR_BASE_SET; /* written once: the sensor refuses later writes */
    }
    if (base < SENSOR_TS_MIN) {
        return SENSOR_STORE_ERR_TIME;
    }
    rec.magic = SENSOR_STORE_MAGIC;
    rec.base = base;
    rec.seq = s->seq;                     /* samples taken before the connection keep their seq */
    if (s->flash.save(s->flash.ctx, &rec) != 0) {
        return SENSOR_STORE_ERR_FLASH;    /* RAM keeps no base: the hub may write again */
    }
    s->base = base;
    return 0;
}

uint32_t sensor_ts_of_seq(const sensor_store_t *s, uint32_t seq)
{
    uint64_t t;
    if (s == NULL || s->base == 0u || seq > SENSOR_SEQ_MAX) {
        return 0u;
    }
    t = (uint64_t)s->base + (uint64_t)seq * SENSOR_SAMPLE_PERIOD_S;
    return t <= 0xFFFFFFFFu ? (uint32_t)t : 0u;
}

uint32_t sensor_sample_ts(const sensor_store_t *s)
{
    return s == NULL ? 0u : sensor_ts_of_seq(s, s->seq);
}

int sensor_seq_advance(sensor_store_t *s)
{
    sensor_store_rec_t rec;
    if (s == NULL || s->flash.save == NULL || s->seq >= SENSOR_SEQ_MAX) {
        return SENSOR_STORE_ERR_ARG;
    }
    rec.magic = SENSOR_STORE_MAGIC;
    rec.base = s->base;
    rec.seq = s->seq + 1u;
    if (s->flash.save(s->flash.ctx, &rec) != 0) {
        return SENSOR_STORE_ERR_FLASH;
    }
    s->seq = rec.seq;
    return 0;
}
