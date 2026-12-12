/* Report encoder for the hub-to-cloud POST body (V2 plan 7.4, A-193, A-196, A-199).
 * The body follows docs/interfaces/device-report.schema.json (projects/plant-monitor/docs/interfaces):
 * top level v, sent_at, trigger, fw, sensor_id, samples; each sample carries ts (SNTP wall clock).
 * Missing data is always encoded as null, never 0. Pure C, no ESP-IDF. */
#ifndef HUB_READING_JSON_H
#define HUB_READING_JSON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HUB_REPORT_SCHEMA_VERSION 1   /* schema "v" (const 1) */
#define HUB_REPORT_MAX_SAMPLES 192u   /* schema samples.maxItems */
#define HUB_FW_MAX 32u                /* schema fw.maxLength */
/* Schema minimum for sent_at and ts (2023-11-14). Below it the clock is not SNTP-synced,
 * and the encoder refuses to build the report. */
#define HUB_UNIX_TS_MIN 1700000000u

typedef struct {
    bool    moisture_present;
    int32_t moisture_pct;   /* relative 0..100 */
    bool    temp_present;
    int32_t temp_centi_c;   /* hundredths of a degree C, 2140 = 21.40 */
    bool    rh_present;
    int32_t rh_pct;         /* air relative humidity, schema rh_pct 0..100 */
    bool    lux_present;
    int32_t lux;
    bool    vbat_present;
    int32_t vbat_mv;
} hub_readings_t;

typedef struct {
    uint32_t       ts;      /* unix s, SNTP wall clock */
    hub_readings_t r;
} hub_sample_t;

typedef struct {
    uint32_t           sent_at;   /* unix s, SNTP wall clock */
    const char        *trigger;   /* "scheduled" | "critical" | "reconnect" */
    const char        *fw;        /* running firmware, [A-Za-z0-9._-], 1..32 chars */
    const hub_sample_t *samples;  /* oldest first */
    size_t             n_samples; /* 1..192 */
    bool               forecast_present; /* false: no forecast, encoded as null (the hub has no hours yet) */
    int32_t            forecast_h;       /* hours to dry, 0..72 (72 = 72 h or more), when present */
    const char        *sensor_id;        /* "nw-" + 12 lower-case hex (A-196, A-203); required on hub posts */
} hub_report_t;

/* True when id is "nw-" followed by exactly 12 lower-case hex digits (ADR-019a decision 2). */
bool report_sensor_id_ok(const char *id);

/* Writes one NUL-terminated JSON object into buf (capacity cap).
 * Returns the length without the NUL, or -1 when an argument is NULL or invalid, a time is
 * below HUB_UNIX_TS_MIN, or the object does not fit. The line is never truncated. */
int report_json_encode(char *buf, size_t cap, const hub_report_t *rep);

#endif
