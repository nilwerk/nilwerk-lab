-- A-170 (Arsany, 29 Nov: "approve the recommendation"): rollup_readings() must not abort the whole batch.
--
-- Cause: cron nw-rollup (`5 * * * *`) has failed every hour since 28 Nov 23:05 UTC. Hour 28 Nov 23:00 UTC of the
-- bench device has 5 plausible raw rows (3 with the bench plant, 2 with plant_id null: sensor readings between
-- 23:11 and 23:56 UTC, plausible). readings_hourly_n_check allows n between 1 and 4, so the single upsert
-- statement aborts and no hour of the batch is written.
--
-- Fix: cap the stored sample count at 4 (the check's maximum). The hour is still rolled up from all of its
-- plausible samples; only the count is capped, so one over-sampled hour cannot abort the batch. Everything
-- else is unchanged from migration 1 (20261107000001_core_schema.sql, which is frozen and not edited).

create or replace function public.rollup_readings(p_from timestamptz default null, p_to timestamptz default null) returns bigint
language plpgsql security definer set search_path = public as $$
declare v_n bigint;
begin
  with agg as (
    select device_id, date_trunc('hour', ts) as hour, owner_id, (array_agg(plant_id order by ts desc))[1] as plant_id,
           least(count(*), 4) as n,                                          -- readings_hourly_n_check: 1..4 (A-170)
           avg(moisture_pct) as m_avg, min(moisture_pct) as m_min, max(moisture_pct) as m_max,
           avg(temp_c) as t_avg, avg(rh_pct) as rh_avg, avg(lux) as lux_avg, min(vbat_mv) as vbat_min
    from public.readings
    where plausible
      and ts >= date_trunc('hour', coalesce(p_from, now() - interval '2 days'))
      and ts <  least(date_trunc('hour', now()), coalesce(p_to, 'infinity'))   -- complete hours only
    group by device_id, date_trunc('hour', ts), owner_id
  ), up as (
    insert into public.readings_hourly(device_id, hour, owner_id, plant_id, n, moisture_avg, moisture_min, moisture_max,
                                       temp_avg, rh_avg, lux_avg, vbat_min_mv)
    select device_id, hour, owner_id, plant_id, n::smallint, m_avg, m_min, m_max, t_avg, rh_avg, lux_avg, vbat_min from agg
    on conflict (device_id, hour) do update set
      owner_id = excluded.owner_id, plant_id = excluded.plant_id, n = excluded.n,
      moisture_avg = excluded.moisture_avg, moisture_min = excluded.moisture_min, moisture_max = excluded.moisture_max,
      temp_avg = excluded.temp_avg, rh_avg = excluded.rh_avg, lux_avg = excluded.lux_avg, vbat_min_mv = excluded.vbat_min_mv
      where excluded.n >= public.readings_hourly.n          -- never overwrite with fewer samples (raw partly deleted)
    returning 1)
  select count(*) into v_n from up;
  return v_n;
end $$;
revoke all on function public.rollup_readings(timestamptz, timestamptz) from public, anon, authenticated;
grant execute on function public.rollup_readings(timestamptz, timestamptz) to service_role;
