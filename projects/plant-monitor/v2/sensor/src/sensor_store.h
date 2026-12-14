/*
 * V2 plant sensor: sample clock kept in flash (ADR-019 amendment, PR #365, 14 Dec).
 * The sensor sets ts = base + seq * 900 for each sample (15 min apart). The hub writes base once,
 * at its first connection; the sensor keeps it in flash and refuses any later write. seq (the next
 * sample index) is also kept in flash, so a reboot does not reuse a ts.
 * Host-testable: flash sits behind sensor_flash_t, the tests use a fake.
 */
#ifndef NWR_SENSOR_STORE_H
#define NWR_SENSOR_STORE_H

#include <stdint.h>

#define SENSOR_TS_MIN 1700000000u        /* the hub-mqtt and schema minimum for ts (2023-11-14) */
#define SENSOR_SAMPLE_PERIOD_S 900u      /* one sample per 15 min (FR-D04) */
#define SENSOR_STORE_MAGIC 0x4E575453u   /* "NWTS": marks a valid record */

#define SENSOR_STORE_ERR_BASE_SET (-2)   /* a base is already stored: the write is refused */
#define SENSOR_STORE_ERR_TIME (-3)       /* base below SENSOR_TS_MIN */
#define SENSOR_STORE_ERR_FLASH (-4)      /* flash save failed: nothing changed */
#define SENSOR_STORE_ERR_ARG (-1)

typedef struct {
    uint32_t magic;
    uint32_t base; /* unix s, 0 = not set */
    uint32_t seq;  /* index of the next sample */
} sensor_store_rec_t;

typedef struct {
    void *ctx;
    /* Returns 0 on success. load fills *out (a blank or unreadable record reads as no magic). */
    int (*load)(void *ctx, sensor_store_rec_t *out);
    /* Returns 0 when the record is stored. */
    int (*save)(void *ctx, const sensor_store_rec_t *in);
} sensor_flash_t;

typedef struct {
    uint32_t base; /* 0 until the hub writes it */
    uint32_t seq;
    sensor_flash_t flash;
} sensor_store_t;

/* Reads the record. A missing magic or an invalid base/seq reads as "no base yet", seq 0.
 * Returns 0, or SENSOR_STORE_ERR_FLASH when the read itself failed. */
int sensor_store_load(sensor_store_t *s, const sensor_flash_t *flash);

/* Hub write of base, at the first connection only. Refused when a base is already stored
 * (SENSOR_STORE_ERR_BASE_SET) or below SENSOR_TS_MIN. Stored in flash before it is kept in RAM. */
int sensor_base_write(sensor_store_t *s, uint32_t base);

/* ts of the next sample: base + seq * 900. Returns 0 when no base is set or the value would overflow. */
uint32_t sensor_sample_ts(const sensor_store_t *s);

/* Advances seq and saves it. Called before the sample is stored, so a reboot never reuses a ts. */
int sensor_seq_advance(sensor_store_t *s);

#endif /* NWR_SENSOR_STORE_H */
