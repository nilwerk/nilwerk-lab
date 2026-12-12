-- A-223 (Arsany, 12 Dec, option b): sensor_id is NOT stored per row. It is read by JOIN: plant_status.sensor_id = devices.hw_id.
-- Requirements: FR-A06 (plant list and detail read plant_status), NFR-06 (view stays security_invoker, so RLS on devices applies).
-- ADR-019a item 2 keeps the rule that a report's sensor_id equals the token's device hw_id, and item 4 keeps one devices row per sensor, so the join gives the same value.
-- v1 rows (no sensor_id in the report) also show hw_id through the join; that is the accepted A-223 trade-off.
-- Change: one new column, appended last (create or replace view allows only appended columns). No table, policy, grant or
-- security_invoker change. The view stays security_invoker = true, so the caller's RLS on devices still applies.
-- Rollback (forward-only, new migration): recreate the view from migration 20261107000001 without sensor_id.
create or replace view public.plant_status with (security_invoker = true) as
select p.id as plant_id, p.owner_id, p.name, p.location_type, p.area, p.soil_type, p.species, p.city,
       p.dry_threshold_pct, p.wet_threshold_pct,
       d.id as device_id, d.name as device_name, d.last_seen_at, d.forecast_h, d.forecast_at,
       r.ts as reading_ts, r.moisture_pct, r.temp_c, r.rh_pct, r.lux, r.vbat_mv,
       coalesce((select array_agg(a.kind order by a.opened_at) from public.alerts a
                  where a.device_id = d.id and a.resolved_at is null), '{}') as open_alerts,
       d.hw_id as sensor_id
from public.plants p
left join public.devices d on d.plant_id = p.id
left join lateral (select * from public.readings x where x.device_id = d.id and x.plausible
                    order by x.ts desc limit 1) r on true;
