/* Reading to JSON encoder for the hub-to-cloud POST body (V2 plan 7.4, A-193).
 * Field names follow docs/interfaces/hub-mqtt.md (moisture_pct, temp_c, lux, vbat_mv).
 * Missing data is always encoded as null, never 0. Pure C, no ESP-IDF. */
#ifndef HUB_READING_JSON_H
#define HUB_READING_JSON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HUB_READING_SCHEMA_VERSION 1
#define HUB_DEVICE_ID_MAX 32u

typedef struct {
    bool    moisture_present;
    int32_t moisture_pct;   /* relative 0..100 */
    bool    temp_present;
    int32_t temp_centi_c;   /* hundredths of a degree C, 2140 = 21.40 */
    bool    lux_present;
    int32_t lux;
    bool    vbat_present;
    int32_t vbat_mv;
} hub_readings_t;

/* Writes one NUL-terminated JSON object into buf (capacity cap).
 * Returns the length without the NUL, or -1 when the device id is invalid, an argument is
 * NULL, or the object does not fit. device_id may use only [A-Za-z0-9_-], 1 to 32 chars. */
int reading_json_encode(char *buf, size_t cap, const char *device_id, uint32_t seq,
                        uint32_t uptime_s, const hub_readings_t *r);

#endif
