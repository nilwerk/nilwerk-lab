-- A-214 (owner decision, Arsany 10 Dec 2026, option a): store sensor_id per sensor. ADR-019a, FR-D01, NFR-06.
-- 1. readings.sensor_id: nullable text, the sensor a reading came from (nw- plus 12 lower-case hex). NULL for a v1 report
--    without sensor_id, so v1 devices store as before. The CHECK guards the stored format in the database, not only in code.
--    Nullable column without a default: a metadata-only change, no table rewrite, no backfill (old rows stay NULL).
-- LOCKS (per statement; PostgreSQL holds each lock until the transaction that runs this file ends):
--    alter table ... add column          ACCESS EXCLUSIVE, metadata only, no scan, no rewrite (brief).
--    add constraint ... NOT VALID        ACCESS EXCLUSIVE, metadata only: the CHECK is enforced on every new or updated row
--                                        at once, but existing rows are not scanned.
--    The CHECK is validated (scan of readings) in 20261210000015_readings_sensor_id_validate.sql, a separate file, so the scan
--    does not run under the ACCESS EXCLUSIVE lock above. VALIDATE takes SHARE UPDATE EXCLUSIVE: reads and writes continue.
-- 2. ingest_batch changes from 20261205000013_ingest_sensor_id.sql in one way only: each reading stores the validated
--    sensor_id. The device_mismatch check, the clock skew, the events, the alerts and the reply are unchanged.
-- 3. plant_status exposes sensor_id as its last column. The existing columns and security_invoker stay as they are.
-- RLS: unchanged. No policy, grant or table-level security change. create or replace keeps the grants on the function and the view.
-- Forward-only. Rollback is a new migration (see the PR body), not an edit to this file.

alter table public.readings add column sensor_id text;
alter table public.readings add constraint readings_sensor_id_format
  check (sensor_id is null or sensor_id ~ '^nw-[0-9a-f]{12}$') not valid;

create or replace function public.ingest_batch(p_token_hash text, p_report jsonb, p_received_at timestamptz default now()) returns jsonb
language plpgsql security definer set search_path = public as $$
declare
  c public.device_credentials; d public.devices;
  v_skew bigint; v_total int; v_acc int; v_imp int;
begin
  select * into c from public.device_credentials where token_hash = decode(p_token_hash, 'hex');
  if not found then return jsonb_build_object('error', 'token_invalid'); end if;
  select * into d from public.devices where id = c.device_id for update;
  if c.revoked_at is not null or d.owner_id is null then return jsonb_build_object('error', 'token_revoked'); end if;
  if (p_report ? 'device_id') and p_report->>'device_id' is distinct from d.hw_id then
    return jsonb_build_object('error', 'device_mismatch');
  end if;
  if (p_report ? 'sensor_id') and p_report->>'sensor_id' is distinct from d.hw_id then
    return jsonb_build_object('error', 'device_mismatch');
  end if;

  v_skew := extract(epoch from p_received_at)::bigint - (p_report->>'sent_at')::bigint;
  if abs(v_skew) <= 120 then v_skew := 0; end if;
  v_total := jsonb_array_length(p_report->'samples');

  with s as (
    select to_timestamp((x->>'ts')::bigint + v_skew) ts,
           (x->>'moisture_pct')::real m, (x->>'moisture_raw')::int mr, (x->>'temp_c')::real t,
           (x->>'rh_pct')::real rh, (x->>'lux')::real lx, (x->>'vbat_mv')::int vb
    from jsonb_array_elements(p_report->'samples') x
  ), ins as (
    insert into public.readings(device_id, ts, owner_id, plant_id, moisture_pct, moisture_raw, temp_c, rh_pct, lux, vbat_mv, plausible, received_at, sensor_id)
    select d.id, ts, d.owner_id, d.plant_id, m, mr, t, rh, lx, vb, public.reading_is_plausible(t, rh, lx, vb, m), p_received_at,
           p_report->>'sensor_id'      -- validated above (format in lib.ts, = d.hw_id here); NULL for a v1 report without it
    from s
    on conflict (device_id, ts) do nothing
    returning plausible
  ) select count(*), count(*) filter (where not plausible) into v_acc, v_imp from ins;

  insert into public.events(device_id, owner_id, plant_id, ts, type, critical, received_at)
  select d.id, d.owner_id, d.plant_id, to_timestamp((e->>'ts')::bigint + v_skew), e->>'type',
         (e->>'type') in ('wetting_unexpected', 'waterlogged', 'sensor_out_of_soil', 'sensor_fault'), p_received_at
  from jsonb_array_elements(coalesce(p_report->'events', '[]'::jsonb)) e
  on conflict (device_id, ts, type) do nothing;

  update public.devices set last_seen_at = p_received_at, fw_version = coalesce(p_report->>'fw', fw_version),
    model_version = coalesce(p_report->>'model', model_version),
    forecast_h = case when p_report ? 'forecast_h' then (p_report->>'forecast_h')::numeric(5,1) else forecast_h end,
    forecast_at = case when p_report ? 'forecast_h' then p_received_at else forecast_at end,
    cal_dry_raw = coalesce((p_report#>>'{cal,dry_raw}')::int, cal_dry_raw),
    cal_wet_raw = coalesce((p_report#>>'{cal,wet_raw}')::int, cal_wet_raw),
    cal_at = case when p_report ? 'cal' then coalesce(to_timestamp((p_report#>>'{cal,at}')::bigint), p_received_at) else cal_at end
  where id = d.id;

  perform public.evaluate_alerts(d.id, p_received_at);
  return jsonb_build_object('server_time', extract(epoch from p_received_at)::bigint, 'accepted', v_acc,
    'duplicates', v_total - v_acc, 'implausible', v_imp, 'config', public.device_config(d.id),
    'fw_target', null, 'model_target', null);      -- OTA manifest (FR-D05) is a later task
end $$;

-- plant_status: same rows and columns as 20261107000001_core_schema.sql, plus r.sensor_id as the last column.
create or replace view public.plant_status with (security_invoker = true) as
select p.id as plant_id, p.owner_id, p.name, p.location_type, p.area, p.soil_type, p.species, p.city,
       p.dry_threshold_pct, p.wet_threshold_pct,
       d.id as device_id, d.name as device_name, d.last_seen_at, d.forecast_h, d.forecast_at,
       r.ts as reading_ts, r.moisture_pct, r.temp_c, r.rh_pct, r.lux, r.vbat_mv,
       coalesce((select array_agg(a.kind order by a.opened_at) from public.alerts a
                  where a.device_id = d.id and a.resolved_at is null), '{}') as open_alerts,
       r.sensor_id
from public.plants p
left join public.devices d on d.plant_id = p.id
left join lateral (select * from public.readings x where x.device_id = d.id and x.plausible
                    order by x.ts desc limit 1) r on true;
