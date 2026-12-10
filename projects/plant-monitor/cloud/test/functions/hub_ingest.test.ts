// 7.7 hub-to-cloud ingest (V2 hub body on the existing /ingest). Requirements: FR-D01, FR-D04, NFR-06, A-192 (TLS, per-device token), A-193 (hub posts to /ingest).
// Offline block: no database, RPC mocked. DB block: runs only when NW_TEST_DB_URL is set (cloud/test.sh), against the migrated database.
import { test } from "node:test";
import assert from "node:assert/strict";
import { handleClaimToken, handleDeviceClaim, handleIngest } from "../../supabase/functions/_shared/handlers.ts";
import { hubV2ToReport, validateHubV2, type Deps } from "../../supabase/functions/_shared/lib.ts";
import { psql, psqlDeps } from "./psql_deps.ts";

const T0 = 1798999000;                       // reading time, unix s (after MIN_TS)
const DEV = "nw-aaaaaaaaaaaa";
const readings = { moisture_pct: 41.2, moisture_raw: 1900, temp_c: 21.4, rh_pct: 48.0, lux: 320, vbat_mv: 3920 };
const v2 = (extra: Record<string, unknown> = {}) => ({ schema_version: 1, device_id: DEV, seq: 7, uptime_s: 3600, ts: T0, fw: "2.0.0", readings, ...extra });

// ---------------------------------------------------------------- offline: validation and reshaping
test("7.7 accept: a V2 body with every reading present, and one with nulls, is valid", () => {
  assert.equal(validateHubV2(v2()), null);
  assert.equal(validateHubV2(v2({ readings: { moisture_pct: null, moisture_raw: null, temp_c: null, rh_pct: null, lux: null, vbat_mv: null } })), null);
  const { fw: _fw, ...noFw } = v2();
  assert.equal(validateHubV2({ ...noFw, readings: { temp_c: 20 } }), null, "fw and the other readings are optional");
});

test("7.7 reject: null readings (the whole object), missing token is tested in the handler, bad device_id, missing ts, unknown keys", () => {
  assert.ok(validateHubV2(v2({ readings: null })), "readings: null is refused");
  assert.ok(validateHubV2(v2({ readings: [] })), "readings as an array is refused");
  assert.ok(validateHubV2(v2({ device_id: "plant-7" })), "device_id must be nw-<12 hex>");
  assert.ok(validateHubV2(v2({ device_id: "nw-AAAAAAAAAAAA" })), "device_id is lower-case hex");
  const { ts: _ts, ...noTs } = v2();
  assert.ok(validateHubV2(noTs), "a reading without its time is refused (no clock, no idempotency key)");
  assert.ok(validateHubV2(v2({ ts: 12345 })), "ts before 2023 is refused");
  assert.ok(validateHubV2(v2({ readings: { temp_c: "21" } })), "a string reading is refused");
  assert.ok(validateHubV2(v2({ readings: { ph: 6.5 } })), "an unknown reading is refused");
  assert.ok(validateHubV2(v2({ schema_version: 2 })), "schema_version must be 1");
  assert.ok(validateHubV2(v2({ seq: -1 })), "seq must be >= 0");
  assert.ok(validateHubV2(v2({ sent_at: T0 })), "unknown top-level key refused");
});

test("7.7 null stays null: the reshaped sample holds null, never 0", () => {
  const { fw: _f, ...noFw } = v2();
  const body = { ...noFw, readings: { moisture_pct: null, temp_c: 21.4 } } as Record<string, unknown>;
  const r = hubV2ToReport(body, 1798999100) as { samples: Record<string, unknown>[]; sent_at: number; device_id: string; fw?: string };
  const s = r.samples[0];
  assert.equal(s.moisture_pct, null);
  assert.equal(s.moisture_raw, null, "a reading the hub did not send is null");
  assert.equal(s.vbat_mv, null);
  assert.equal(s.temp_c, 21.4);
  assert.equal(s.ts, T0);
  assert.equal(r.device_id, DEV);
  assert.equal(r.sent_at, 1798999100, "sent_at is the server receive time: no clock correction for the hub");
  assert.equal(r.fw, undefined, "no fw in the body: none in the report either");
});

// ---------------------------------------------------------------- offline: handler with a mocked RPC
type Call = { name: string; args: Record<string, unknown> };
function mockDeps(result: Record<string, unknown> = { server_time: 1, accepted: 1, duplicates: 0, implausible: 0, config: {} }) {
  const calls: Call[] = [];
  const deps: Deps = {
    rpc: async (name, args) => { calls.push({ name, args }); return { data: result, error: null }; },
    getUserId: async () => null, randomBytes: (n) => new Uint8Array(n).fill(1),
    deleteUserPhotos: async () => null, deleteAuthUser: async () => null, signPhotoUrls: async () => ({ urls: {} }),
  };
  return { deps, calls };
}
const post = (body: unknown, headers: Record<string, string> = { authorization: "Bearer tok-hub", "x-forwarded-proto": "https" }) =>
  new Request("https://x/ingest", { method: "POST", headers: { "content-type": "application/json", ...headers }, body: JSON.stringify(body) });

test("7.7 reject: missing token -> 401 before any database call", async () => {
  const { deps, calls } = mockDeps();
  const r = await handleIngest(post(v2(), { "x-forwarded-proto": "https" }), deps);
  assert.equal(r.status, 401);
  assert.equal(calls.length, 0);
});

test("7.7 reject: plain HTTP (x-forwarded-proto http) -> 426 before any database call; https passes", async () => {
  const { deps, calls } = mockDeps();
  const plain = await handleIngest(post(v2(), { authorization: "Bearer tok-hub", "x-forwarded-proto": "http" }), deps);
  assert.equal(plain.status, 426);
  assert.equal((await plain.json() as any).error, "tls_required");
  assert.equal(calls.length, 0, "nothing written over plain HTTP");
  const tls = await handleIngest(post(v2(), { authorization: "Bearer tok-hub", "x-forwarded-proto": "https" }), deps);
  assert.equal(tls.status, 200);
});

test("7.7 reject: plain HTTP is refused when x-forwarded-proto is ABSENT (fail closed) -> 426, no database call", async () => {
  const { deps, calls } = mockDeps();
  const none = await handleIngest(post(v2(), { authorization: "Bearer tok-hub" }), deps);
  assert.equal(none.status, 426, "no x-forwarded-proto header must not pass");
  assert.equal((await none.json() as any).error, "tls_required");
  const junk = await handleIngest(post(v2(), { authorization: "Bearer tok-hub", "x-forwarded-proto": "http, https" }), deps);
  assert.equal(junk.status, 426, "a value that is not exactly https is refused");
  assert.equal(calls.length, 0, "nothing reached the database");
});

test("7.7 accept: V2 body reaches ingest_batch as one sample with the token hash, device_id and nulls kept", async () => {
  const { deps, calls } = mockDeps();
  const r = await handleIngest(post(v2({ readings: { ...readings, moisture_pct: null } })), deps);
  assert.equal(r.status, 200);
  assert.equal(calls.length, 1);
  assert.equal(calls[0].name, "ingest_batch");
  const rep = calls[0].args.p_report as any;
  assert.equal(rep.device_id, DEV);
  assert.equal(rep.samples[0].moisture_pct, null);
  assert.equal(rep.fw, "2.0.0");
  assert.ok(!JSON.stringify(calls[0].args).includes("tok-hub"), "plaintext token never reaches the database call");
});

test("7.7 reject: readings null -> 400 and no database call", async () => {
  const { deps, calls } = mockDeps();
  const r = await handleIngest(post(v2({ readings: null })), deps);
  assert.equal(r.status, 400);
  assert.equal(calls.length, 0);
});

test("7.7 reject: unknown or foreign device_id -> 403 device_mismatch (the database decides, the handler passes it on)", async () => {
  const { deps } = mockDeps({ error: "device_mismatch" });
  const r = await handleIngest(post(v2({ device_id: "nw-000000000000" })), deps);
  assert.equal(r.status, 403);
  assert.equal((await r.json() as any).error, "device_mismatch");
});

test("NFR-06 kept: a v1 body that names a device is still refused (400), and v1 bodies skip the V2 path", async () => {
  const { deps, calls } = mockDeps();
  const v1 = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.1.0", samples: [{ ts: T0, moisture_pct: 40 }], device_id: DEV };
  assert.equal((await handleIngest(post(v1), deps)).status, 400);
  assert.equal(calls.length, 0);
});

test("7.7 body = device-report.schema.json v1: the hub's v1 body (v, sent_at, trigger, fw, samples with ts) is accepted and forwarded unchanged", async () => {
  const { deps, calls } = mockDeps();
  const v1 = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.3.1", forecast_h: null, samples: [{ ts: T0, moisture_pct: 40, temp_c: 21, vbat_mv: 3900 }, { ts: T0 - 900, moisture_pct: null }] };
  const r = await handleIngest(post(v1, { authorization: "Bearer tok-hub", "x-forwarded-proto": "https" }), deps);
  assert.equal(r.status, 200);
  assert.equal(calls.length, 1);
  assert.deepEqual(calls[0].args.p_report, v1, "the v1 report reaches ingest_batch as sent");
});

test("ADR-019a (A-196): a top-level sensor_id in the v1 report is accepted and forwarded unchanged", async () => {
  const { deps, calls } = mockDeps();
  const withSensor = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.3.1", sensor_id: DEV, samples: [{ ts: T0, moisture_pct: 40 }] };
  const r = await handleIngest(post(withSensor), deps);
  assert.equal(r.status, 200);
  assert.deepEqual(calls[0].args.p_report, withSensor);
});

test("ADR-019a: a sensor_id in a sample (not top-level) is an unknown field -> 400, no database call", async () => {
  const { deps, calls } = mockDeps();
  const inSample = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.3.1", samples: [{ ts: T0, sensor_id: DEV, moisture_pct: 40 }] };
  assert.equal((await handleIngest(post(inSample), deps)).status, 400);
  assert.equal(calls.length, 0);
});

test("ADR-019a: a malformed sensor_id (not nw- plus 12 lower-case hex, or longer than 64) -> 400, no database call", async () => {
  for (const sensor_id of ["sensor-1", "nw-AAAAAAAAAAAA", "nw-aaaaaaaaaaa", 12, "nw-aaaaaaaaaaaa-" + "x".repeat(60)]) {
    const { deps, calls } = mockDeps();
    const body = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.3.1", sensor_id, samples: [{ ts: T0, moisture_pct: 40 }] };
    assert.equal((await handleIngest(post(body), deps)).status, 400, JSON.stringify(sensor_id));
    assert.equal(calls.length, 0);
  }
});

test("ADR-019a: a sensor_id that is not the token's device -> 403 device_mismatch (the database decides)", async () => {
  const { deps } = mockDeps({ error: "device_mismatch" });
  const body = { v: 1, sent_at: T0, trigger: "scheduled", fw: "0.3.1", sensor_id: "nw-000000000000", samples: [{ ts: T0, moisture_pct: 40 }] };
  const r = await handleIngest(post(body), deps);
  assert.equal(r.status, 403);
  assert.equal((await r.json() as any).error, "device_mismatch");
});

// ---------------------------------------------------------------- database: the real ingest_batch (needs cloud/test.sh)
const url = process.env.NW_TEST_DB_URL;
const db = url ? { skip: false } : { skip: "NW_TEST_DB_URL not set (run via cloud/test.sh)" };
const A = "00000000-0000-0000-0000-00000000000a";
const dbDeps = url ? psqlDeps(url, { "jwt-a": A }) : (undefined as unknown as Deps);
const q = (sql: string, vars?: Record<string, string>) => { const r = psql(url!, sql, vars); assert.ok(r.ok, r.err); return r.out; };

test("7.7 DB: claim a device, then a V2 reading with null moisture is stored as NULL; a foreign or unknown device_id writes nothing", db, async () => {
  const ct = await handleClaimToken(new Request("https://x/claim-token", { method: "POST", headers: { authorization: "Bearer jwt-a" } }), dbDeps);
  const claimTok = (await ct.json() as any).claim_token;
  const hw = "nw-7777777777aa";
  const cl = await handleDeviceClaim(new Request("https://x/device-claim", { method: "POST", body: JSON.stringify({ hw_id: hw, claim_token: claimTok, fw: "1.0.0" }) }), dbDeps);
  assert.equal(cl.status, 200);
  const { device_token: tok, device_id: devId } = await cl.json() as any;
  const send = (body: unknown) => handleIngest(new Request("https://x/ingest", { method: "POST", headers: { authorization: `Bearer ${tok}`, "x-forwarded-proto": "https" }, body: JSON.stringify(body) }), dbDeps);

  const ok = await send({ schema_version: 1, device_id: hw, seq: 1, uptime_s: 60, ts: T0, fw: "2.0.0", readings: { moisture_pct: null, moisture_raw: null, temp_c: 21.5, rh_pct: null, lux: null, vbat_mv: null } });
  assert.equal(ok.status, 200);
  assert.equal(q(`select (moisture_pct is null)::text || '/' || (moisture_raw is null)::text || '/' || (temp_c = 21.5)::text from public.readings where device_id = :'d'`, { d: devId }), "true/true/true", "null stored as NULL, not 0");
  assert.equal(q(`select fw_version from public.devices where id = :'d'`, { d: devId }), "2.0.0");

  const again = await send({ schema_version: 1, device_id: hw, seq: 2, uptime_s: 120, ts: T0 + 900, readings: { temp_c: 20 } });
  assert.equal(again.status, 200);
  assert.equal(q(`select fw_version from public.devices where id = :'d'`, { d: devId }), "2.0.0", "a report without fw keeps the stored fw");

  const foreign = await send({ schema_version: 1, device_id: "nw-bbbbbbbbbbbb", seq: 3, uptime_s: 180, ts: T0 + 1800, readings: { temp_c: 19 } });
  assert.equal(foreign.status, 403);
  const unknown = await send({ schema_version: 1, device_id: "nw-000000000000", seq: 4, uptime_s: 240, ts: T0 + 2700, readings: { temp_c: 19 } });
  assert.equal(unknown.status, 403);
  assert.equal(q(`select count(*) from public.readings where device_id = :'d' and ts >= to_timestamp(:'t')`, { d: devId, t: String(T0 + 1800) }), "0", "nothing written for a refused device_id");
});

test("ADR-019a DB: a v1 report with the token's sensor_id is stored; a foreign sensor_id is 403 device_mismatch and writes nothing", db, async () => {
  const ct = await handleClaimToken(new Request("https://x/claim-token", { method: "POST", headers: { authorization: "Bearer jwt-a" } }), dbDeps);
  const claimTok = (await ct.json() as any).claim_token;
  const hw = "nw-8888888888aa";
  const cl = await handleDeviceClaim(new Request("https://x/device-claim", { method: "POST", body: JSON.stringify({ hw_id: hw, claim_token: claimTok, fw: "1.0.0" }) }), dbDeps);
  assert.equal(cl.status, 200);
  const { device_token: tok, device_id: devId } = await cl.json() as any;
  const send = (body: unknown) => handleIngest(new Request("https://x/ingest", { method: "POST", headers: { authorization: `Bearer ${tok}`, "x-forwarded-proto": "https" }, body: JSON.stringify(body) }), dbDeps);
  // A-214: plant_status shows the sensor of the latest reading, so the device needs a plant (owned by the same user; set up as superuser, RLS not involved).
  const plantId = q(`insert into public.plants(owner_id,name,location_type,soil_type) values (:'u','P','house','potting') returning id`, { u: A }).split("\n")[0];
  q(`update public.devices set plant_id = :'p' where id = :'d'`, { p: plantId, d: devId });

  // sent_at = server clock, so no skew shift is applied to the sample time (ingest_batch shifts ts by the skew when |skew| > 120 s).
  const now = Math.floor(Date.now() / 1000);
  const ok = await send({ v: 1, sent_at: now, trigger: "scheduled", fw: "2.0.0", sensor_id: hw, samples: [{ ts: now, moisture_pct: 40.5, temp_c: 21 }] });
  assert.equal(ok.status, 200);
  assert.equal(q(`select count(*) from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: devId, t: String(now) }), "1", "the sample is stored for the token's device");
  assert.equal(q(`select sensor_id from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: devId, t: String(now) }), hw, "A-214: the checked sensor_id is stored on the reading");
  assert.equal(q(`select sensor_id from public.plant_status where plant_id = :'p'`, { p: plantId }), hw, "A-214: plant_status.sensor_id is the sensor of the latest reading");
  const noSensor = await send({ v: 1, sent_at: now, trigger: "scheduled", fw: "2.0.0", samples: [{ ts: now + 300, moisture_pct: 40 }] });
  assert.equal(noSensor.status, 200);
  assert.equal(q(`select sensor_id is null from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: devId, t: String(now + 300) }), "t", "A-214: a v1 report without sensor_id stores null");
  assert.equal(q(`select sensor_id is null from public.plant_status where plant_id = :'p'`, { p: plantId }), "t", "A-214: plant_status follows the latest reading (null when that reading has no sensor_id)");

  const foreign = await send({ v: 1, sent_at: now, trigger: "scheduled", fw: "2.0.0", sensor_id: "nw-bbbbbbbbbbbb", samples: [{ ts: now + 900, moisture_pct: 39 }] });
  assert.equal(foreign.status, 403);
  assert.equal((await foreign.json() as any).error, "device_mismatch");
  assert.equal(q(`select count(*) from public.readings where device_id = :'d' and ts = to_timestamp(:'t')`, { d: devId, t: String(now + 900) }), "0", "nothing written for a foreign sensor_id");
});
