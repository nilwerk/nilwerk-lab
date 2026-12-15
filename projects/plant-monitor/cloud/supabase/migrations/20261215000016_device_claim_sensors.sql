-- 7.7 / ADR-019 step 5 (A-232 option a, A-236): POST /device-claim with `sensors`.
-- One function = one transaction: the hub's devices row, each sensor's devices row, their device_credentials, and the claim token
-- marked used. Any refusal returns an error object BEFORE the first write, so a refused claim leaves the claim token unused and
-- no row behind. Same ownership rules as device_claim() for the hub and for every sensor.
-- Hashes only (ADR-004): p_token_hash and each p_sensors[].token_hash are lower-case hex SHA-256 of tokens made by the edge function;
-- no plaintext token reaches the database. service_role only (revoked from public, anon, authenticated). At most 16 sensors.
-- p_sensors: [{"hw_id": "nw-<12 hex>", "token_hash": "<64 hex>"}, ...] in request order.
-- Errors (jsonb {error}): claim_token_invalid, device_owned (hub or any sensor owned by another user), invalid_sensors (shape; the
-- edge function validates first, this is the second line of defence).
create or replace function public.device_claim_sensors(p_claim_hash text, p_token_hash text, p_hw_id text, p_name text, p_fw text, p_sensors jsonb)
returns jsonb
language plpgsql security definer set search_path = public as $$
declare
  ct public.claim_tokens; d public.devices; sd public.devices; s jsonb; r record;
begin
  -- shape checks first (nothing locked, nothing written)
  if p_sensors is null or jsonb_typeof(p_sensors) <> 'array' or jsonb_array_length(p_sensors) not between 1 and 16
     or p_token_hash !~ '^[0-9a-f]{64}$' then
    return jsonb_build_object('error', 'invalid_sensors');
  end if;
  for s in select * from jsonb_array_elements(p_sensors) loop
    if jsonb_typeof(s) <> 'object' or (s->>'hw_id') is null or (s->>'hw_id') !~ '^nw-[0-9a-f]{12}$'
       or (s->>'token_hash') is null or (s->>'token_hash') !~ '^[0-9a-f]{64}$' or (s->>'hw_id') = p_hw_id then
      return jsonb_build_object('error', 'invalid_sensors');
    end if;
  end loop;
  if (select count(distinct x->>'hw_id') from jsonb_array_elements(p_sensors) x) <> jsonb_array_length(p_sensors) then
    return jsonb_build_object('error', 'invalid_sensors');
  end if;

  select * into ct from public.claim_tokens where token_hash = decode(p_claim_hash, 'hex') for update;
  if not found or ct.used_at is not null or ct.expires_at <= now() then
    return jsonb_build_object('error', 'claim_token_invalid');
  end if;

  -- ownership check for hub and every sensor before any write; lock in hw_id order so two claims cannot deadlock
  for r in select hw from (select p_hw_id as hw union all select x->>'hw_id' from jsonb_array_elements(p_sensors) x) h order by hw loop
    select * into sd from public.devices where hw_id = r.hw for update;
    if found and sd.owner_id is not null and sd.owner_id <> ct.user_id then
      return jsonb_build_object('error', 'device_owned');       -- claim token stays unused
    end if;
  end loop;

  -- hub (same as device_claim)
  select * into d from public.devices where hw_id = p_hw_id;
  if not found then
    insert into public.devices(hw_id, owner_id, name, claimed_at, fw_version)
      values (p_hw_id, ct.user_id, p_name, now(), p_fw) returning * into d;
  else
    update public.devices set owner_id = ct.user_id, claimed_at = now(), name = coalesce(p_name, name), fw_version = p_fw,
           plant_id = case when d.owner_id = ct.user_id then plant_id else null end   -- a new owner never inherits the old plant link
      where id = d.id returning * into d;
  end if;
  insert into public.device_credentials(device_id, token_hash) values (d.id, decode(p_token_hash, 'hex'))
    on conflict (device_id) do update set token_hash = excluded.token_hash, created_at = now(), revoked_at = null;

  -- sensors: no name, no firmware version known here (the sensor reports its own at its first ingest)
  for s in select * from jsonb_array_elements(p_sensors) loop
    select * into sd from public.devices where hw_id = s->>'hw_id';
    if not found then
      insert into public.devices(hw_id, owner_id, claimed_at) values (s->>'hw_id', ct.user_id, now()) returning * into sd;
    else
      update public.devices set owner_id = ct.user_id, claimed_at = now(),
             plant_id = case when sd.owner_id = ct.user_id then plant_id else null end
        where id = sd.id returning * into sd;
    end if;
    insert into public.device_credentials(device_id, token_hash) values (sd.id, decode(s->>'token_hash', 'hex'))
      on conflict (device_id) do update set token_hash = excluded.token_hash, created_at = now(), revoked_at = null;
  end loop;

  update public.claim_tokens set used_at = now(), device_id = d.id where token_hash = ct.token_hash;
  return jsonb_build_object('device_id', d.id, 'server_time', extract(epoch from now())::bigint, 'config', public.device_config(d.id));
end $$;

revoke all on function public.device_claim_sensors(text, text, text, text, text, jsonb) from public, anon, authenticated;
grant execute on function public.device_claim_sensors(text, text, text, text, text, jsonb) to service_role;
