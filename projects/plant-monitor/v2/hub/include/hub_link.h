/* Sensor readings line, hub side (ADR-019a decision 3, A-199). Pure C, no ESP-IDF.
 * Parses the line the sensor sends (names moisture_pct, moisture_raw, temp_c, rh_pct, lux,
 * vbat_mv, plus sensor_id). A JSON null means the sensor sent no value: it stays absent, never 0. */
#ifndef HUB_LINK_H
#define HUB_LINK_H

#include <stddef.h>

#include "hub_reading_json.h"

#define HUB_LINK_MAX_BYTES 320u /* [proposed] the advertised/notified line is far below this */

/* Fills *out and copies the sensor_id into sensor_id_out (cap HUB_SENSOR_ID_BUF).
 * Returns 0 on success, -1 on a malformed line, a line over HUB_LINK_MAX_BYTES, or a bad sensor_id. */
int hub_link_parse(const char *line, hub_readings_t *out, char *sensor_id_out, size_t sensor_id_cap);

#endif
