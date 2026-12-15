/* Minimal OLED status view (V2 plan 7.4, FR-D03, AC-09), driven by hub_ui_fsm. Pure C, no ESP-IDF.
 * It draws only through hub_oled_port_t.show_line, so the real display driver (not written, needs the
 * dev board) and a host fake are interchangeable. Every call writes ALL rows, so no old text stays on screen.
 * [assumption: a 128x64 monochrome OLED with 6 text rows of 21 characters; the real size is set with the driver.] */
#ifndef HUB_UI_VIEW_H
#define HUB_UI_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "hub_pairing.h"
#include "hub_port.h"
#include "hub_ui_fsm.h"

#define HUB_OLED_COLS 21u
#define HUB_OLED_ROWS 6u

typedef struct {
    bool    moisture_present;   /* false: show "no data", never 0 (AC-09) */
    int32_t moisture_centi;     /* hundredths of percent, valid 0..10000 */
} hub_view_reading_t;

typedef struct {
    const hub_pairing_t *pairing;
    bool wifi_up;
    bool clock_synced;           /* SNTP time is set */
    bool claimed;                /* the hub holds device tokens (claim done) */
    hub_view_reading_t reading[HUB_MAX_SENSORS]; /* by pairing slot */
} hub_view_model_t;

/* Draws the screen of state st. Returns 0, or < 0 when an argument is NULL or the display refused a row. */
int hub_view_render(const hub_oled_port_t *oled, ui_state_t st, const hub_view_model_t *m);

#endif
