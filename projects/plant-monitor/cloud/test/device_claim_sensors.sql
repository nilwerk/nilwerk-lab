-- 7.7 / ADR-019 step 5 (A-232, A-236): device_claim_sensors() from migration 20261215000016.
-- Checks: (1) happy path: hub + 2 sensors get devices rows owned by the token user and one credential each, claim token used;
-- (2) credentials hold the given SHA-256 bytes, never plaintext; (3) a sensor owned by ANOTHER user refuses the whole claim:
-- no hub row, no credential, claim token stays unused (one transaction); (4) hub owned by another user refused;
-- (5) 16 sensors pass, 17 and an empty list are refused; (6) bad shapes (dup hw_id, hub as sensor, bad hash) refused, token unused;
-- (7) a used or unknown claim token is refused; (8) re-claim by the same user rotates credentials and keeps the plant link, a new
-- owner gets no old plant link; (9) only service_role can execute (anon, authenticated cannot).
-- Runs after migrations + stub_auth + grants on an EMPTY database (own fixtures, no seed).
\set ON_ERROR_STOP on
insert into auth.users(id) values ('00000000-0000-0000-0000-0000000000e1'), ('00000000-0000-0000-0000-0000000000e2');
create or replace function pg_temp.ct(n int, u uuid) returns text language sql as $$
  with i as (insert into public.claim_tokens(token_hash, user_id, expires_at)
    values (sha256(('ct' || n)::bytea), u, now() + interval '15 min') returning 1) select encode(sha256(('ct' || n)::bytea), 'hex') from i $$;
create or replace function pg_temp.h(s text) returns text language sql as $$ select encode(sha256(s::bytea), 'hex') $$;
create or replace function pg_temp.sens(prefix text, n int) returns jsonb language sql as $$
  select jsonb_agg(jsonb_build_object('hw_id', 'nw-' || prefix || lpad(to_hex(i), 11 - length(prefix) + 1, '0'), 'token_hash', pg_temp.h('tok' || prefix || i)) order by i)
  from generate_series(1, n) i $$;
set role service_role;

-- (1) + (2)
do $$ declare r jsonb; ct text := pg_temp.ct(1, '00000000-0000-0000-0000-0000000000e1'); n int; hub uuid; begin
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok1'), 'nw-e1e1e1e1e101', 'Hub', '1.0',
    jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1a1', 'token_hash', pg_temp.h('s1')), jsonb_build_object('hw_id', 'nw-e1e1e1e1e1a2', 'token_hash', pg_temp.h('s2'))));
  if r->>'error' is not null or r->>'device_id' is null then raise exception 'FAIL (1) %', r; end if;
  select count(*) into n from public.devices where hw_id in ('nw-e1e1e1e1e101','nw-e1e1e1e1e1a1','nw-e1e1e1e1e1a2') and owner_id = '00000000-0000-0000-0000-0000000000e1';
  if n <> 3 then raise exception 'FAIL (1) % device rows owned, want 3', n; end if;
  select count(*) into n from public.device_credentials c join public.devices d on d.id = c.device_id where d.hw_id like 'nw-e1e1e1e1e1%';
  if n <> 3 then raise exception 'FAIL (1) % credentials, want 3', n; end if;
  if not exists (select 1 from public.claim_tokens where token_hash = decode(ct, 'hex') and used_at is not null and device_id = (r->>'device_id')::uuid) then raise exception 'FAIL (1) claim token not marked used'; end if;
  if not exists (select 1 from public.devices where hw_id = 'nw-e1e1e1e1e101' and name = 'Hub' and fw_version = '1.0') then raise exception 'FAIL (1) hub name/fw not stored'; end if;
  raise notice 'ok (1) hub + 2 sensors claimed in one call, one credential each, claim token used';
  if not exists (select 1 from public.device_credentials c join public.devices d on d.id = c.device_id where d.hw_id = 'nw-e1e1e1e1e1a2' and c.token_hash = sha256('s2'::bytea)) then raise exception 'FAIL (2) credential is not the given SHA-256'; end if;
  raise notice 'ok (2) credential bytes = the hash that was passed (no plaintext path exists)';
end $$;

-- (3) sensor owned by another user: whole claim refused, nothing written, token unused
insert into public.devices(hw_id, owner_id, claimed_at) values ('nw-e2e2e2e2e2a1', '00000000-0000-0000-0000-0000000000e2', now());
do $$ declare r jsonb; ct text := pg_temp.ct(2, '00000000-0000-0000-0000-0000000000e1'); n int; begin
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok2'), 'nw-e1e1e1e1e102', null, '1.0',
    jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1b1', 'token_hash', pg_temp.h('b1')), jsonb_build_object('hw_id', 'nw-e2e2e2e2e2a1', 'token_hash', pg_temp.h('b2'))));
  if r->>'error' is distinct from 'device_owned' then raise exception 'FAIL (3) %', r; end if;
  if exists (select 1 from public.devices where hw_id in ('nw-e1e1e1e1e102', 'nw-e1e1e1e1e1b1')) then raise exception 'FAIL (3) a row was written'; end if;
  if exists (select 1 from public.device_credentials c join public.devices d on d.id = c.device_id where d.hw_id = 'nw-e2e2e2e2e2a1') then raise exception 'FAIL (3) credential written for the foreign sensor'; end if;
  if exists (select 1 from public.claim_tokens where token_hash = decode(ct, 'hex') and used_at is not null) then raise exception 'FAIL (3) claim token was used'; end if;
  raise notice 'ok (3) sensor owned by another user: device_owned, no row, no credential, claim token unused';
  -- (4) hub owned by another user
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok3'), 'nw-e2e2e2e2e2a1', null, '1.0', jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1b1', 'token_hash', pg_temp.h('b1'))));
  if r->>'error' is distinct from 'device_owned' or exists (select 1 from public.devices where hw_id = 'nw-e1e1e1e1e1b1') then raise exception 'FAIL (4) %', r; end if;
  raise notice 'ok (4) hub owned by another user: device_owned, nothing written';
end $$;

-- (5) cap 16
do $$ declare r jsonb; ct text := pg_temp.ct(3, '00000000-0000-0000-0000-0000000000e1'); n int; begin
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok4'), 'nw-e1e1e1e1e103', null, '1.0', pg_temp.sens('c', 17));
  if r->>'error' is distinct from 'invalid_sensors' then raise exception 'FAIL (5) 17 sensors: %', r; end if;
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok4'), 'nw-e1e1e1e1e103', null, '1.0', '[]'::jsonb);
  if r->>'error' is distinct from 'invalid_sensors' then raise exception 'FAIL (5) empty list: %', r; end if;
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok4'), 'nw-e1e1e1e1e103', null, '1.0', null);
  if r->>'error' is distinct from 'invalid_sensors' then raise exception 'FAIL (5) null list: %', r; end if;
  if exists (select 1 from public.devices where hw_id = 'nw-e1e1e1e1e103') then raise exception 'FAIL (5) row written by a refused call'; end if;
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok4'), 'nw-e1e1e1e1e103', null, '1.0', pg_temp.sens('c', 16));
  if r->>'error' is not null then raise exception 'FAIL (5) 16 sensors: %', r; end if;
  raise notice 'ok (5) 16 sensors pass, 17 / empty / null refused (invalid_sensors, nothing written)';
end $$;

-- (6) bad shapes, token stays unused
do $$ declare r jsonb; ct text := pg_temp.ct(4, '00000000-0000-0000-0000-0000000000e1'); bad jsonb; begin
  foreach bad in array array[
    jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1d1', 'token_hash', pg_temp.h('x')), jsonb_build_object('hw_id', 'nw-e1e1e1e1e1d1', 'token_hash', pg_temp.h('y'))),
    jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e104', 'token_hash', pg_temp.h('x'))),
    jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1d2', 'token_hash', 'not-a-hash')),
    jsonb_build_array(jsonb_build_object('hw_id', 'NW-BAD', 'token_hash', pg_temp.h('x'))),
    jsonb_build_array(to_jsonb('nw-e1e1e1e1e1d3'::text))] loop
    r := public.device_claim_sensors(ct, pg_temp.h('hubtok5'), 'nw-e1e1e1e1e104', null, '1.0', bad);
    if r->>'error' is distinct from 'invalid_sensors' then raise exception 'FAIL (6) % -> %', bad, r; end if;
  end loop;
  r := public.device_claim_sensors(ct, 'zz', 'nw-e1e1e1e1e104', null, '1.0', jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1d4', 'token_hash', pg_temp.h('x'))));
  if r->>'error' is distinct from 'invalid_sensors' then raise exception 'FAIL (6) bad hub hash: %', r; end if;
  if exists (select 1 from public.claim_tokens where token_hash = decode(ct, 'hex') and used_at is not null) or exists (select 1 from public.devices where hw_id like 'nw-e1e1e1e1e1d%') then raise exception 'FAIL (6) refused call changed data'; end if;
  raise notice 'ok (6) duplicate, hub-as-sensor, bad hash, bad hw_id, non-object item refused; claim token unused';
end $$;

-- (7) used and unknown claim tokens
do $$ declare r jsonb; one jsonb := jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1f1', 'token_hash', pg_temp.h('x'))); begin
  r := public.device_claim_sensors(encode(sha256('ct1'::bytea), 'hex'), pg_temp.h('hubtok6'), 'nw-e1e1e1e1e105', null, '1.0', one);
  if r->>'error' is distinct from 'claim_token_invalid' then raise exception 'FAIL (7) used token: %', r; end if;
  r := public.device_claim_sensors(pg_temp.h('nope'), pg_temp.h('hubtok6'), 'nw-e1e1e1e1e105', null, '1.0', one);
  if r->>'error' is distinct from 'claim_token_invalid' then raise exception 'FAIL (7) unknown token: %', r; end if;
  if exists (select 1 from public.devices where hw_id in ('nw-e1e1e1e1e105', 'nw-e1e1e1e1e1f1')) then raise exception 'FAIL (7) row written'; end if;
  raise notice 'ok (7) used / unknown claim token: claim_token_invalid, nothing written';
end $$;

-- (8) re-claim: same user rotates credential and keeps plant link; new owner loses the old plant link
reset role;
insert into public.plants(id, owner_id, name, location_type, soil_type) values ('30000000-0000-0000-0000-0000000000e1', '00000000-0000-0000-0000-0000000000e1', 'Basil', 'house', 'potting');
update public.devices set plant_id = '30000000-0000-0000-0000-0000000000e1' where hw_id = 'nw-e1e1e1e1e1a1';
set role service_role;
do $$ declare r jsonb; ct text := pg_temp.ct(5, '00000000-0000-0000-0000-0000000000e1'); begin
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok7'), 'nw-e1e1e1e1e101', null, '1.0', jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1a1', 'token_hash', pg_temp.h('s1-new'))));
  if r->>'error' is not null then raise exception 'FAIL (8) %', r; end if;
  if not exists (select 1 from public.devices d join public.device_credentials c on c.device_id = d.id where d.hw_id = 'nw-e1e1e1e1e1a1' and d.plant_id is not null and c.token_hash = sha256('s1-new'::bytea) and c.revoked_at is null) then raise exception 'FAIL (8) same-user re-claim: credential not rotated or plant link lost'; end if;
  raise notice 'ok (8a) same-user re-claim rotates the sensor credential and keeps its plant link';
end $$;
reset role;
update public.devices set owner_id = null where hw_id = 'nw-e1e1e1e1e1a1';   -- released (FR-A08), plant link still set
set role service_role;
do $$ declare r jsonb; ct text := pg_temp.ct(6, '00000000-0000-0000-0000-0000000000e2'); begin
  r := public.device_claim_sensors(ct, pg_temp.h('hubtok8'), 'nw-e2e2e2e2e2c1', null, '1.0', jsonb_build_array(jsonb_build_object('hw_id', 'nw-e1e1e1e1e1a1', 'token_hash', pg_temp.h('s1-e2'))));
  if r->>'error' is not null then raise exception 'FAIL (8b) %', r; end if;
  if not exists (select 1 from public.devices where hw_id = 'nw-e1e1e1e1e1a1' and owner_id = '00000000-0000-0000-0000-0000000000e2' and plant_id is null) then raise exception 'FAIL (8b) new owner inherited the plant link'; end if;
  raise notice 'ok (8b) released sensor claimed by a new owner: no inherited plant link';
end $$;

-- (9) privileges
reset role;
do $$ declare ro text; begin
  foreach ro in array array['anon', 'authenticated'] loop
    if has_function_privilege(ro, 'public.device_claim_sensors(text,text,text,text,text,jsonb)', 'execute') then raise exception 'FAIL (9) % can execute', ro; end if;
  end loop;
  if not has_function_privilege('service_role', 'public.device_claim_sensors(text,text,text,text,text,jsonb)', 'execute') then raise exception 'FAIL (9) service_role cannot execute'; end if;
  raise notice 'ok (9) only service_role can execute device_claim_sensors';
end $$;
