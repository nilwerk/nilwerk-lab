-- sensor_id test (A-214, ADR-019a): readings.sensor_id is stored by ingest_batch and returned by plant_status;
-- a v1 report without sensor_id still works and stores NULL; the CHECK rejects a malformed stored value.
-- Runs after migrations + stub_auth + grants on an EMPTY database (own fixtures; no seed). Fixed timestamps, no clock dependency.
\set ON_ERROR_STOP on
insert into auth.users(id) values ('00000000-0000-0000-0000-00000000000e');
insert into public.plants(id, owner_id, name, location_type, soil_type) values
  ('30000000-0000-0000-0000-00000000000e', '00000000-0000-0000-0000-00000000000e', 'Basil', 'house', 'potting'),
  ('30000000-0000-0000-0000-0000000000f1', '00000000-0000-0000-0000-00000000000e', 'Mint',  'house', 'potting');
-- Device E: a v2 sensor (sensor_id = its hw_id). Device F: a v1 device (no sensor_id in its reports).
insert into public.devices(id, hw_id, owner_id, plant_id, claimed_at) values
  ('20000000-0000-0000-0000-00000000000e', 'nw-e1e2e3e4e5e6', '00000000-0000-0000-0000-00000000000e', '30000000-0000-0000-0000-00000000000e', now()),
  ('20000000-0000-0000-0000-0000000000f1', 'nw-f1f2f3f4f5f6', '00000000-0000-0000-0000-00000000000e', '30000000-0000-0000-0000-0000000000f1', now());
insert into public.device_credentials(device_id, token_hash) values
  ('20000000-0000-0000-0000-00000000000e', sha256(convert_to('tok-e', 'UTF8'))),
  ('20000000-0000-0000-0000-0000000000f1', sha256(convert_to('tok-f', 'UTF8')));

-- Reports: sent_at = received_at and ts = sent_at, so no clock skew shift. Values inside the plausible ranges.
select 'ingest v2 (sensor_id) -> ' || (public.ingest_batch(encode(sha256(convert_to('tok-e', 'UTF8')), 'hex'),
  '{"v":1,"sent_at":1780000000,"trigger":"scheduled","fw":"2.0.0","sensor_id":"nw-e1e2e3e4e5e6","samples":[{"ts":1780000000,"moisture_pct":40,"temp_c":21,"rh_pct":50,"lux":500,"vbat_mv":3800}]}'::jsonb,
  to_timestamp(1780000000)))::text as result \gset
\echo :result

select 'ingest v1 (no sensor_id) -> ' || (public.ingest_batch(encode(sha256(convert_to('tok-f', 'UTF8')), 'hex'),
  '{"v":1,"sent_at":1780000000,"trigger":"scheduled","fw":"1.0.0","samples":[{"ts":1780000000,"moisture_pct":35,"temp_c":20,"rh_pct":55,"lux":400,"vbat_mv":3700}]}'::jsonb,
  to_timestamp(1780000000)))::text as result \gset
\echo :result

-- Checks. Each one raises on failure, so ON_ERROR_STOP stops the stage with a non-zero exit code.
do $$
begin
  -- (1) the v2 reading stores the sensor_id
  if (select sensor_id from public.readings where device_id = '20000000-0000-0000-0000-00000000000e') is distinct from 'nw-e1e2e3e4e5e6' then
    raise exception 'FAIL (1) readings.sensor_id not stored for the v2 reading'; end if;
  -- (2) plant_status returns the sensor_id of the plant's latest plausible reading
  if (select sensor_id from public.plant_status where plant_id = '30000000-0000-0000-0000-00000000000e') is distinct from 'nw-e1e2e3e4e5e6' then
    raise exception 'FAIL (2) plant_status does not return the sensor_id'; end if;
  -- (3) the v1 reading is accepted (no error) and stores NULL, as before
  if (select sensor_id from public.readings where device_id = '20000000-0000-0000-0000-0000000000f1') is not null then
    raise exception 'FAIL (3) v1 reading stored a sensor_id'; end if;
  if (select count(*) from public.plant_status where plant_id = '30000000-0000-0000-0000-0000000000f1' and moisture_pct = 35) <> 1 then
    raise exception 'FAIL (3) v1 reading not returned by plant_status'; end if;
  -- (4) the CHECK rejects a malformed stored sensor_id
  begin
    insert into public.readings(device_id, ts, owner_id, sensor_id)
      values ('20000000-0000-0000-0000-00000000000e', to_timestamp(1780000600), '00000000-0000-0000-0000-00000000000e', 'NW-E1E2E3E4E5E6');
    raise exception 'FAIL (4) malformed sensor_id was stored';
  exception when check_violation then null;
  end;
  raise notice 'ok';
end $$;
select 'ok  sensor_id: v2 stored and returned by plant_status; v1 stored NULL and returned; malformed value rejected by CHECK' as result;
