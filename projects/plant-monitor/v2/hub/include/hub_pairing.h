/* Hub pairing store (V2 plan 7.4). Pure C, no ESP-IDF.
 * The sensor is paired by a 3 s button press or serial command (V2.md "Pairing").
 * The bonded flag is set once BLE bonding completes; BLE pairing security is open (A-191, ADR-019 Amendment (A-226), ADR-019a decision 2).
 * The store key is the sensor's advertised id, "nw-" + 12 lower-case hex, stored as-is and posted
 * as sensor_id (A-226 option a, ADR-019a decision 2). */
#ifndef HUB_PAIRING_H
#define HUB_PAIRING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* [proposed] one home, a few plants. Lead to confirm for the demo. */
#define HUB_MAX_SENSORS 8u

/* "nw-" + 12 hex + NUL. Requirement: ADR-019 Amendment (A-226), ADR-019a decision 2. */
#define HUB_SENSOR_ID_BUF 16u

/* Mirror of the sensor's PAIR_SERIAL_BAUD (sensor/src/pairing.h, A-215 item 5), for reference only.
 * Not used by hub logic: the hub console is USB-Serial/JTAG (sdkconfig.defaults), where a baud does not apply. */
#define HUB_PAIR_SERIAL_BAUD 115200u

typedef struct {
    bool bonded;                       /* set after BLE bonding completes (A-191) */
    bool base_set;                     /* the sensor clock base was written (once, first connection) */
    bool used;
    char sensor_id[HUB_SENSOR_ID_BUF]; /* "nw-" + 12 lower-case hex, copied at pairing */
} hub_sensor_t;

typedef struct {
    hub_sensor_t slots[HUB_MAX_SENSORS];
} hub_pairing_t;

typedef enum {
    PAIR_OK = 0,
    PAIR_ERR_INVALID,
    PAIR_ERR_FULL,
    PAIR_ERR_DUPLICATE,
    PAIR_ERR_NOT_FOUND,
} pair_result_t;

void pairing_init(hub_pairing_t *p);
/* Refuses an id that is not "nw-" + 12 lower-case hex (PAIR_ERR_INVALID). */
pair_result_t pairing_add(hub_pairing_t *p, const char *sensor_id);
pair_result_t pairing_remove(hub_pairing_t *p, const char *sensor_id);
pair_result_t pairing_set_bonded(hub_pairing_t *p, const char *sensor_id, bool bonded);
pair_result_t pairing_set_base_set(hub_pairing_t *p, const char *sensor_id, bool base_set);
bool pairing_is_base_set(const hub_pairing_t *p, const char *sensor_id);
bool pairing_is_paired(const hub_pairing_t *p, const char *sensor_id);
bool pairing_is_bonded(const hub_pairing_t *p, const char *sensor_id);
size_t pairing_count(const hub_pairing_t *p);
/* Slot index of a paired sensor, or -1. The poll scheduler uses the same slot index. */
int pairing_slot_of(const hub_pairing_t *p, const char *sensor_id);
/* Entry at a slot, or NULL when the slot is free or out of range. */
const hub_sensor_t *pairing_get(const hub_pairing_t *p, int slot);

#endif
