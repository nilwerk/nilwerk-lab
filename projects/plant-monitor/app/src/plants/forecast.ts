// Forecast badge for the premium view (task 7.8, FR-E01 thirst forecast read from the cloud copy). Pure, no network, unit-tested directly.
// Input: devices.forecast_h (db-schema.sql, via plant_status): hours until the soil reaches the plant's dry threshold.
// null = no forecast yet (shown as "no data", never as 0); 72 = 72 h or more (docs/interfaces/device-report.schema.json: app shows "more than 3 days").
// ASSUMPTION (not in the repo): "dry soon" = forecast at or under DRY_SOON_HOURS. The value is a proposal for the owner to confirm.

/** [proposed] Hours at or under which the badge says "dry soon". Not confirmed by the owner (open question for Arsany, PR #302). */
export const DRY_SOON_HOURS = 24;
/** The device caps the forecast at 72 h (schema maximum). */
export const FORECAST_CAP_HOURS = 72;

export type ForecastBadge = 'dry_soon' | 'ok' | 'no_data';

export function forecastBadge(hoursToDry: number | null | undefined): ForecastBadge {
  if (typeof hoursToDry !== 'number' || !Number.isFinite(hoursToDry)) return 'no_data';
  return hoursToDry <= DRY_SOON_HOURS ? 'dry_soon' : 'ok';
}
