// 4.B2 tests: unit tests (no database) and integration tests against a local PostgreSQL (NW_TEST_DB_URL, set by cloud/test.sh).
// Requirements: FR-D01, FR-D02, FR-D03, FR-D04, FR-A01, FR-A02, FR-A03, FR-A07, FR-A08, FR-E03, NFR-04, NFR-06, NFR-07.
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { createHash } from "node:crypto";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import { handleClaimToken, handleDeleteAccount, handleDeviceClaim, handleIngest } from "../../supabase/functions/_shared/handlers.ts";
import { sha256Hex, validateReport, type Deps } from "../../supabase/functions/_shared/lib.ts";
import { envFirst, PUBLISHABLE_KEY_NAMES, SECRET_KEY_NAMES } from "../../supabase/functions/_shared/env.ts";
import { psql, psqlDeps, setFailPhotos, storage } from "./psql_deps.ts";

const here = dirname(fileURLToPath(import.meta.url));
const fx = join(here, "../../../docs/interfaces/fixtures");
const A = "00000000-0000-0000-0000-00000000000a", B = "00000000-0000-0000-0000-00000000000b";
const C = "00000000-0000-0000-0000-00000000000c", D = "00000000-0000-0000-0000-00000000000d";   // 4.B2b: users deleted / bystander
const T0 = 1767225600;   // fixture sent_at

// ---------------------------------------------------------------- unit tests (no database)
test("NFR-06: sha256Hex is the real SHA-256 (known vector) and never the identity", async () => {
  assert.equal(await sha256Hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  assert.notEqual(await sha256Hex("tok"), "tok");
  assert.match(await sha256Hex("tok"), /^[0-9a-f]{64}$/);
});

test("4.B2b: key names prefer the new model, fall back to the legacy names the hosted runtime injects, and fail naming both", () => {
  const from = (m: Record<string, string>) => (n: string) => m[n];
  assert.equal(envFirst(from({ SUPABASE_SECRET_KEY: "new", SUPABASE_SERVICE_ROLE_KEY: "old" }), SECRET_KEY_NAMES), "new");
  assert.equal(envFirst(from({ SUPABASE_SERVICE_ROLE_KEY: "old" }), SECRET_KEY_NAMES), "old");
  assert.equal(envFirst(from({ SUPABASE_SECRET_KEY: "" , SUPABASE_SERVICE_ROLE_KEY: "old" }), SECRET_KEY_NAMES), "old");   // empty counts as unset
  assert.equal(envFirst(from({ SUPABASE_PUBLISHABLE_KEY: "new", SUPABASE_ANON_KEY: "old" }), PUBLISHABLE_KEY_NAMES), "new");
  assert.equal(envFirst(from({ SUPABASE_ANON_KEY: "old" }), PUBLISHABLE_KEY_NAMES), "old");
  assert.throws(() => envFirst(from({}), SECRET_KEY_NAMES), /SUPABASE_SECRET_KEY or SUPABASE_SERVICE_ROLE_KEY/);
  assert.throws(() => envFirst(from({}), PUBLISHABLE_KEY_NAMES), /SUPABASE_PUBLISHABLE_KEY or SUPABASE_ANON_KEY/);
});

test("FR-D04: validateReport agrees with device-report.schema.json fixtures (valid accepted, invalid rejected, 193 samples -> 413)", () => {
  const valid = JSON.parse(readFileSync(join(fx, "device-report.valid.json"), "utf8"));
  assert.equal(validateReport(valid), null);
  assert.equal(validateReport(JSON.parse(readFileSync(join(fx, "device-report.sensor-id.json"), "utf8"))), null, "ADR-019a: top-level sensor_id accepted");
  for (const f of readdirSync(join(fx, "invalid"))) {
    const v = validateReport(JSON.parse(readFileSync(join(fx, "invalid", f), "utf8")));
    assert.ok(v, `${f} must be rejected`);
    assert.equal(v.status, f.includes("193") ? 413 : 400, f);
  }
  const mk = (n: number) => ({ ...valid, samples: Array.from({ length: n }, (_, i) => ({ ts: T0 - 900 * i })) });
  assert.equal(validateReport(mk(96)), null, "96 samples (24 h offline buffer) accepted");
  assert.equal(validateReport(mk(192)), null);
  assert.equal(validateReport(mk(193))?.status, 413);
  assert.ok(validateReport({ ...valid, device_id: "x" }), "a caller cannot name a device");
  assert.equal(validateReport({ ...valid, samples: [{ ts: T0, temp_c: 999, vbat_mv: 1 }] }), null, "implausible values are stored, not rejected (FR-D01)");
});

test("NFR-06: handlers send only SHA-256 digests to the database, never plaintext tokens; 401/405 shortcuts", async () => {
  const seen: Record<string, unknown>[] = [];
  const deps: Deps = {
    rpc: async (_n, a) => { seen.push(a); return { data: { error: "token_invalid" }, error: null }; },
    getUserId: async () => null, randomBytes: (n) => new Uint8Array(n).fill(7),
    deleteUserPhotos: async () => null, deleteAuthUser: async () => null, signPhotoUrls: async () => ({ urls: {} }),
  };
  const valid = readFileSync(join(fx, "device-report.valid.json"), "utf8");
  const r = await handleIngest(new Request("http://x/ingest", { method: "POST", headers: { authorization: "Bearer SECRET-TOKEN", "x-forwarded-proto": "https" }, body: valid }), deps);
  assert.equal(r.status, 401);
  assert.equal(seen[0].p_token_hash, await sha256Hex("SECRET-TOKEN"));
  assert.ok(!JSON.stringify(seen).includes("SECRET-TOKEN"));
  assert.equal((await handleIngest(new Request("http://x/ingest", { method: "POST", headers: { "x-forwarded-proto": "https" }, body: valid }), deps)).status, 401);
  assert.equal((await handleIngest(new Request("http://x/ingest", { method: "GET" }), deps)).status, 405);
  assert.equal(seen.length, 1, "no database call without a token");
  const big = await handleIngest(new Request("http://x/ingest", { method: "POST", headers: { authorization: "Bearer t", "x-forwarded-proto": "https" }, body: " ".repeat(65 * 1024) }), deps);
  assert.equal(big.status, 413);
  assert.equal((await handleClaimToken(new Request("http://x/claim-token", { method: "POST" }), deps)).status, 401);
});

// 7.7 / ADR-019 step 5 (A-232 option a): the hub's claim also returns one token per sensor. No database: the RPC is stubbed.
test("7.7 ADR-019 step 5: claim with sensors returns one token per sensor, only SHA-256 reaches the RPC, hub path unchanged without sensors", async () => {
  const calls: { name: string; args: Record<string, any> }[] = [];
  let draws = 0;   // every randomBytes call returns different bytes, as the real CSPRNG does
  let next: unknown = { device_id: "11111111-1111-1111-1111-111111111111", server_time: 1, config: {} };
  const stub: Deps = {
    rpc: async (name, args) => { calls.push({ name, args }); return { data: next, error: null }; },
    getUserId: async () => null, randomBytes: (n) => { draws++; return new Uint8Array(n).map((_, i) => (i * 37 + draws * 101 + 5) & 255); },
    deleteUserPhotos: async () => null, deleteAuthUser: async () => null, signPhotoUrls: async () => ({ urls: {} }),
  };
  const claimReq = (body: unknown) => handleDeviceClaim(new Request("http://x/device-claim", { method: "POST", body: JSON.stringify(body) }), stub);
  const hub = "nw-aaaaaaaaaaaa", s1 = "nw-111111111111", s2 = "nw-222222222222";

  // no sensors: the existing device_claim call, no sensors in the response
  let r = await claimReq({ hw_id: hub, claim_token: "CT", fw: "1" });
  assert.equal(r.status, 200);
  assert.equal(calls[0].name, "device_claim");
  assert.equal((await r.json() as any).sensors, undefined);

  // with sensors: device_claim_sensors, one token per sensor, in request order
  next = { device_id: "11111111-1111-1111-1111-111111111111", server_time: 1, config: {}, sensor_devices: [] };
  calls.length = 0;
  r = await claimReq({ hw_id: hub, claim_token: "CT2", fw: "1", sensors: [s1, s2] });
  assert.equal(r.status, 200);
  const body = await r.json() as any;
  assert.deepEqual(body.sensors.map((x: any) => x.hw_id), [s1, s2]);
  for (const s of body.sensors) assert.match(s.device_token, /^[0-9a-f]{64}$/);
  assert.notEqual(body.sensors[0].device_token, body.sensors[1].device_token);
  assert.notEqual(body.sensors[0].device_token, body.device_token, "sensor token differs from the hub token");
  assert.equal(calls.length, 1);
  assert.equal(calls[0].name, "device_claim_sensors");
  const sent = calls[0].args.p_sensors as { hw_id: string; token_hash: string }[];
  assert.deepEqual(sent.map((x) => x.hw_id), [s1, s2]);
  assert.equal(sent[0].token_hash, await sha256Hex(body.sensors[0].device_token), "stored value is SHA-256 of the sensor token");
  assert.equal(sent[1].token_hash, await sha256Hex(body.sensors[1].device_token));
  assert.equal(calls[0].args.p_token_hash, await sha256Hex(body.device_token), "hub token stored as its SHA-256");
  assert.ok(!JSON.stringify(calls[0].args).includes(body.sensors[0].device_token), "no plaintext sensor token in the RPC call");
  assert.ok(!JSON.stringify(calls[0].args).includes(body.device_token), "no plaintext hub token in the RPC call");
  assert.equal(calls[0].args.p_claim_hash, await sha256Hex("CT2"));

  // refusals: 400 before any database call
  const before = calls.length;
  const bad: [string, unknown][] = [
    ["empty list", { hw_id: hub, claim_token: "x", fw: "1", sensors: [] }],
    ["17 sensors", { hw_id: hub, claim_token: "x", fw: "1", sensors: Array.from({ length: 17 }, (_, i) => `nw-${(i + 1).toString(16).padStart(12, "0")}`) }],
    ["duplicate", { hw_id: hub, claim_token: "x", fw: "1", sensors: [s1, s1] }],
    ["bad pattern", { hw_id: hub, claim_token: "x", fw: "1", sensors: ["nw-ZZZ"] }],
    ["not an array", { hw_id: hub, claim_token: "x", fw: "1", sensors: s1 }],
    ["hub listed as sensor", { hw_id: hub, claim_token: "x", fw: "1", sensors: [hub] }],
  ];
  for (const [name, b] of bad) assert.equal((await claimReq(b)).status, 400, name);
  assert.equal(calls.length, before, "no RPC call for a refused body");

  // a sensor owned by another user: whole claim refused, 409 device_owned
  next = { error: "device_owned" };
  r = await claimReq({ hw_id: hub, claim_token: "CT3", fw: "1", sensors: [s1] });
  assert.equal(r.status, 409);
  assert.equal((await r.json() as any).error, "device_owned");
  next = { error: "claim_token_invalid" };
  assert.equal((await claimReq({ hw_id: hub, claim_token: "CT4", fw: "1", sensors: [s1] })).status, 401);
});

// ---------------------------------------------------------------- integration tests (local PostgreSQL)
const url = process.env.NW_TEST_DB_URL;
const db = url ? { skip: false } : { skip: "NW_TEST_DB_URL not set (run via cloud/test.sh)" };
const deps = url ? psqlDeps(url, { "jwt-a": A, "jwt-b": B, "jwt-c": C, "jwt-d": D }) : (undefined as unknown as Deps);
const q = (sql: string, vars?: Record<string, string>) => { const r = psql(url!, sql, vars); assert.ok(r.ok, r.err); return r.out; };
const post = (fn: typeof handleIngest, path: string, body: unknown, auth?: string) =>
  fn(new Request(`http://x/${path}`, { method: "POST", headers: { "x-forwarded-proto": "https", ...(auth ? { authorization: `Bearer ${auth}` } : {}) }, body: JSON.stringify(body) }), deps);
async function claimToken(jwt: string) {
  const r = await handleClaimToken(new Request("http://x/claim-token", { method: "POST", headers: { authorization: `Bearer ${jwt}` } }), deps);
  return { status: r.status, body: await r.json() as Record<string, string> };
}
async function claim(jwt: string, hw: string, extra: Record<string, unknown> = {}) {
  const ct = await claimToken(jwt);
  assert.equal(ct.status, 201);
  const r = await post(handleDeviceClaim, "device-claim", { hw_id: hw, claim_token: ct.body.claim_token, fw: "0.1.0", ...extra });
  return { status: r.status, body: await r.json() as Record<string, any>, claim_token: ct.body.claim_token };
}
const samples = (n: number, from = T0, extra: Record<string, unknown> = {}) =>
  Array.from({ length: n }, (_, i) => ({ ts: from - 900 * i, moisture_pct: 40 + (i % 5), moisture_raw: 1900, temp_c: 21, rh_pct: 50, lux: 300, vbat_mv: 3900, ...extra }));
const report = (s: unknown[], extra: Record<string, unknown> = {}) => ({ v: 1, sent_at: Math.floor(Date.now() / 1000), trigger: "scheduled", fw: "0.1.0", samples: s, ...extra });
const ingest = async (tok: string, body: unknown) => { const r = await post(handleIngest, "ingest", body, tok); return { status: r.status, body: await r.json() as Record<string, any> }; };
const count = (table: string, dev: string) => Number(q(`select count(*) from public.${table} where device_id = :'d'`, { d: dev }));

let devA = "", devB = "", tokA = "", tokB = "";

test("FR-D03, FR-A03, NFR-06: claim token -> device token, hash only stored, single use", db, async () => {
  const a = await claim("jwt-a", "nw-aaaaaaaaaaaa", { name: "Basil" });
  assert.equal(a.status, 200);
  assert.match(a.body.device_token, /^[0-9a-f]{64}$/);
  assert.deepEqual(a.body.config, { sample_interval_s: 900, report_interval_s: 3600, dry_pct: 25, wet_pct: 85, low_battery_mv: 3400 });
  devA = a.body.device_id; tokA = a.body.device_token;
  assert.equal(q(`select encode(token_hash,'hex') from public.device_credentials where device_id = :'d'`, { d: devA }),
    createHash("sha256").update(tokA).digest("hex"), "stored value is SHA-256(token)");
  assert.equal(q(`select count(*) from public.device_credentials where encode(token_hash,'hex') = :'t'`, { t: tokA }), "0", "plaintext token is not stored");
  assert.equal(q(`select count(*) from public.claim_tokens where encode(token_hash,'hex') = :'t' or token_hash = convert_to(:'t','UTF8')`, { t: a.claim_token }), "0", "plaintext claim token is not stored");
  assert.equal(q(`select owner_id from public.devices where id = :'d'`, { d: devA }), A);
  const again = await post(handleDeviceClaim, "device-claim", { hw_id: "nw-aaaaaaaaaaaa", claim_token: a.claim_token, fw: "0.1.0" });
  assert.equal(again.status, 401, "claim token is single use");
  assert.equal((await again.json() as any).error, "claim_token_invalid");
  const b = await claim("jwt-b", "nw-bbbbbbbbbbbb");
  assert.equal(b.status, 200); devB = b.body.device_id; tokB = b.body.device_token;
  assert.notEqual(tokA, tokB);
});

test("FR-D03: expired and unknown claim tokens are refused; hw_id of another user -> 409 and token stays usable", db, async () => {
  const ct = await claimToken("jwt-a");
  q(`update public.claim_tokens set expires_at = now() - interval '1 second' where used_at is null and encode(token_hash,'hex') = :'h'`, { h: await sha256Hex(ct.body.claim_token) });
  const exp = await post(handleDeviceClaim, "device-claim", { hw_id: "nw-cccccccccccc", claim_token: ct.body.claim_token, fw: "1" });
  assert.equal(exp.status, 401);
  const unk = await post(handleDeviceClaim, "device-claim", { hw_id: "nw-cccccccccccc", claim_token: "nope", fw: "1" });
  assert.equal(unk.status, 401);
  const stolen = await claimToken("jwt-b");
  const r = await post(handleDeviceClaim, "device-claim", { hw_id: "nw-aaaaaaaaaaaa", claim_token: stolen.body.claim_token, fw: "1" });
  assert.equal(r.status, 409);
  assert.equal((await r.json() as any).error, "device_owned");
  assert.equal(q(`select owner_id from public.devices where id = :'d'`, { d: devA }), A, "owner unchanged");
  assert.equal(q(`select used_at is null from public.claim_tokens where encode(token_hash,'hex') = :'h'`, { h: await sha256Hex(stolen.body.claim_token) }), "t");
  assert.equal((await claimToken("bad-jwt")).status, 401);
});

test("FR-A02: unlimited devices per user (7+ devices for one user), but at most 10 open claim tokens", db, async () => {
  const owned = () => Number(q(`select count(*) from public.devices where owner_id = :'u'`, { u: A }));
  const n0 = owned();
  for (let i = 0; i < 6; i++) assert.equal((await claim("jwt-a", `nw-a0000000000${i}`)).status, 200);
  assert.equal(owned(), n0 + 6, "no cap on devices per user");
  assert.ok(owned() >= 7);
  q(`delete from public.claim_tokens where user_id = :'u'`, { u: A });
  for (let i = 0; i < 10; i++) assert.equal((await claimToken("jwt-a")).status, 201);
  const r = await handleClaimToken(new Request("http://x/claim-token", { method: "POST", headers: { authorization: "Bearer jwt-a" } }), deps);
  assert.equal(r.status, 429);
  assert.ok(r.headers.get("retry-after"));
  q(`delete from public.claim_tokens where user_id = :'u' and used_at is null`, { u: A });
});

test("FR-D04, FR-D02: 96 buffered samples in one batch are stored; replay is idempotent on (device, ts)", db, async () => {
  const first = await ingest(tokA, report(samples(96)));
  assert.equal(first.status, 200);
  assert.equal(first.body.accepted, 96); assert.equal(first.body.duplicates, 0); assert.equal(first.body.implausible, 0);
  assert.equal(first.body.fw_target, null);
  assert.equal(count("readings", devA), 96);
  const replay = await ingest(tokA, report(samples(96)));
  assert.equal(replay.status, 200, "all-duplicate batch is still 2xx so the device can clear its buffer");
  assert.equal(replay.body.accepted, 0); assert.equal(replay.body.duplicates, 96);
  assert.equal(count("readings", devA), 96);
  const overlap = await ingest(tokA, report(samples(100, T0 + 4 * 900)));   // 4 new + 96 already known
  assert.equal(overlap.body.accepted, 4); assert.equal(overlap.body.duplicates, 96);
  assert.equal(count("readings", devA), 100);
  const same = await ingest(tokA, report([{ ts: T0 + 99999, moisture_pct: 1 }, { ts: T0 + 99999, moisture_pct: 2 }]));
  assert.equal(same.body.accepted, 1, "duplicate ts inside one batch counts once");
  assert.equal(q(`select owner_id from public.readings where device_id = :'d' limit 1`, { d: devA }), A);
});

test("FR-D01: out-of-range samples are stored with plausible=false, not rejected; ts is shifted when the device clock is off", db, async () => {
  const r = await ingest(tokA, report([{ ts: T0 + 200000, temp_c: 99, moisture_pct: 50 }, { ts: T0 + 200900, temp_c: 20, moisture_pct: 50 }]));
  assert.equal(r.body.accepted, 2); assert.equal(r.body.implausible, 1);
  assert.equal(q(`select plausible from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: devA, t: String(T0 + 200000) }), "f");
  // device clock 1000 s behind the server: ts shifted by +1000 s (skew > 120 s)
  const skew = await ingest(tokB, report([{ ts: T0 + 500000 }], { sent_at: Math.floor(Date.now() / 1000) - 1000 }));
  assert.equal(skew.status, 200);
  const shifted = Number(q(`select extract(epoch from ts)::bigint - :'t' from public.readings where device_id = :'d' and ts > to_timestamp(:'t' + 900)`, { d: devB, t: String(T0 + 500000) }));
  assert.ok(Math.abs(shifted - 1000) <= 5, `ts shifted by about 1000 s, got ${shifted}`);
});

test("FR-E03, FR-A07: events stored idempotently; critical ones set critical=true and raise an alert; hourly config/forecast/cal update the device", db, async () => {
  const body = report(samples(1, T0 + 300000), { forecast_h: 36.5, cal: { dry_raw: 3000, wet_raw: 1200 }, model: "m0", events: [{ ts: T0 + 300000, type: "waterlogged" }, { ts: T0 + 300001, type: "wetting" }] });
  const r = await ingest(tokA, body);
  assert.equal(r.status, 200);
  assert.equal(q(`select string_agg(type || ':' || critical, ',' order by type) from public.events where device_id = :'d'`, { d: devA }), "waterlogged:true,wetting:false");
  await ingest(tokA, body);
  assert.equal(count("events", devA), 2, "event replay does not duplicate");
  assert.equal(q(`select string_agg(type || ':' || critical, ',' order by type) from public.events where device_id = :'d'`, { d: devA }), "waterlogged:true,wetting:false", "replay leaves rows unchanged");
  assert.equal(q(`select count(*) from public.alerts where device_id = :'d' and kind = 'waterlogged' and resolved_at is null`, { d: devA }), "1");
  assert.equal(q(`select forecast_h || '/' || cal_dry_raw || '/' || cal_wet_raw || '/' || model_version || '/' || (last_seen_at is not null) from public.devices where id = :'d'`, { d: devA }), "36.5/3000/1200/m0/true");
});

test("NFR-06: device A's token cannot write device B; the body cannot name a device; B's rows are untouched", db, async () => {
  const before = { rb: count("readings", devB), eb: count("events", devB) };
  const r = await ingest(tokA, { ...report(samples(3, T0 + 700000)), device_id: devB });
  assert.equal(r.status, 400, "device_id in the body is an unknown property");
  const ok = await ingest(tokA, report(samples(3, T0 + 700000), { events: [{ ts: T0 + 700000, type: "sensor_fault" }] }));
  assert.equal(ok.status, 200);
  assert.deepEqual({ rb: count("readings", devB), eb: count("events", devB) }, before, "nothing landed on B");
  assert.equal(q(`select count(*) from public.readings where ts = to_timestamp(:'t') and device_id = :'b'`, { t: String(T0 + 700000), b: devB }), "0");
  // same timestamps from B land on B (the idempotency key is per device, no cross-device collision)
  const rb = await ingest(tokB, report(samples(3, T0 + 700000)));
  assert.equal(rb.body.accepted, 3);
  assert.equal(q(`select count(*) from public.readings where ts = to_timestamp(:'t') and owner_id = :'u'`, { t: String(T0 + 700000), u: B }), "1");
  assert.equal(q(`select count(distinct owner_id) from public.readings where device_id = :'d'`, { d: devB }), "1");
});

test("NFR-06: unknown, malformed, revoked and released tokens get 401 and write nothing", db, async () => {
  const n = count("readings", devA);
  assert.equal((await ingest("0".repeat(64), report(samples(1, T0 + 900000)))).body.error, "token_invalid");
  assert.equal((await ingest(tokA.toUpperCase(), report(samples(1, T0 + 900000)))).status, 401, "token compare is on the exact string");
  q(`update public.device_credentials set revoked_at = now() where device_id = :'d'`, { d: devA });
  const rev = await ingest(tokA, report(samples(1, T0 + 900000)));
  assert.equal(rev.status, 401); assert.equal(rev.body.error, "token_revoked");
  q(`update public.device_credentials set revoked_at = null where device_id = :'d'`, { d: devA });
  q(`update public.devices set owner_id = null where id = :'d'`, { d: devA });   // released (FR-A08)
  assert.equal((await ingest(tokA, report(samples(1, T0 + 900000)))).body.error, "token_revoked");
  q(`update public.devices set owner_id = :'u' where id = :'d'`, { u: A, d: devA });
  assert.equal(count("readings", devA), n);
});

test("FR-D03, FR-A08: re-claiming by the same user rotates the token (old one dies); a released device can be claimed by another user", db, async () => {
  const re = await claim("jwt-a", "nw-aaaaaaaaaaaa");
  assert.equal(re.status, 200); assert.equal(re.body.device_id, devA);
  assert.equal((await ingest(tokA, report(samples(1, T0 + 950000)))).body.error, "token_invalid", "old token replaced");
  tokA = re.body.device_token;
  assert.equal((await ingest(tokA, report(samples(1, T0 + 950000)))).status, 200);
  // release (FR-A08): owner cleared, plant link deliberately LEFT in place; the next claim by another user must drop it
  const plantA = q(`insert into public.plants(owner_id,name,location_type,soil_type) values (:'u','P','house','potting') returning id`, { u: A }).split("\n")[0];
  q(`update public.devices set owner_id = null, plant_id = :'p' where id = :'d'`, { d: devA, p: plantA });
  q(`update public.device_credentials set revoked_at = now() where device_id = :'d'`, { d: devA });
  const moved = await claim("jwt-b", "nw-aaaaaaaaaaaa");
  assert.equal(moved.status, 200);
  assert.equal(q(`select owner_id from public.devices where id = :'d'`, { d: devA }), B);
  assert.equal(q(`select plant_id is null from public.devices where id = :'d'`, { d: devA }), "t", "new owner does not inherit the previous owner's plant");
  assert.equal((await ingest(tokA, report(samples(1, T0 + 960000)))).body.error, "token_invalid", "previous owner's token is dead");
  assert.equal((await ingest(moved.body.device_token, report(samples(1, T0 + 960000)))).status, 200);
  assert.equal(q(`select count(distinct owner_id) from public.readings where device_id = :'d'`, { d: devA }), "2", "history stays with the owner at recording time (FR-A08)");
});

test("NFR-06, RLS: API roles cannot call the functions or read credentials/claim tokens", db, async () => {
  for (const role of ["anon", "authenticated"]) {
    for (const sql of [
      `select public.ingest_batch('00', '{}')`, `select public.device_claim('00','00','nw-aaaaaaaaaaaa',null,'1')`,
      `select public.issue_claim_token('${A}', '00')`]) {
      const r = psql(url!, `set role ${role}; ${sql};`);
      assert.ok(!r.ok && /permission denied/.test(r.err), `${role}: ${sql} -> ${r.err}`);
    }
    for (const t of ["device_credentials", "claim_tokens"]) {   // RLS on, no policy: zero rows even where the role has table grants
      assert.equal(psql(url!, `set role ${role}; select count(*) from public.${t}`).out, role === "anon" ? "" : "0", `${role} ${t}`);
    }
  }
  assert.ok(Number(q(`select count(*) from public.device_credentials`)) >= 2, "rows exist for the superuser");
  assert.ok(psql(url!, `set role service_role; select public.device_config('${devB}')`).ok, "service_role may call them");
});

// ---------------------------------------------------------------- boundary tests (QA gaps from the PR #45 review)
test("FR-D03: a claim token lives 15 minutes (not 14, not 150)", db, async () => {
  const ct = await claimToken("jwt-a");
  const secs = Number(q(`select extract(epoch from expires_at - now())::int from public.claim_tokens where encode(token_hash,'hex') = :'h'`, { h: await sha256Hex(ct.body.claim_token) }));
  assert.ok(secs >= 15 * 60 - 5 && secs <= 15 * 60, `lifetime ${secs} s, expected 900 s`);
  const api = (Date.parse(ct.body.expires_at) - Date.now()) / 1000;
  assert.ok(api > 15 * 60 - 10 && api <= 15 * 60 + 1, `expires_at in the response is ${api} s ahead`);
  q(`delete from public.claim_tokens where user_id = :'u' and used_at is null`, { u: A });
});

test("device-report.schema.json: sent_at skew tolerance is exactly 120 s (ts shifted only beyond it)", db, async () => {
  const recv = T0 + 5_000_000;   // fixed server receive time, passed explicitly so the boundary is exact
  const dev = await claim("jwt-a", "nw-5ce000000001");   // fresh device: tokA/devA were released and re-claimed by earlier tests
  const hash = await sha256Hex(dev.body.device_token);
  const ts = (k: number) => T0 + 6_000_000 + k;
  const run = (k: number, skew: number) => {
    const rep = { v: 1, sent_at: recv - skew, trigger: "scheduled", fw: "0.1.0", samples: [{ ts: ts(k), moisture_pct: 40 }] };
    q(`select public.ingest_batch(:'h', :'r'::jsonb, to_timestamp(:'t'))`, { h: hash, r: JSON.stringify(rep), t: String(recv) });
    return Number(q(`select count(*) from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: dev.body.device_id, t: String(ts(k) + (Math.abs(skew) <= 120 ? 0 : skew)) }));
  };
  assert.equal(run(1, 120), 1, "device 120 s behind: not shifted");
  assert.equal(run(2, -120), 1, "device 120 s ahead: not shifted");
  assert.equal(run(3, 121), 1, "device 121 s behind: shifted by +121 s");
  assert.equal(run(4, -121), 1, "device 121 s ahead: shifted by -121 s");
  // the unshifted rows really are at the original ts, the shifted ones are not
  assert.equal(Number(q(`select count(*) from public.readings where device_id = :'d' and ts in (to_timestamp(:'a'), to_timestamp(:'b'))`, { d: dev.body.device_id, a: String(ts(3)), b: String(ts(4)) })), 0);
});

test("FR-D04, FR-E03: events are capped at 32 per report, samples/events/sent_at need ts >= 1700000000", () => {
  const valid = JSON.parse(readFileSync(join(fx, "device-report.valid.json"), "utf8"));
  const evs = (n: number) => Array.from({ length: n }, (_, i) => ({ ts: T0 - 60 * i, type: "wetting" }));
  assert.equal(validateReport({ ...valid, events: evs(32) }), null, "32 events accepted");
  assert.equal(validateReport({ ...valid, events: evs(33) })?.status, 400, "33 events rejected");
  assert.equal(validateReport({ ...valid, events: evs(31) }), null);
  const MIN = 1700000000;
  assert.equal(validateReport({ ...valid, sent_at: MIN }), null, "sent_at = MIN_TS accepted");
  assert.equal(validateReport({ ...valid, sent_at: MIN - 1 })?.status, 400, "sent_at = MIN_TS - 1 rejected");
  assert.equal(validateReport({ ...valid, samples: [{ ts: MIN }] }), null, "sample ts = MIN_TS accepted");
  assert.equal(validateReport({ ...valid, samples: [{ ts: MIN - 1 }] })?.status, 400, "sample ts = MIN_TS - 1 rejected");
  assert.equal(validateReport({ ...valid, events: [{ ts: MIN, type: "wetting" }] }), null, "event ts = MIN_TS accepted");
  assert.equal(validateReport({ ...valid, events: [{ ts: MIN - 1, type: "wetting" }] })?.status, 400, "event ts = MIN_TS - 1 rejected");
});

// ---------------------------------------------------------------- 4.B2b DELETE /account (FR-A01, FR-A08, NFR-07, NFR-06)
const TABLES_BY_OWNER = ["plants", "plant_images", "readings", "readings_hourly", "events", "alerts", "tips", "api_keys", "push_tokens", "claim_tokens"];
const owned = (u: string) => Object.fromEntries([["profiles", Number(q(`select count(*) from public.profiles where id = :'u'`, { u }))],
  ["auth.users", Number(q(`select count(*) from auth.users where id = :'u'`, { u }))],
  ["devices", Number(q(`select count(*) from public.devices where owner_id = :'u'`, { u }))],
  ...TABLES_BY_OWNER.map((t) => [t, Number(q(`select count(*) from public.${t} where ${t === "claim_tokens" ? "user_id" : "owner_id"} = :'u'`, { u }))])]) as Record<string, number>;
/** One user with a plant, a sensor, readings (+hourly roll-up), event, alert, tip, photo row, api key, push token, open claim token. */
function makeUser(u: string, tag: string) {   // tag: 1 hex char
  const plant = `10000000-0000-0000-0000-0000000000${tag}1`, dev = `20000000-0000-0000-0000-0000000000${tag}1`;
  q(`insert into auth.users(id,email) values (:'u', :'e')`, { u, e: `${tag}@example.test` });
  q(`insert into public.plants(id,owner_id,name,location_type,soil_type) values (:'p', :'u', 'P', 'house', 'potting');
     insert into public.devices(id,hw_id,owner_id,plant_id,claimed_at) values (:'d', 'nw-0000000000${tag}1', :'u', :'p', now());
     insert into public.device_credentials(device_id,token_hash) values (:'d', decode(repeat('${tag}${tag}', 32), 'hex'));
     insert into public.readings(device_id,ts,owner_id,plant_id,moisture_pct) select :'d', now() - g * interval '15 minutes', :'u', :'p', 40 from generate_series(0,9) g;
     select public.rollup_readings(now() - interval '1 day');
     insert into public.events(device_id,owner_id,plant_id,ts,type,critical) values (:'d', :'u', :'p', now(), 'wetting', false);
     insert into public.alerts(owner_id,device_id,plant_id,kind) values (:'u', :'d', :'p', 'too_dry');
     insert into public.tips(plant_id,owner_id,expires_at,content,guardrail_version) values (:'p', :'u', now() + interval '1 hour', '{"items":[]}', 't');
     insert into public.plant_images(plant_id,owner_id,storage_path) values (:'p', :'u', :'u' || '/' || :'p' || '/1.jpg');
     insert into public.api_keys(owner_id,name,prefix,key_hash) values (:'u', 'k', 'nwk_x', decode(repeat('${tag}${tag}', 32), 'hex'));
     insert into public.push_tokens(owner_id,expo_token) values (:'u', 'ExponentPushToken[${tag}]');
     insert into public.claim_tokens(token_hash,user_id,expires_at) values (decode(repeat('${tag}${tag}', 16), 'hex'), :'u', now() + interval '10 minutes');`, { u, p: plant, d: dev });
  return { plant, dev };
}
const NO_BODY = Symbol("no body");
const del = (auth: string | undefined, body: unknown = { confirm: "DELETE" }, method = "DELETE") =>
  handleDeleteAccount(new Request("http://x/account", { method, headers: auth ? { authorization: `Bearer ${auth}` } : {}, body: body === NO_BODY ? undefined : JSON.stringify(body) }), deps);

test("FR-A01, NFR-07: DELETE /account without or with an invalid token -> 401 and nothing is touched; wrong method -> 405", db, async () => {
  const uc = makeUser(C, "c"), ud = makeUser(D, "d");
  const before = { c: owned(C), d: owned(D) };
  assert.ok(before.c.readings === 10 && before.c.plants === 1 && before.c["plant_images"] === 1 && before.c.devices === 1, JSON.stringify(before.c));
  for (const auth of [undefined, "garbage", "jwt-unknown"]) {
    const r = await del(auth);
    assert.equal(r.status, 401, String(auth)); assert.equal((await r.json() as any).error, "unauthorized");
  }
  assert.equal((await del("jwt-c", { confirm: "DELETE" }, "POST")).status, 405);
  assert.equal((await del("jwt-c", { confirm: "DELETE" }, "PUT")).status, 405);
  assert.deepEqual({ c: owned(C), d: owned(D) }, before, "no row changed");
  assert.equal(storage.length, 0, "no storage call without a verified user");
  void uc; void ud;
});

test("FR-A01, NFR-07: body must be exactly {confirm:'DELETE'}; the body cannot name another user -> 400, nothing deleted", db, async () => {
  const before = { c: owned(C), d: owned(D) };
  for (const body of [{}, { confirm: "delete" }, { confirm: "yes" }, { confirm: "DELETE", user_id: D }, { confirm: "DELETE", id: D }, [], "DELETE", null]) {
    const r = await del("jwt-c", body);
    assert.equal(r.status, 400, JSON.stringify(body)); assert.equal((await r.json() as any).error, "bad_request");
  }
  assert.equal((await del("jwt-c", NO_BODY)).status, 400, "no body");
  assert.deepEqual({ c: owned(C), d: owned(D) }, before);
  assert.equal(storage.length, 0);
});

test("NFR-07: if photo deletion fails the account is NOT deleted (500) and a retry completes; no data lost half-way", db, async () => {
  setFailPhotos(true);
  const r = await del("jwt-c");
  assert.equal(r.status, 500); assert.equal((await r.json() as any).error, "internal");
  setFailPhotos(false);
  assert.equal(owned(C)["auth.users"], 1, "auth user still there, so the client can retry");
  assert.equal(owned(C).readings, 10);
  storage.length = 0;
});

test("FR-A01, FR-A08, NFR-07: success deletes readings, photo rows, plants, profile, auth user; devices are released and revoked; the other user is untouched", db, async () => {
  const ud = { plant: `10000000-0000-0000-0000-0000000000d1`, dev: `20000000-0000-0000-0000-0000000000d1` };
  const dBefore = owned(D);
  const r = await del("jwt-c");
  assert.equal(r.status, 204); assert.equal(await r.text(), "");
  const c = owned(C);
  for (const [k, v] of Object.entries(c)) if (k !== "devices") assert.equal(v, 0, `${k} must be empty after deletion`);
  assert.equal(c.devices, 0, "no device is owned by the deleted user anymore");
  // device row stays as unclaimed hardware, no plant link, credential revoked (its token is dead: FR-A08)
  const dev = q(`select owner_id is null, plant_id is null from public.devices where id = :'d'`, { d: "20000000-0000-0000-0000-0000000000c1" });
  assert.equal(dev, "t|t", "device released");
  assert.equal(q(`select revoked_at is not null from public.device_credentials where device_id = :'d'`, { d: "20000000-0000-0000-0000-0000000000c1" }), "t");
  assert.equal(q(`select count(*) from public.readings where device_id = :'d'`, { d: "20000000-0000-0000-0000-0000000000c1" }), "0", "readings of the released device are gone too");
  // storage was asked to delete this user's photos (and only this user's)
  assert.equal(storage.length, 1);
  assert.equal(storage[0].userId, C);
  assert.deepEqual(storage[0].knownPaths, [`${C}/10000000-0000-0000-0000-0000000000c1/1.jpg`]);
  // the bystander is complete
  assert.deepEqual(owned(D), dBefore, "user D untouched");
  assert.ok(dBefore.readings === 10 && dBefore.plants === 1 && dBefore["auth.users"] === 1 && dBefore.devices === 1);
  assert.equal(q(`select owner_id from public.devices where id = :'d'`, { d: ud.dev }), D);
  assert.equal(q(`select revoked_at is null from public.device_credentials where device_id = :'d'`, { d: ud.dev }), "t", "D's device token still valid");
});

test("FR-A01: second DELETE /account is idempotent (token still signature-valid -> 204; token no longer resolves -> 401), data stays gone", db, async () => {
  storage.length = 0;
  const again = await del("jwt-c");
  assert.equal(again.status, 204, "same call twice: nothing left to delete, still 204");
  assert.equal(owned(C)["auth.users"], 0);
  const realistic = await handleDeleteAccount(new Request("http://x/account", { method: "DELETE", headers: { authorization: "Bearer jwt-c" }, body: '{"confirm":"DELETE"}' }),
    { ...deps, getUserId: async () => null });   // hosted Supabase: auth.getUser fails for a deleted user
  assert.equal(realistic.status, 401);
  assert.equal(owned(D).plants, 1);
});

test("NFR-06, NFR-07: no cross-user deletion; the SQL step cannot be called by API roles and only touches the id it is given", db, async () => {
  for (const role of ["anon", "authenticated"]) {
    const r = psql(url!, `set role ${role}; select public.release_account_devices('${D}');`);
    assert.ok(!r.ok && /permission denied/.test(r.err), `${role}: ${r.err}`);
    assert.equal(psql(url!, `set role ${role}; delete from auth.users where id = '${D}'`).ok, false, `${role} cannot delete auth users`);
  }
  // RLS: user C-style session cannot delete D's rows directly either (0 rows), service_role path is the edge function only
  assert.ok(psql(url!, `set role authenticated; set request.uid = '${A}'; delete from public.plants where owner_id = '${D}'`).ok);
  assert.equal(owned(D).plants, 1, "D's plant survives a delete issued as user A (RLS hides it)");
  // A deletes own account: B and D stay intact
  const bBefore = owned(B), dBefore = owned(D);
  assert.equal((await del("jwt-a")).status, 204);
  assert.equal(owned(A)["auth.users"], 0); assert.equal(owned(A).plants, 0); assert.equal(owned(A).readings, 0);
  assert.deepEqual(owned(B), bBefore); assert.deepEqual(owned(D), dBefore);
  assert.ok(storage.every((s) => s.userId === A || s.userId === C));
});
