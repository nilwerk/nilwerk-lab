-- A-223 (option b): sensor_id is read by JOIN to devices.hw_id; nothing is stored per row.
-- Checks: (1) plant_status.sensor_id = the plant's device hw_id, also with no reading yet; (2) a plant without a device has NULL;
-- (3) the view stays RLS-scoped (user V sees none of U's plant); (4) export_account readings carry sensor_id = hw_id.
-- Runs after migrations + stub_auth + grants on an EMPTY database (own fixtures, no seed), like rollup_cap.sql.
\set ON_ERROR_STOP on
insert into auth.users(id) values ('00000000-0000-0000-0000-0000000000d1'), ('00000000-0000-0000-0000-0000000000d2');
insert into public.plants(id, owner_id, name, location_type, soil_type) values
  ('30000000-0000-0000-0000-0000000000d1', '00000000-0000-0000-0000-0000000000d1', 'Basil', 'house', 'potting'),
  ('30000000-0000-0000-0000-0000000000d2', '00000000-0000-0000-0000-0000000000d1', 'Mint', 'balcony', 'potting');
insert into public.devices(id, hw_id, owner_id, plant_id) values
  ('20000000-0000-0000-0000-0000000000d1', 'nw-d1e2f3a4b5c6', '00000000-0000-0000-0000-0000000000d1', '30000000-0000-0000-0000-0000000000d1');
-- one plausible reading on the device (v1 style: nothing names a sensor, the join still gives hw_id)
insert into public.readings(device_id, ts, owner_id, plant_id, moisture_pct, plausible) values
  ('20000000-0000-0000-0000-0000000000d1', '2026-06-01 10:00+00', '00000000-0000-0000-0000-0000000000d1', '30000000-0000-0000-0000-0000000000d1', 40, true);

-- (1) and (2): as the owner (plant with device and reading; plant with no device)
set role authenticated;
select set_config('request.uid', '00000000-0000-0000-0000-0000000000d1', false) \gset
do $$ declare v text; begin
  select sensor_id into v from public.plant_status where plant_id = '30000000-0000-0000-0000-0000000000d1';
  if v is distinct from 'nw-d1e2f3a4b5c6' then raise exception 'FAIL (1) plant_status.sensor_id = %, want the device hw_id', v; end if;
  raise notice 'ok (1) plant_status.sensor_id is the device hw_id (v1 row, no sensor_id stored)';
  select sensor_id into v from public.plant_status where plant_id = '30000000-0000-0000-0000-0000000000d2';
  if v is not null then raise exception 'FAIL (2) plant without device shows %', v; end if;
  raise notice 'ok (2) plant without a device: sensor_id is NULL';
end $$;

-- (3) RLS: user V (d2) sees neither plant
select set_config('request.uid', '00000000-0000-0000-0000-0000000000d2', false) \gset
do $$ declare n int; begin
  select count(*) into n from public.plant_status where owner_id = '00000000-0000-0000-0000-0000000000d1';
  if n <> 0 then raise exception 'FAIL (3) user V sees % of U plant rows', n; end if;
  raise notice 'ok (3) plant_status is RLS-scoped: user V sees no rows of U';
end $$;
reset role;

-- (4) export: readings of U carry sensor_id = hw_id (service role path, as the edge function calls it)
do $$ declare r jsonb; begin
  r := public.export_account('00000000-0000-0000-0000-0000000000d1');
  if (r->'readings'->0->>'sensor_id') is distinct from 'nw-d1e2f3a4b5c6' then
    raise exception 'FAIL (4) export readings[0].sensor_id = %', r->'readings'->0->>'sensor_id'; end if;
  if (r->'readings'->0 ? 'sensor_id') is not true then raise exception 'FAIL (4) key missing'; end if;
  raise notice 'ok (4) export_account readings carry sensor_id = devices.hw_id';
end $$;
select 'SENSOR_ID_JOIN OK' as result;
