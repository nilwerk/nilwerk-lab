/*
 * V2 plant sensor: the readings object the hub reads over the bonded, encrypted readings
 * characteristic (ADR-019 decision 1, ADR-019 Amendment 14 Dec; interfaces/hub-mqtt.md section 3).
 * Host-testable, no SDK dependency. The GATT stack sits behind the caller (the hub reads it;
 * this file only builds the bytes).
 *
 * The object has v, ts and the six reading fields. It has no sensor_id: the hub knows the sensor
 * from its pairing store (ADR-019 step 4). It has no forecast_h and no fw. Missing values are null,
 * never 0 (FR-D01). Max 1 KiB (hub-mqtt section 3).
 */
#ifndef NWR_BLE_ADV_H
#define NWR_BLE_ADV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NWR_READING_MAX_BYTES 1024u /* hub-mqtt section 3: max message size 1 KiB */

#define NWR_ADV_ERR_ARG (-1)        /* null pointer, no time (ts 0), or bad out_cap */
#define NWR_ADV_ERR_TOO_LONG (-3)   /* object would exceed the output buffer or 1 KiB */

/* Each value has a *_valid flag. false = not taken -> JSON null. */
typedef struct {
    bool moisture_pct_valid;
    int32_t moisture_pct;        /* relative soil moisture, %, whole number */
    bool moisture_raw_valid;
    uint32_t moisture_raw;       /* raw ADC counts, 12 bit */
    bool temp_c_valid;
    int32_t temp_tenths;         /* air temperature in tenths of a degree C, written as d.d */
    bool rh_pct_valid;
    uint32_t rh_pct;             /* air relative humidity, %RH */
    bool lux_valid;
    uint32_t lux;                /* illuminance, lux */
    bool vbat_mv_valid;
    uint32_t vbat_mv;            /* battery voltage, mV */
} ble_adv_values_t;

typedef struct {
    uint32_t ts;                 /* unix s of the sample, from the sensor's clock source; 0 = no time */
    ble_adv_values_t values;
} ble_adv_msg_t;

/*
 * Packs msg as the hub-mqtt telemetry object (no line end) into out, NUL-terminated.
 * Keys in this order: v, ts, moisture_pct, moisture_raw, temp_c, rh_pct, lux, vbat_mv.
 * Returns the length in bytes, excluding the NUL, or a NWR_ADV_ERR_* code. On error out is not a valid string.
 */
int ble_adv_pack(const ble_adv_msg_t *msg, char *out, size_t out_cap);

#endif /* NWR_BLE_ADV_H */
