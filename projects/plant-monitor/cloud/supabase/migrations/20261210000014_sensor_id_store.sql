-- A-214 (Arsany, 10 Dec 2026, option a): store sensor_id per sensor, and show it in plant_status (ADR-019a, A-196).
-- Changes, in order:
--   1. public.readings gets sensor_id text (nullable: a v1 report without sensor_id stores null) with a format CHECK
--      (nw- plus 12 lower-case hex, the device-report schema pattern). Adding a nullable column without a default is metadata-only.
--   2. public.ingest_batch (create or replace, grants kept) stores the sensor_id the function already checks against d.hw_id.
--      The check itself, its order and its error ('device_mismatch') are unchanged from 20261205000013_ingest_sensor_id.sql.
--   3. public.plant_status (create or replace view, security_invoker kept) adds sensor_id as its LAST column: the sensor of the
--      plant's latest plausible reading. Appending a column keeps every existing reader working.
-- CSV/JSON export (export.ts, FR-A01): the readings export gains the column "sensor_id" (readings.csv, and readings in export.json).
-- RLS: no policy changes. readings keeps its owner/7-day policy; plant_status stays security_invoker, so the caller's RLS applies.
-- The per-sensor grain of the premium view (one row per sensor) needs more than this migration: devices.plant_id is unique,
-- so a plant has at most one device today. This migration stores the value; the row grain is a separate decision.
-- Not applied to any database. Owner applies it after review (A-214).
-- ROLLBACK (owner only; one-way for the column):
--   1. Drop the view and recreate it from 20261107000001_core_schema.sql (plant_status, without r.sensor_id), then re-grant
--      plant_status to authenticated as in test/grants.sql.
--   2. Optional: recreate ingest_batch from 20261205000013_ingest_sensor_id.sql (it then stops storing sensor_id; the device_mismatch check stays).
--   3. The readings.sensor_id column and its CHECK are NOT dropped by this rollback: dropping the column deletes the stored values.
--      Drop them only in a separate, reviewed step: alter table public.readings drop column sensor_id;  (loses data).

alter table public.readings add column if not exists sensor_id text;

-- NOT VALID first: ADD CONSTRAINT ... NOT VALID checks no existing rows. VALIDATE CONSTRAINT then scans the table in its own
-- statement. Lock note: ALTER TABLE ... ADD COLUMN and ADD CONSTRAINT take ACCESS EXCLUSIVE, which is held until the
-- transaction COMMITS. If this file runs in one transaction (supabase db push, or the SQL editor), that lock is still held
-- when VALIDATE scans, so the split does not shorten the lock there. Only separate transactions release it before the scan.
do $$
begin
  if not exists (select 1 from pg_constraint where conname = 'readings_sensor_id_format' and conrelid = 'public.readings'::regclass) then
    alter table public.readings add constraint readings_sensor_id_format
      check (sensor_id is null or sensor_id ~ '^nw-[0-9a-f]{12}$') not valid;
  end if;
end $$;
alter table public.readings validate constraint readings_sensor_id_format;   -- no-op if already valid

-- ingest_batch: the body of 20261205000013 plus one stored value (v_sensor) in the readings insert. Nothing else changes.
create or replace function public.ingest_batch(p_token_hash text, p_report jsonb, p_received_at timestamptz default now()) returns jsonb
language plpgsql security definer set search_path = public as $$
declare
  c public.device_credentials; d public.devices;
  v_skew bigint; v_total int; v_acc int; v_imp int; v_sensor text;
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
  v_sensor := p_report->>'sensor_id';                -- checked above: equals d.hw_id when present, else null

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
    select d.id, ts, d.owner_id, d.plant_id, m, mr, t, rh, lx, vb, public.reading_is_plausible(t, rh, lx, vb, m), p_received_at, v_sensor from s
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

-- plant_status: the view of 20261107000001_core_schema.sql with one column appended (r.sensor_id). Same joins, same security_invoker.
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
