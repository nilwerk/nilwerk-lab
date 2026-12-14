# QA evidence for 7.7 (hub ingest) without the live smoke test

Owner: Ines (QA & Test). Written 14 Dec 2026 against `origin/main` 74172e3.
Basis: Arsany, A-219 (14 Dec): "skip the throwaway device." The live smoke test (DEPLOY-INGEST.md section 5) is therefore **NOT RUN** and is not replaced by a live run. The evidence below is what stands in for it.
Plan row 7.7 details: "Reuse the existing ingest API. Device token from pairing. Hub posts readings over TLS." Status stays Blocked/In progress until A-228 (live migrations) and the owner steps are done (TEAM.md section 4).

Status key: **RUN** = executed by me here, result quoted. **NOT RUN** = not executed, reason given.

## 1. Acceptance items and their evidence

| # | 7.7 item | Replacing evidence | Command or file | Status |
|---|---|---|---|---|
| a | Reuse the existing ingest API (body and status codes) | OpenAPI == code for `/ingest` (statuses, FR/NFR citations) | `cd projects/plant-monitor/cloud && ./test.sh` (stage 5a, `test/openapi_check.py`) | RUN: all checks ok |
| b | Reuse the ingest API: V2 body accepted, nulls stay null, body forwarded to `ingest_batch` | Offline handler tests, 7.7 cases | `test/functions/hub_ingest.test.ts` (stage 5d) | RUN: 17/17 pass |
| c | Device token from pairing | Claim token -> device token, hash-only storage, token isolation between devices | `test/functions/api.test.ts` (stage 5), `test/rls_isolation.sql` | RUN: api.test.ts 23/23 pass |
| d | Hub posts over TLS | Plain HTTP refused with 426 before any DB call (proto present, absent, or `http`) | `hub_ingest.test.ts:73` and `:83` | RUN: pass |
| d' | Live gateway check (`x-forwarded-proto` is a single `https`) | DEPLOY-INGEST.md section 1 curl, expect 401 | owner-only, live | NOT RUN (live; Kai recorded 401 on 10 Dec, A-205, not re-checked on the current deploy) |
| e | sensor_id (ADR-019a): own sensor accepted, foreign sensor 403 `device_mismatch`, nothing written | Mocked cases, then the DB block against the migrated DB | `hub_ingest.test.ts:160` (mocked), `:200` ("ADR-019a DB") | RUN: both pass |
| f | sensor_id is not stored per row, read by join (A-223) | `plant_status.sensor_id` = `devices.hw_id`, RLS, export join | `test/sensor_id_join.sql` (stage 3a) | RUN: `SENSOR_ID_JOIN OK` |
| g | Migrations 20261205000012/13 (device_mismatch) | Contract and migration check; grep of the function body in the DB | `test.sh` section 0b (db-schema.sql == migrations) and DB block above | RUN on a local DB only. Live `pg_proc` check (DEPLOY-INGEST step 2.3): NOT RUN |
| h | Migrations 20261212000014/15 (join) | Applied in the local test DB | `test.sh` 0b, 3a | RUN on a local DB only. Live apply: NOT RUN (A-228) |
| i | Smoke script logic (3 POSTs, exit codes 0/1/2) | Offline stub on 127.0.0.1, no project, no token | `test/ingest-smoke.test.mjs` (stage 8) | RUN: 11/11 pass |
| j | Deployed function bytes == repo `ingest` (v6) | Byte check, selftest only | `cloud/scripts/ingest-bytecheck.sh selftest` (see section 3) | selftest RUN: PASS. Compare against the live bundle: NOT RUN |
| k | Live duplicate replay (`duplicates:1`, no new row) | DEPLOY-INGEST step 5.3 | owner-only, live | NOT RUN (A-219) |
| l | Live row check (`moisture_pct` 40, NULL kept) | DEPLOY-INGEST step 5.4 | owner-only, live | NOT RUN (A-219) |
| m | Hub-to-cloud on real hardware (hub posts the sensor's nw- id) | 7.9 bench step B1 | bench, Arsany | NOT RUN (depends on Mira #344 and A-226) |

## 2. What is NOT RUN and why

- **Live smoke test (DEPLOY-INGEST section 5), live gateway check (section 1), live migration check (section 2.3) and live row check:** need the throwaway device token, which is dropped (A-219). The live gateway check needs the project URL and publishable key from the owner, not run here.
- **Migrations 20261212000014/15 applied to `nilwerk-cloud`:** A-228 (Kai applies after the Supabase connector is back). Only the local CI DB has them.
- **Deployed bundle compare:** needs `SUPABASE_ACCESS_TOKEN` (not in this environment). The script's `fetch` is not run and the ESZIP extraction is not implemented (the script says so), so `compare` cannot run on a real bundle.
- **Bench (7.9 B1, B2):** Arsany runs them; the hub sensor_id post is not defined in firmware until A-226 and #344 land.
- **Deploy version:** the task brief says ingest v6 was deployed on 12 Dec by Kai. I did not verify this; no deploy log in the repo after 10 Dec says so.

## 3. The byte check (`cloud/scripts/ingest-bytecheck.sh`)

- **Not on `main`.** The script exists only in commit `8aaa4f8` on `origin/claude/brave-einstein-j9e195` (merged path is not in 74172e3). Whoever owns it must land it before the compare step can be cited.
- **selftest: RUN, PASS.** Run offline from a scratch copy of the script and `cloud/supabase/functions`: case 1 identical (PASS), case 2 one byte changed detected, exit 1 (PASS), `selftest OK`.
- **fetch (live): NOT RUN.** Needs `SUPABASE_ACCESS_TOKEN`; not set here. Not verified that the live fetch works.
- **compare (live bundle): NOT RUN.** Extraction of the ESZIP is not done (script header), so there is nothing to compare.

## 4. Full offline suite

`cloud/test.sh` on `main` 74172e3, local PostgreSQL 16.15, run from a throwaway cluster. Result: `ALL CLOUD TESTS PASSED`, exit 0. Stages with counts (tests pass / run, 0 fail each): api.test.ts 23/23, export 22/22, mcp 32/32, analytics endpoint 18/18, analytics adapter 7/7, api-keys 21/21, api-keys adapter 6/6, care-tips 69/69, analytics pure 34/34, hub_ingest 17/17, ingest-smoke 11/11. Also SQL checks: RLS, retention, sensor_id join, roll-up cap, 2.4 contract, OpenAPI. Full log is not committed (run ID: none, local only; "local, not CI").

## 5. Verdict on 7.7

QA: **pass for the offline and DB-block evidence; the live part is NOT RUN.** 7.7 is not Done (TEAM.md section 4). Do not cite the offline pass as proof of the deployed function or the live DB.

Also: `origin/agent/qa/7.7-evidence` (commit d881506) already holds `projects/plant-monitor/qa/7.7-ingest-evidence.md`, an earlier note on the same topic. Two notes on one fact breaks "one source per fact" (TEAM.md section 14); the Lead should keep one and drop the other.

Lessons: a replacement for a dropped live test has to name each live step and mark it NOT RUN, or it reads as a pass. Rule: list every owner-only step with its status, never a summary "covered by tests".
