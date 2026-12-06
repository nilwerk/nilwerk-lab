# ADR-019a section 6: decision options for the owner

Date: 2026-12-05 · For: Arsany (owner) · Status: note only, ADR-019a is not edited
Basis: ADR-019a on main and on the branch is identical (Status: Accepted). PRs #301 and #303 are merged.

## The question
Section 6 says the 7.7 PR replaces `validateHubV2` and the V2 text in `openapi.yaml`. Decision 1 says "one body: the existing device report" and "no other body shape is accepted for V2". On main today, the cloud still accepts the V2 body (`schema_version`, `readings`) through `validateHubV2` (`cloud/supabase/functions/_shared/lib.ts`, line 127). The hub already posts the v1 device-report body with `ts` (`v2/hub/include/hub_reading_json.h`). Section 6 also says the schema change (`sensor_id`) comes in 7.7. It is already on main in `docs/interfaces/device-report.schema.json` (line 14), so that sentence is stale.

## Option A: keep validateHubV2 and the V2 body, amend the ADR
- **Code:** nothing removed. `handlers.ts` keeps the `isHubV2` branch (lines 66-72).
- **Docs:** rewrite decision 1 and the Context to allow two bodies. Keep `openapi.yaml` lines 115-116. `hub/README.md` line 34 ("must match this shape") must change. The V2.md wire-format note stays as the record.
- **Tests:** keep all V2 cases in `cloud/test/functions/hub_ingest.test.ts` (lines 15, 22, 37, 93, 106, 113, 175). Add a case that a V2 body and a v1 body both reach `ingest_batch`.
- **Risk:** two validators for one hub's data, each with its own rules (ts, sensor_id, null handling). This is the drift that the ADR's Context describes (#301 and #303 disagreed).
- **Blocks:** reverses the owner-approved decision 1 and the A-193 input. The 7.7 replacement step is cancelled.

## Option B: retire validateHubV2 and the V2 OpenAPI text, the hub sends the v1 body
- **Code:** delete `isHubV2`, `validateHubV2`, `hubV2ToReport` and `HUB_READING_KEYS` from `lib.ts`. In `handlers.ts`, validate every body with `validateReport`. A `schema_version` body then fails the `additionalProperties: false` check with 400. No firmware change: the hub already sends the v1 body.
- **Docs:** replace `openapi.yaml` lines 115-116 with one v1 description. Rewrite `cloud/README.md` line 29. Change the curl example in `cloud/DEPLOY-INGEST.md` line 40 to the v1 body. Fix `qa/v2-demo-test-plan.md` line 78 (field list). Drop the "PR #303 must match" line in `hub/README.md`. The sensor README (lines 16-17) describes the sensor-to-hub line, not the cloud body, so it stays.
- **Tests:** remove the V2 cases listed under Option A. Add a case that a `schema_version` body returns 400 with no database call. Keep the v1 cases (lines 127, 136-173, 200).
- **Risk:** low. `DEPLOY-INGEST.md` says the ingest change is not deployed, and the only V2 client in the repo is the hub, which already sends v1. The only real risk is an unknown client that sends V2; none is in the repo.
- **Blocks:** nothing on the hub, the app or the sensor. A future client that wants the V2 body would need an ADR.

## Recommendation: Option B
- It matches decision 1 and the approved inputs A-193 and A-196 (one body, the existing device report), and the Context names two bodies as the problem.
- The hub already sends the v1 body, so B changes no firmware and removes code that is not deployed. A keeps a second contract to protect an unused client.
