/* Sensor readings object, hub side (ADR-019 decision 1, ADR-019 Amendment 14 Dec, interfaces/hub-mqtt.md section 3).
 * Pure C, no ESP-IDF. The hub reads one telemetry object per sample over the bonded, encrypted
 * readings characteristic. The object carries v, ts and the six reading fields. It carries no sensor_id:
 * the hub knows the sensor from its pairing store (ADR-019 step 4).
 * A JSON null means the sensor sent no value: it stays absent, never 0 (FR-D01). */
#ifndef HUB_LINK_H
#define HUB_LINK_H

#include <stddef.h>
#include <stdint.h>

#include "hub_reading_json.h"

#define HUB_LINK_MAX_BYTES 1024u /* hub-mqtt section 3: max message size 1 KiB */

/* Fills *ts_out and *out. Returns 0 on success, -1 on a malformed object, a missing v or ts,
 * a v other than 1, an unknown key, a number with more than two decimals, or an object over 1 KiB. */
int hub_link_parse(const char *line, uint32_t *ts_out, hub_readings_t *out);

#endif
