/* Sensor id rule for the hub (ADR-019a decision 2, A-196, A-226 option a). Shared by the pairing store
 * and the report encoder, so neither pulls in the other. Pure C, no ESP-IDF.
 * Mirrored copies of this rule, keep them in step:
 *   - projects/plant-monitor/docs/interfaces/device-report.schema.json, sensor_id pattern (line 14)
 *   - projects/plant-monitor/v2/sensor/src/ble_adv.c, sensor_id_ok() (the id the sensor advertises)
 */
#ifndef HUB_SENSOR_ID_H
#define HUB_SENSOR_ID_H

#include <stdbool.h>
#include <string.h>

/* True when id is "nw-" followed by exactly 12 lower-case hex digits. */
static inline bool report_sensor_id_ok(const char *id) {
    if (!id || strlen(id) != 15u) return false; /* "nw-" + 12 hex */
    if (id[0] != 'n' || id[1] != 'w' || id[2] != '-') return false;
    for (size_t i = 3; i < 15; i++) {
        char c = id[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

#endif
