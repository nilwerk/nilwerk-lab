-- ADR-019a (A-196): per-sensor sensor_id on the device report. ingest_batch changes from 20261205000012_ingest_hub_v2.sql in one way only:
--   A report that names a sensor_id must name the device that the token belongs to (its hw_id). Otherwise: 'device_mismatch',
--   nothing is written (NFR-06: a token writes only its own device). The check runs before any insert, like the device_id check.
-- sensor_id is not stored (no column); the field is optional, so a v1 report without it is unchanged. Grants stay (create or replace keeps them).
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
    insert into public.readings(device_id, ts, owner_id, plant_id, moisture_pct, moisture_raw, temp_c, rh_pct, lux, vbat_mv, plausible, received_at)
    select d.id, ts, d.owner_id, d.plant_id, m, mr, t, rh, lx, vb, public.reading_is_plausible(t, rh, lx, vb, m), p_received_at from s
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
