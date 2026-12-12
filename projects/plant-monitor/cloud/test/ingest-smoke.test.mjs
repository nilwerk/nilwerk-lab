// Offline test of cloud/ingest-smoke.mjs (task 7.7). A local stub server on 127.0.0.1 stands in for the ingest URL.
// No network beyond loopback, no live project, no real token. Run: node --test test/ingest-smoke.test.mjs (from cloud/).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createServer } from "node:http";
import { execFile } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { loadConfig, otherSensorId } from "../ingest-smoke.mjs";

const SCRIPT = fileURLToPath(new URL("../ingest-smoke.mjs", import.meta.url));
const SCHEMA = JSON.parse(readFileSync(fileURLToPath(new URL("../../docs/interfaces/device-report.schema.json", import.meta.url)), "utf8"));
const TOKEN = "stub-token-for-offline-test";   // fake, only ever sent to 127.0.0.1
const OWN = "nw-0123456789ab";

// Stub ingest. mode "good" behaves like the accepted contract; each other mode breaks one rule (negative control).
// mode "drop" closes the socket before any reply, so the script's request fails (refused/reset connection).
function stub(mode) {
  const seen = [];
  const server = createServer((req, res) => {
    if (mode === "drop") return req.socket.destroy();
    let raw = "";
    req.on("data", (c) => (raw += c));
    req.on("end", () => {
      const body = JSON.parse(raw || "{}");
      seen.push({ auth: req.headers.authorization ?? null, body, raw });
      const reply = (status, obj) => {
        res.writeHead(status, { "content-type": "application/json" });
        res.end(JSON.stringify(obj));
      };
      if (mode === "no-auth-check") return reply(200, { accepted: 1 });   // mutant: 401 rule removed
      if (req.headers.authorization !== `Bearer ${TOKEN}`) return reply(401, { error: "token_invalid" });
      if (mode === "server-error" && body.sensor_id === OWN) return reply(500, { error: "server_error" }); // mutant
      if (body.sensor_id === OWN) return reply(200, { accepted: 1 });
      if (mode === "accept-mismatch") return reply(200, { accepted: 1 });  // mutant: 403 rule removed
      if (mode === "wrong-code") return reply(403, { error: "token_invalid" }); // mutant: wrong error code
      return reply(403, { error: "device_mismatch" });
    });
  });
  return { server, seen };
}

async function withStub(mode, fn) {
  const { server, seen } = stub(mode);
  await new Promise((r) => server.listen(0, "127.0.0.1", r));
  try {
    return await fn(`http://127.0.0.1:${server.address().port}/functions/v1/ingest`, seen);
  } finally {
    server.closeAllConnections();
    server.close();
  }
}

function runScript(env) {
  return new Promise((resolve) => {
    execFile(process.execPath, [SCRIPT], { env: { PATH: process.env.PATH, ...env }, timeout: 30000 }, (err, stdout, stderr) =>
      resolve({ code: err ? err.code : 0, stdout, stderr }),
    );
  });
}

test("config: names are read from env, https or localhost only, sensor_id shape enforced", () => {
  const ok = { NW_INGEST_URL: "https://example.invalid/functions/v1/ingest", NW_INGEST_TOKEN: "t", NW_INGEST_SENSOR_ID: OWN };
  assert.equal(loadConfig(ok).error, undefined);
  assert.ok(loadConfig({ ...ok, NW_INGEST_URL: "http://example.invalid/x" }).error, "plain http to a remote host is refused");
  assert.equal(loadConfig({ ...ok, NW_INGEST_URL: "http://127.0.0.1:9/x" }).error, undefined, "http to loopback is allowed (offline test)");
  assert.ok(loadConfig({ ...ok, NW_INGEST_SENSOR_ID: "nw-0123456789AB" }).error, "upper-case hex is refused");
  assert.ok(loadConfig({ ...ok, NW_INGEST_SENSOR_ID: "nw-0123" }).error, "short hw_id is refused");
  assert.ok(loadConfig({ NW_INGEST_URL: ok.NW_INGEST_URL }).error, "missing token and sensor_id are refused");
});

test("otherSensorId: well-formed, always different from the token's device", () => {
  for (const id of [OWN, "nw-000000000000", "nw-ffffffffffff"]) {
    const other = otherSensorId(id);
    assert.notEqual(other, id);
    assert.match(other, /^nw-[0-9a-f]{12}$/);
  }
});

test("good stub: exit 0, three status codes printed, token only as a bearer header and never printed", async () => {
  await withStub("good", async (url, seen) => {
    const r = await runScript({ NW_INGEST_URL: url, NW_INGEST_TOKEN: TOKEN, NW_INGEST_SENSOR_ID: OWN });
    assert.equal(r.code, 0, r.stdout + r.stderr);
    assert.match(r.stdout, /\[1\] no token\s+status 401 .* PASS/);
    assert.match(r.stdout, /\[2\] own sensor_id\s+status 200 .* PASS/);
    assert.match(r.stdout, /\[3\] other sensor_id\s+status 403 .* PASS error=device_mismatch/);
    assert.match(r.stdout, /result: PASS \(3 of 3\)/);
    assert.ok(!r.stdout.includes(TOKEN) && !r.stderr.includes(TOKEN), "token value is never printed");
    assert.equal(seen.length, 3);
    assert.equal(seen[0].auth, null, "request 1 sends no Authorization header");
    assert.equal(seen[1].auth, `Bearer ${TOKEN}`);
    assert.equal(seen[1].body.sensor_id, OWN);
    assert.notEqual(seen[2].body.sensor_id, OWN, "request 3 carries another sensor_id");
  });
});

test("request body keys are all in the device report v1 schema and the required ones are present", async () => {
  await withStub("good", async (url, seen) => {
    await runScript({ NW_INGEST_URL: url, NW_INGEST_TOKEN: TOKEN, NW_INGEST_SENSOR_ID: OWN });
    const props = SCHEMA.properties;
    for (const req of seen) {
      for (const k of Object.keys(req.body)) assert.ok(k in props, `unknown top-level key ${k}`);
      for (const k of SCHEMA.required) assert.ok(k in req.body, `missing required ${k}`);
      for (const s of req.body.samples) {
        assert.equal(typeof s.ts, "number");
        for (const k of Object.keys(s)) assert.ok(k in props.samples.items.properties, `unknown sample key ${k}`);
      }
    }
  });
});

// Negative controls: one broken stub per asserted rule. Each must make the script exit 1 on the named line.
const MUTANTS = [
  ["no-auth-check", "[1] no token", "401 expected, no auth rule"],
  ["server-error", "[2] own sensor_id", "2xx expected, got 500"],
  ["accept-mismatch", "[3] other sensor_id", "403 expected, got 200"],
  ["wrong-code", "[3] other sensor_id", "403 with the wrong error code"],
];
for (const [mode, line, why] of MUTANTS) {
  test(`negative control ${mode}: script exits 1 (${why})`, async () => {
    await withStub(mode, async (url) => {
      const r = await runScript({ NW_INGEST_URL: url, NW_INGEST_TOKEN: TOKEN, NW_INGEST_SENSOR_ID: OWN });
      assert.equal(r.code, 1, r.stdout);
      const failLine = r.stdout.split("\n").find((l) => l.includes(line));
      assert.ok(failLine && failLine.includes("FAIL"), `expected FAIL on ${line}:\n${r.stdout}`);
      assert.match(r.stdout, /result: FAIL/);
    });
  });
}

test("negative control drop: a failed request is named, exit 1, token not printed", async () => {
  await withStub("drop", async (url) => {
    const r = await runScript({ NW_INGEST_URL: url, NW_INGEST_TOKEN: TOKEN, NW_INGEST_SENSOR_ID: OWN });
    assert.equal(r.code, 1, r.stdout + r.stderr);
    assert.match(r.stdout, /\[2\] own sensor_id: request failed \(\w+\)/);
    assert.match(r.stdout, /\[2\] own sensor_id\s+status none .* FAIL/);
    assert.match(r.stdout, /result: FAIL \(3 of 3 differ\)/);
    assert.ok(!r.stdout.includes(TOKEN) && !r.stderr.includes(TOKEN), "token value is never printed");
  });
});

test("replay file: request 2 body is saved byte-for-byte, so resending it is a true duplicate", async () => {
  const dir = mkdtempSync(join(tmpdir(), "ingest-smoke-test-"));
  const file = join(dir, "step2.json");
  try {
    await withStub("good", async (url, seen) => {
      const r = await runScript({ NW_INGEST_URL: url, NW_INGEST_TOKEN: TOKEN, NW_INGEST_SENSOR_ID: OWN, NW_INGEST_REPLAY_FILE: file });
      assert.equal(r.code, 0, r.stdout + r.stderr);
      assert.equal(readFileSync(file, "utf8"), seen[1].raw, "saved body is the exact request-2 body");
      assert.equal(seen[1].body.sensor_id, OWN);
    });
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test("config error: exit 2 and no request is sent", async () => {
  await withStub("good", async (url, seen) => {
    const r = await runScript({ NW_INGEST_URL: url, NW_INGEST_SENSOR_ID: OWN });   // token var missing
    assert.equal(r.code, 2);
    assert.match(r.stderr, /NW_INGEST_TOKEN/);
    assert.equal(seen.length, 0);
  });
});
