#!/usr/bin/env node
// Ingest smoke test, task 7.7 (runbook: projects/plant-monitor/cloud/DEPLOY-INGEST.md, step 5).
// Three POSTs to the ingest URL, body = device report v1 with top-level sensor_id (ADR-019a):
//   1. no token                      -> 401
//   2. token + the token's sensor_id -> 2xx
//   3. token + another sensor_id     -> 403 device_mismatch
// Config is read from env var NAMES only; values are never printed:
//   NW_INGEST_URL        full ingest URL. https only (http only for localhost, for the offline test).
//   NW_INGEST_TOKEN      per-sensor device token (ADR-004). Sent as a bearer token only.
//   NW_INGEST_SENSOR_ID  the token's device hw_id: nw- plus 12 lower-case hex.
//   NW_INGEST_REPLAY_FILE optional path. The exact request-2 body is saved there, so step 3 of the runbook can resend it.
// Exit: 0 all three match; 1 a status or error code differs, or a request failed; 2 config missing or invalid (nothing sent).
// Request 2 writes one reading (ts = now) on the database behind NW_INGEST_URL. Use a throwaway device only.
import { writeFileSync } from "node:fs";
import { pathToFileURL } from "node:url";

const SENSOR_RE = /^nw-[0-9a-f]{12}$/;
const LOCAL_HOSTS = new Set(["localhost", "127.0.0.1", "[::1]"]);

// A sensor_id that is well-formed but not the token's device: the last hex digit changed.
export function otherSensorId(id) {
  const last = id.slice(-1);
  return id.slice(0, -1) + (last === "0" ? "1" : "0");
}

export function loadConfig(env) {
  const missing = ["NW_INGEST_URL", "NW_INGEST_TOKEN", "NW_INGEST_SENSOR_ID"].filter((n) => !env[n]);
  if (missing.length) return { error: `missing env var(s): ${missing.join(", ")}` };
  let url;
  try {
    url = new URL(env.NW_INGEST_URL);
  } catch {
    return { error: "NW_INGEST_URL is not a URL" };
  }
  if (url.protocol !== "https:" && !(url.protocol === "http:" && LOCAL_HOSTS.has(url.hostname))) {
    return { error: "NW_INGEST_URL must be https (http only for localhost)" };
  }
  if (!SENSOR_RE.test(env.NW_INGEST_SENSOR_ID)) {
    return { error: "NW_INGEST_SENSOR_ID must be nw- plus 12 lower-case hex" };
  }
  return {
    url: url.href,
    token: env.NW_INGEST_TOKEN,
    sensorId: env.NW_INGEST_SENSOR_ID,
    replayFile: env.NW_INGEST_REPLAY_FILE || null,
  };
}

// Device report v1 (device-report.schema.json). ts is offset from now so that each request has its own sample time.
export function reportBody(sensorId, offsetS) {
  const now = Math.floor(Date.now() / 1000);
  return JSON.stringify({
    v: 1,
    sent_at: now,
    trigger: "scheduled",
    fw: "smoke",
    sensor_id: sensorId,
    samples: [{ ts: now + offsetS, moisture_pct: 40, temp_c: 21, rh_pct: 50, lux: 100, vbat_mv: 3800 }],
  });
}

const CHECKS = [
  { name: "no token", auth: false, sensor: "own", offset: 1800, want: "401", pass: (s) => s === 401 },
  { name: "own sensor_id", auth: true, sensor: "own", offset: 0, replay: true, want: "2xx", pass: (s) => s >= 200 && s < 300 },
  {
    name: "other sensor_id",
    auth: true,
    sensor: "other",
    offset: 900,
    want: "403 device_mismatch",
    pass: (s, code) => s === 403 && code === "device_mismatch",
  },
];

export async function run(cfg, { log = console.log, fetchFn = fetch } = {}) {
  let failed = 0;
  for (const [i, c] of CHECKS.entries()) {
    const sensorId = c.sensor === "own" ? cfg.sensorId : otherSensorId(cfg.sensorId);
    const body = reportBody(sensorId, c.offset);
    if (c.replay && cfg.replayFile) writeFileSync(cfg.replayFile, body);   // the resend must be this exact body
    const headers = { "Content-Type": "application/json" };
    if (c.auth) headers.Authorization = `Bearer ${cfg.token}`;
    let status = "none";
    let code = null;
    let ok = false;
    try {
      const res = await fetchFn(cfg.url, {
        method: "POST",
        headers,
        body,
        redirect: "error",
        signal: AbortSignal.timeout(15000),
      });
      const text = await res.text();
      status = res.status;
      try {
        const parsed = JSON.parse(text);
        if (typeof parsed?.error === "string") code = parsed.error;
      } catch {
        // not JSON: no error code
      }
      ok = c.pass(status, code);
    } catch (e) {
      log(`  [${i + 1}] ${c.name}: request failed (${e?.name ?? "error"})`);
    }
    if (!ok) failed += 1;
    const shown = code ? ` error=${code}` : "";
    log(`  [${i + 1}] ${c.name.padEnd(16)} status ${String(status).padEnd(4)} want ${c.want.padEnd(20)} ${ok ? "PASS" : "FAIL"}${shown}`);
  }
  log(failed === 0 ? "result: PASS (3 of 3)" : `result: FAIL (${failed} of 3 differ)`);
  return failed === 0 ? 0 : 1;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const cfg = loadConfig(process.env);
  if (cfg.error) {
    console.error(`config: ${cfg.error}`);
    process.exit(2);
  }
  process.exitCode = await run(cfg);
}
