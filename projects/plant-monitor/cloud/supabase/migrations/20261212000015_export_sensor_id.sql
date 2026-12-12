-- A-223 (option b): GET /export readings carry sensor_id, read by JOIN to devices.hw_id (no column in readings).
-- Only change against migration 20261117000008_export_account.sql: the readings row is to_jsonb(x) joined to devices, plus
-- 'sensor_id' = devices.hw_id. Additive: JSON gains one key, CSV (cloud/supabase/functions/_shared/export.ts) gains one last column.
-- Still service_role only, owner filter unchanged. Every other key is copied unchanged from migration 8.
-- Requirements: NFR-07 (export returns all user data, the step before deletion), FR-A01 (account flow: export, then delete), NFR-06 (owner filter, service_role only).
-- ADR-019a item 2 (sensor_id equals the token's device hw_id) and item 4 (one devices row per sensor) make the join the same value.
-- Rollback (forward-only): recreate export_account from migration 20261117000008 (drops the key again).
create or replace function public.export_account(p_user uuid) returns jsonb
language plpgsql stable security definer set search_path = public set timezone = 'UTC' as $$
declare r jsonb;
begin
  if p_user is null then raise exception 'p_user required'; end if;
  select jsonb_build_object(
    'profile',         (select to_jsonb(p) from public.profiles p where p.id = p_user),
    'plants',          coalesce((select jsonb_agg(to_jsonb(x) order by x.created_at, x.id) from public.plants x where x.owner_id = p_user), '[]'),
    'devices',         coalesce((select jsonb_agg(to_jsonb(x) order by x.created_at, x.id) from public.devices x where x.owner_id = p_user), '[]'),
    'readings',        coalesce((select jsonb_agg(to_jsonb(x) || jsonb_build_object('sensor_id', dv.hw_id) order by x.ts, x.device_id)
                                   from public.readings x join public.devices dv on dv.id = x.device_id where x.owner_id = p_user), '[]'),
    'readings_hourly', coalesce((select jsonb_agg(to_jsonb(x) order by x.hour, x.device_id) from public.readings_hourly x where x.owner_id = p_user), '[]'),
    'events',          coalesce((select jsonb_agg(to_jsonb(x) order by x.ts, x.id) from public.events x where x.owner_id = p_user), '[]'),
    'alerts',          coalesce((select jsonb_agg(to_jsonb(x) order by x.opened_at, x.id) from public.alerts x where x.owner_id = p_user), '[]'),
    'tips',            coalesce((select jsonb_agg(to_jsonb(x) order by x.generated_at, x.id) from public.tips x where x.owner_id = p_user), '[]'),
    'photo_rows',      coalesce((select jsonb_agg(jsonb_build_object('id', x.id, 'plant_id', x.plant_id, 'taken_at', x.taken_at, 'storage_path', x.storage_path)
                                                  order by x.taken_at, x.id) from public.plant_images x where x.owner_id = p_user), '[]')
  ) into r;
  return r;
end $$;

revoke all on function public.export_account(uuid) from public, anon, authenticated;
grant execute on function public.export_account(uuid) to service_role;
