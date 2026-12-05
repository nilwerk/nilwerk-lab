/*
 * V2 plant sensor (CH571F): BLE readings advertisement. Host-testable, no SDK dependency.
 *
 * Contract: projects/plant-monitor/docs/adr/ADR-019a-v2-ingest-contract.md, decision 3
 * (sample names: moisture_pct, moisture_raw, temp_c, rh_pct, lux, vbat_mv) and decision 4
 * (sensor_id = "nw-" + 12 lower-case hex, A-196). Requirements: FR-D01 (null = no data),
 * FR-D04 (one sample = one reading). Missing data is sent as null, never 0.
 *
 * The advertisement carries no timestamp: the sensor has no clock. The hub stamps the
 * sample with its own SNTP clock (ADR-019a decision 3, ts).
 *
 * The BLE stack sits behind ble_adv_transport_t, so the logic runs on the host with a
 * fake transport. The pairing state machine (pairing.h) is not changed by this layer.
 */
#ifndef NWR_BLE_ADV_H
#define NWR_BLE_ADV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NWR_SENSOR_ID_LEN 15u       /* "nw-" + 12 lower-case hex (ADR-019a decision 2, A-196) */
#define NWR_ADV_MAX_BYTES 251u      /* [proposed] advertisement JSON, no line end. Bench/Lead to confirm the on-air PDU size */

#define NWR_ADV_ERR_ARG (-1)        /* null pointer, bad sensor_id, bad out_cap */
#define NWR_ADV_ERR_TOO_LONG (-3)   /* payload would exceed NWR_ADV_MAX_BYTES or the output buffer */
#define NWR_ADV_ERR_TRANSPORT (-4)  /* the transport refused the payload */

/* Each value has a *_valid flag. false = the sensor did not send it -> JSON null. */
typedef struct {
    bool moisture_pct_valid;
    int32_t moisture_pct;        /* relative soil moisture, packed as its value (FR-D01) */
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
    const char *sensor_id;       /* "nw-" + 12 lower-case hex, checked by the packer */
    ble_adv_values_t values;
} ble_adv_msg_t;

/* The BLE layer. set_adv_data replaces the advertised readings payload. Returns 0 on success. */
typedef struct {
    void *ctx;
    int (*set_adv_data)(void *ctx, const char *data, size_t len);
} ble_adv_transport_t;

/*
 * Packs msg as a JSON object (no line end) into out, NUL-terminated.
 * Keys in this order: sensor_id, moisture_pct, moisture_raw, temp_c, rh_pct, lux, vbat_mv.
 * Returns the length in bytes, excluding the NUL, or a NWR_ADV_ERR_* code.
 * On error nothing is written to out.
 */
int ble_adv_pack(const ble_adv_msg_t *msg, char *out, size_t out_cap);

/* Packs msg and hands it to the transport. Returns the payload length, or a NWR_ADV_ERR_* code. */
int ble_adv_publish(const ble_adv_transport_t *t, const ble_adv_msg_t *msg);

#endif /* NWR_BLE_ADV_H */
