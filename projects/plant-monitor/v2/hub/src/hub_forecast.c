#include "hub_forecast.h"

forecast_state_t forecast_from_moisture(bool present, int32_t moisture_centi) {
    if (!present || moisture_centi < 0 || moisture_centi > 10000) return FORECAST_UNKNOWN;
    return moisture_centi < FORECAST_DRY_SOON_MOISTURE_PCT * 100 ? FORECAST_DRY_SOON : FORECAST_OK;
}
