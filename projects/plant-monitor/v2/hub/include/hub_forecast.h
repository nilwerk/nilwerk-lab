/* Rule-based forecast on the hub (V2 plan: "no ML", V2.md demo scope). Pure C, no ESP-IDF. */
#ifndef HUB_FORECAST_H
#define HUB_FORECAST_H

#include <stdbool.h>
#include <stdint.h>

/* [proposed] soil moisture below this (relative 0..100 %) means dry soon.
 * Not calibrated yet; the value is a question for the Lead, not a measured threshold. */
#define FORECAST_DRY_SOON_MOISTURE_PCT 30

typedef enum {
    FORECAST_UNKNOWN = 0, /* no reading, or a value outside 0..100: never reported as dry */
    FORECAST_OK,
    FORECAST_DRY_SOON,
} forecast_state_t;

forecast_state_t forecast_from_moisture(bool present, int32_t moisture_centi); /* hundredths of a percent */

#endif
