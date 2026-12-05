#include "hub_ui_fsm.h"

ui_state_t ui_next(ui_state_t state, ui_event_t event) {
    switch (state) {
    case UI_HOME:
        return event == UI_EV_TAP_SENSORS ? UI_SENSOR_LIST : UI_HOME;
    case UI_SENSOR_LIST:
        if (event == UI_EV_TAP_BACK) return UI_HOME;
        if (event == UI_EV_TAP_PAIR) return UI_PAIR_MODE;
        return UI_SENSOR_LIST;
    case UI_PAIR_MODE:
        if (event == UI_EV_PAIR_DONE || event == UI_EV_PAIR_TIMEOUT || event == UI_EV_TAP_BACK)
            return UI_SENSOR_LIST;
        return UI_PAIR_MODE;
    }
    return state;
}
