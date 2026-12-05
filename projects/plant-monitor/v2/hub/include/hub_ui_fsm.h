/* Touch-screen UI state machine for the hub OLED (V2 plan 7.4). Pure C, no ESP-IDF.
 * Events come from the touch driver and the pairing flow; the screen code draws per state. */
#ifndef HUB_UI_FSM_H
#define HUB_UI_FSM_H

typedef enum {
    UI_HOME = 0,
    UI_SENSOR_LIST,
    UI_PAIR_MODE,
} ui_state_t;

typedef enum {
    UI_EV_TAP_SENSORS = 0, /* "Sensors" button on home */
    UI_EV_TAP_PAIR,        /* "Pair" button on sensor list */
    UI_EV_TAP_BACK,        /* back button; cancels pair mode */
    UI_EV_PAIR_DONE,       /* a sensor was paired */
    UI_EV_PAIR_TIMEOUT,    /* pair window closed without a sensor */
} ui_event_t;

/* Events that do not apply to the current state leave it unchanged. */
ui_state_t ui_next(ui_state_t state, ui_event_t event);

#endif
