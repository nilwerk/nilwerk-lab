/*
 * V2 plant sensor (CH571F): readings packing. Host-testable, no SDK dependency.
 *
 * Contract: projects/plant-monitor/V2.md "Data contract" (MQTT-style payload fields
 * schema_version, device_id, seq, uptime_s, readings). Owner direction 5 Dec:
 * missing data is sent as null, never 0; one JSON line, max 1024 bytes.
 */
#ifndef NWR_READINGS_PACK_H
#define NWR_READINGS_PACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NWR_SCHEMA_VERSION 1u
#define NWR_MAX_LINE_BYTES 1024u /* JSON line incl. trailing '\n' (owner, 5 Dec) */
#define NWR_DEVICE_ID_LEN 15u    /* "nw-" + 12 lower-case hex (ADR-019a, device-report.schema.json) */

#define NWR_ERR_ARG (-1)       /* null pointer, bad device_id, bad limit */
#define NWR_ERR_RANGE (-2)     /* unused: out-of-range readings are packed with their value (FR-D01, ADR-013) */
#define NWR_ERR_TOO_LONG (-3)  /* line would exceed the limit or the output buffer */

typedef struct {
    bool moisture_pct_valid;            /* false = sensor missing or failed -> JSON null */
    int32_t moisture_pct;  /* packed as its value even if outside 0..100 (FR-D01, ADR-013) */
    bool lux_valid;
    uint32_t lux;         /* 0..200000 */
    bool temp_c_valid;
    int32_t temp_tenths; /* -400..850 means -40.0..85.0 C */
} nwr_readings_t;

typedef struct {
    const char *device_id;
    uint32_t seq;
    uint32_t uptime_s;
    nwr_readings_t readings;
} nwr_message_t;

/*
 * Packs msg as one JSON line terminated by '\n' into out (NUL-terminated).
 * Limit is min(max_bytes, NWR_MAX_LINE_BYTES) over the line incl. '\n'.
 * out_cap must hold the line plus the NUL. On error nothing is written to out.
 * Returns the line length in bytes, excluding the NUL, or a NWR_ERR_* code.
 */
int nwr_pack_line_limit(const nwr_message_t *msg, char *out, size_t out_cap, size_t max_bytes);

/* Same as nwr_pack_line_limit with max_bytes = NWR_MAX_LINE_BYTES. */
int nwr_pack_line(const nwr_message_t *msg, char *out, size_t out_cap);

#endif /* NWR_READINGS_PACK_H */
