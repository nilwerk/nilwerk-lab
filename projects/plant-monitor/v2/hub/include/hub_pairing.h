/* Hub pairing store (V2 plan 7.4). Pure C, no ESP-IDF.
 * The sensor is paired by a 3 s button press or serial command (V2.md "Pairing").
 * The bonded flag is set once BLE bonding completes; BLE pairing security is open (A-191). */
#ifndef HUB_PAIRING_H
#define HUB_PAIRING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* [proposed] one home, a few plants. Lead to confirm for the demo. */
#define HUB_MAX_SENSORS 8u

/* Serial "pair" command baud rate (A-215 item 5, owner decision 10 Dec 2026). Same value in the sensor
 * (sensor/src/pairing.h, PAIR_SERIAL_BAUD). The hub app sets its UART console to this rate in sdkconfig.defaults. */
#define HUB_PAIR_SERIAL_BAUD 115200u

typedef struct {
    bool     used;
    bool     bonded;    /* set after BLE bonding completes (A-191) */
    uint32_t sensor_id; /* 0 is reserved and never stored */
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
pair_result_t pairing_add(hub_pairing_t *p, uint32_t sensor_id);
pair_result_t pairing_remove(hub_pairing_t *p, uint32_t sensor_id);
pair_result_t pairing_set_bonded(hub_pairing_t *p, uint32_t sensor_id, bool bonded);
bool pairing_is_paired(const hub_pairing_t *p, uint32_t sensor_id);
bool pairing_is_bonded(const hub_pairing_t *p, uint32_t sensor_id);
size_t pairing_count(const hub_pairing_t *p);
/* Slot index of a paired sensor, or -1. The poll scheduler uses the same slot index. */
int pairing_slot_of(const hub_pairing_t *p, uint32_t sensor_id);
/* Entry at a slot, or NULL when the slot is free or out of range. */
const hub_sensor_t *pairing_get(const hub_pairing_t *p, int slot);

#endif
