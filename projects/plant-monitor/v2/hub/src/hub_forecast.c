#include "hub_forecast.h"

forecast_state_t forecast_from_moisture(bool present, int32_t moisture_pct) {
    if (!present || moisture_pct < 0 || moisture_pct > 100) return FORECAST_UNKNOWN;
    return moisture_pct < FORECAST_DRY_SOON_MOISTURE_PCT ? FORECAST_DRY_SOON : FORECAST_OK;
}
