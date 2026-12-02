-- Roll-up cap test (F-09, A-170, A-181; NFR-13): rollup_readings() as replaced by migration 20261129000011_rollup_cap_hourly_n.sql.
-- Checks: (1) n is capped at 4, the check's maximum; (2) the capped hour is still rolled up from ALL its plausible samples;
-- (3) exactly one roll-up row per device and hour, the current hour is not rolled up, and one hour cannot abort the batch;
-- (4) raw readings are never deleted by the roll-up; (5) a second run changes nothing.
-- Runs after migrations + stub_auth + grants on an EMPTY database (own fixtures; no seed), like retention.sql.
-- Fixed past timestamps, so the result does not depend on the clock. Only the current-hour sample uses now().
\set ON_ERROR_STOP on
insert into auth.users(id) values ('00000000-0000-0000-0000-00000000000c');
insert into public.devices(id, hw_id, owner_id, claimed_at) values
  ('20000000-0000-0000-0000-00000000000c', 'nw-c1d2e3f4a5b6', '00000000-0000-0000-0000-00000000000c', now());

-- Fixture (device C, owner C; all UTC, complete hours in June 2026, plus one sample in the current hour):
--   H1 10:00  6 plausible samples, moisture 10,20,30,40,50,60  -> n 4 (capped), avg 35, min 10, max 60 (all 6 used, not the first 4)
--   H2 11:00  4 plausible samples, moisture 40 each            -> n 4 (exactly at the cap)
--   H3 12:00  2 plausible (20, 30) + 1 implausible (99)         -> n 2, avg 25, min 20, max 30 (implausible excluded)
--   H4 13:00  1 plausible sample, moisture 70                   -> n 1
--   current hour: 1 plausible sample at now()                   -> no roll-up row (hour not complete)
insert into public.readings(device_id, ts, owner_id, moisture_pct, vbat_mv, plausible) values
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:00+00', '00000000-0000-0000-0000-00000000000c', 10, 3800, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:10+00', '00000000-0000-0000-0000-00000000000c', 20, 3850, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:20+00', '00000000-0000-0000-0000-00000000000c', 30, 3900, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:30+00', '00000000-0000-0000-0000-00000000000c', 40, 3900, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:40+00', '00000000-0000-0000-0000-00000000000c', 50, 3900, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 10:50+00', '00000000-0000-0000-0000-00000000000c', 60, 3900, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 11:00+00', '00000000-0000-0000-0000-00000000000c', 40, 3700, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 11:15+00', '00000000-0000-0000-0000-00000000000c', 40, 3700, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 11:30+00', '00000000-0000-0000-0000-00000000000c', 40, 3700, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 11:45+00', '00000000-0000-0000-0000-00000000000c', 40, 3700, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 12:00+00', '00000000-0000-0000-0000-00000000000c', 20, 3600, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 12:15+00', '00000000-0000-0000-0000-00000000000c', 30, 3600, true),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 12:30+00', '00000000-0000-0000-0000-00000000000c', 99, 3600, false),
  ('20000000-0000-0000-0000-00000000000c', '2026-06-01 13:00+00', '00000000-0000-0000-0000-00000000000c', 70, 3500, true),
  ('20000000-0000-0000-0000-00000000000c', date_trunc('hour', now()), '00000000-0000-0000-0000-00000000000c', 55, 3500, true);

-- Expected roll-up, written by hand from the fixture above (not computed by the function under test).
create temp table nw_exp (hour timestamptz primary key, n smallint, avg_m real, min_m real, max_m real, vbat_min int);
insert into nw_exp values
  ('2026-06-01 10:00+00', 4, 35, 10, 60, 3800),
  ('2026-06-01 11:00+00', 4, 40, 40, 40, 3700),
  ('2026-06-01 12:00+00', 2, 25, 20, 30, 3600),
  ('2026-06-01 13:00+00', 1, 70, 70, 70, 3500);

do $$ declare w bigint; n int; raw_before bigint; raw_after bigint; begin
  select count(*) into raw_before from public.readings where device_id = '20000000-0000-0000-0000-00000000000c';
  if raw_before <> 15 then raise exception 'fixture: expected 15 raw rows, got %', raw_before; end if;

  -- (3) one call rolls up the whole batch: H1 with 6 samples must not abort H2..H4
  w := public.rollup_readings('2026-06-01 09:00+00');
  raise notice 'rollup_readings -> % rows written', w;
  if w <> 4 then raise exception 'expected 4 roll-up rows written (H1..H4; current hour excluded), got %', w; end if;

  -- (3) exactly one row per device and hour, and none for the current hour
  select count(*) into n from public.readings_hourly where device_id = '20000000-0000-0000-0000-00000000000c';
  if n <> 4 then raise exception 'expected 4 readings_hourly rows for device C, got %', n; end if;
  select count(*) into n from public.readings_hourly where device_id = '20000000-0000-0000-0000-00000000000c' and hour >= date_trunc('hour', now());
  if n <> 0 then raise exception 'current (incomplete) hour was rolled up'; end if;
  raise notice 'per-hour row count ok: 4 rows, one per hour, none for the current hour';

  -- (1)(2) per hour: n capped as expected, and the values come from all plausible samples
  select count(*) into n from nw_exp e join public.readings_hourly h
    on h.device_id = '20000000-0000-0000-0000-00000000000c' and h.hour = e.hour
   where h.n = e.n and abs(h.moisture_avg - e.avg_m) < 0.01 and h.moisture_min = e.min_m and h.moisture_max = e.max_m and h.vbat_min_mv = e.vbat_min;
  if n <> 4 then
    raise exception 'roll-up values wrong for % of 4 hours: %', 4 - n,
      (select jsonb_agg(to_jsonb(h)) from public.readings_hourly h where h.device_id = '20000000-0000-0000-0000-00000000000c');
  end if;
  raise notice 'cap and values ok: n 4/4/2/1, H1 avg 35 from all 6 samples, H3 excludes the implausible 99';

  -- (1) no stored n above the cap, and never 0
  select count(*) into n from public.readings_hourly where readings_hourly.n > 4 or readings_hourly.n < 1;
  if n <> 0 then raise exception 'n outside 1..4 stored: % rows', n; end if;

  -- (4) raw readings are not deleted (implausible and current-hour rows included)
  select count(*) into raw_after from public.readings where device_id = '20000000-0000-0000-0000-00000000000c';
  if raw_after <> raw_before then raise exception 'roll-up deleted raw readings: % before, % after', raw_before, raw_after; end if;
  select count(*) into n from public.readings where device_id = '20000000-0000-0000-0000-00000000000c' and plausible = false;
  if n <> 1 then raise exception 'implausible raw row missing after roll-up'; end if;

  -- (5) second run is safe: same rows, same counts, raw still kept
  w := public.rollup_readings('2026-06-01 09:00+00');
  select count(*) into n from public.readings_hourly where device_id = '20000000-0000-0000-0000-00000000000c';
  if n <> 4 then raise exception 'second run created duplicate or missing roll-up rows: %', n; end if;
  select count(*) into raw_after from public.readings where device_id = '20000000-0000-0000-0000-00000000000c';
  if raw_after <> raw_before then raise exception 'second run deleted raw readings'; end if;
  raise notice 'second run ok: still 4 rows, 15 raw rows';
end $$;

-- The cap must match the table's own check (readings_hourly.n between 1 and 4): 5 is refused, 4 is accepted.
do $$ begin
  insert into public.readings_hourly(device_id, hour, owner_id, n)
    values ('20000000-0000-0000-0000-00000000000c', '2026-06-02 00:00+00', '00000000-0000-0000-0000-00000000000c', 5);
  raise exception 'readings_hourly accepted n = 5';
exception when check_violation then
  raise notice 'check ok: n = 5 refused by readings_hourly_n_check';
end $$;

\echo ROLLUP CAP OK
