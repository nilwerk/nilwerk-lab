#include "sensor_store.h"

#include <stddef.h>

/* True when base + seq * 900 fits in uint32 and the base is a real time. */
static int ts_fits(uint32_t base, uint32_t seq)
{
    uint64_t t = (uint64_t)base + (uint64_t)seq * SENSOR_SAMPLE_PERIOD_S;
    return base >= SENSOR_TS_MIN && t <= 0xFFFFFFFFu;
}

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
    if (rec.magic != SENSOR_STORE_MAGIC || rec.base == 0u || !ts_fits(rec.base, rec.seq)) {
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
    rec.seq = 0u;
    if (s->flash.save(s->flash.ctx, &rec) != 0) {
        return SENSOR_STORE_ERR_FLASH; /* RAM keeps no base: the hub may write again */
    }
    s->base = base;
    s->seq = 0u;
    return 0;
}

uint32_t sensor_sample_ts(const sensor_store_t *s)
{
    if (s == NULL || s->base == 0u || !ts_fits(s->base, s->seq)) {
        return 0u;
    }
    return s->base + s->seq * SENSOR_SAMPLE_PERIOD_S;
}

int sensor_seq_advance(sensor_store_t *s)
{
    sensor_store_rec_t rec;
    if (s == NULL || s->base == 0u || !ts_fits(s->base, s->seq + 1u)) {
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
