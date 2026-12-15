/*
 * V2 plant sensor: pairing state machine. Host-testable; time is passed in as now_ms
 * (wrapping uint32 millisecond counter), so no timers or SDK are needed here.
 *
 * Contract: projects/plant-monitor/V2.md "Pairing" and the owner scope of 5 Dec:
 * pair by holding the button 3 s, or by a serial command; pair mode lasts 60 s.
 * A-191 (BLE pairing security) is decided in ADR-019 (Accepted 5 Dec 2026): bonded,
 * encrypted pairing; A-233 (14 Dec 2026): an encrypted, bonded read of the readings characteristic, no NUS;
 * the passkey step is proposed. The radio and key exchange are not in this file.
 */
#ifndef NWR_PAIRING_H
#define NWR_PAIRING_H

#include <stdbool.h>
#include <stdint.h>

#define PAIR_HOLD_MS 3000u    /* button hold that enters pair mode */
#define PAIR_WINDOW_MS 60000u /* pair mode lasts this long without a hub */
#define PAIR_SERIAL_BAUD 115200u /* serial "PAIR" command baud (A-215 item 5, 10 Dec 2026); hub: HUB_PAIR_SERIAL_BAUD */

typedef enum {
    PAIR_IDLE = 0,   /* no hub bond stored */
    PAIR_MODE,       /* advertising for pairing; times out after PAIR_WINDOW_MS */
    PAIR_PAIRED,     /* hub paired in this window, bond not yet stored */
    PAIR_BONDED      /* bond stored; survives reboot */
} pair_state_t;

typedef struct {
    pair_state_t state;
    bool has_bond;       /* a bond exists, so a timeout returns to BONDED, not IDLE */
    bool held;           /* button currently down */
    bool hold_fired;     /* this press already entered pair mode */
    uint32_t down_ms;
    uint32_t window_start_ms;
} pairing_t;

/* has_bond: read from storage at boot. */
void sensor_pairing_init(pairing_t *p, bool has_bond);

void pairing_button_down(pairing_t *p, uint32_t now_ms);
/* A release after PAIR_HOLD_MS counts as a hold even if no tick ran in between.
 * A shorter press does nothing. */
void pairing_button_up(pairing_t *p, uint32_t now_ms);
/* Call periodically: enforces the hold timeout and the pair-mode window. */
void pairing_tick(pairing_t *p, uint32_t now_ms);

/* Serial command line, without the line end. "PAIR" (any case) enters pair mode.
 * Returns true if the line was the pair command. */
bool pairing_serial_line(pairing_t *p, const char *line, uint32_t now_ms);

/* Hub completed pairing. Valid only in PAIR_MODE; returns true if accepted. */
bool pairing_hub_paired(pairing_t *p);
/* Bond written to storage. Valid only in PAIR_PAIRED; returns true if accepted. */
bool pairing_bond_stored(pairing_t *p);

#endif /* NWR_PAIRING_H */
