# ADR-019a: V2 ingest contract (hub posts the device report)

Status: Accepted (owner approval: A-196, A-199) · Date: 2026-12-05 · Deciders: Arsany (owner), Theo
Amends: ADR-019 decision 2 and data-flow step 3. Supersedes the "Wire format" note in `projects/plant-monitor/V2.md` and the V2 body in PRs #301 and #303.
Requirements: FR-D01 (plausibility, null = no data), FR-D04 (one sample = one 15-min reading), NFR-04, NFR-06.
Approved inputs: A-193 (hub posts to the existing ingest), A-196 (per-sensor field), A-199 (one token per sensor; reading names and ts as in PR #303).

## Context
PR #303 accepts a V2 body (`schema_version`, `readings`, top-level `device_id`). `device-report.schema.json` allows `v` and `samples` only (`additionalProperties: false`). PR #301 posts a third shape with no `ts`, which #303 refuses with 400. Two body shapes mean two contracts.

## Decision
1. **One body: the existing device report.** The hub posts `POST /ingest` with the body in `projects/plant-monitor/docs/interfaces/device-report.schema.json`. No other body shape is accepted for V2.
2. **Top-level fields the hub sends.**
   - `v`: `1`. `sent_at`: unix s from the hub's SNTP clock; the hub sends only after a successful SNTP sync.
   - `trigger`: `scheduled` for a regular upload; `reconnect` for the first upload after an offline period (FR-D04).
   - `fw`: hub firmware version, string, max 32 chars (required by the schema).
   - `sensor_id` (new, A-196): the sensor the batch comes from, `nw-` plus 12 lower-case hex. Required on hub posts. It must equal the device `hw_id` of the token; otherwise `403 device_mismatch` and nothing is written. The field is optional in the schema, so v1 device posts are unchanged.
   - `forecast_h`: the hub's rule-based forecast, number 0 to 72, or `null` (ADR-019 decision 3). The app's forecast badge (PR #302) reads only this.
   - `model`, `cal`, `ota`, `events`: not sent by the hub in V2.
3. **Samples.** `samples` holds 1 to 96 items per hub request (the server accepts the schema maximum of 192). Each item has:
   - `ts` (required): the reading's time, unix s, from the hub's clock.
   - `moisture_pct`, `moisture_raw`, `temp_c`, `rh_pct`, `lux`, `vbat_mv`: the names in the schema. A reading the sensor did not send is `null`, never 0; an omitted key is stored as null.
   - The sensor-to-hub NUS line (A-199) uses the same six names. The hub passes them through without renaming.
4. **Identity and tokens (A-199).** One device token per sensor (ADR-004). The hub stores the sensor tokens in its NVS; the sensor never holds a cloud token. Each sensor is one `devices` row, and a token writes only its own device (existing rule).
   - **Open (O-1, needs Arsany):** how a sensor gets its token. ADR-002 covers one claim per hub only. Hub posts (7.7 and 7.4) cannot run end to end until this is decided.
5. **Transport and errors.** HTTPS only, TLS 1.2+, pinned CA (ADR-004 addendum). Plain HTTP gets `426`. Errors: `401` token_invalid or token_revoked; `403` device_mismatch; `400` bad_request; `413` payload_too_large. A retry is safe: the idempotency key is (device, ts).
6. **Not in this ADR.** The schema change (`sensor_id` as one optional property) and the `ingest_batch` change come in the 7.7 PR, after this ADR is accepted. They replace `validateHubV2` and the V2 text in `openapi.yaml` from PR #303.

## Consequences
- PR #301 (hub) and PR #303 (ingest) change their body to decision 2 and 3. PR #300 uses the names in decision 3.
- PR #302 keeps its forecast badge only if the hub sends `forecast_h`.
- The traceability rows for FR-D01, FR-D04 and NFR-06 point to this ADR for the V2 body.
- ADR-019 scope text (custom sensor PCB as V2.1; dev boards and perfboard) is stale after A-197 (PCBA direct). Not changed here; Arsany decides whether ADR-019 is edited.

## Addendum (A-214, 10 Dec 2026): store sensor_id per sensor
Arsany's answer to A-214: option (a), store the per-sensor id. Decision 6 left the schema and `ingest_batch` change to the 7.7 PR; this addendum records the store step.
- `readings.sensor_id text` (nullable, CHECK `nw-` plus 12 lower-case hex), written by `ingest_batch` from the value it already checks against the token's `hw_id` (decision 1). A v1 report without `sensor_id` stores null.
- `plant_status` shows `sensor_id` of the latest plausible reading, so the app can label a sensor (it does not yet group one row per sensor; `devices.plant_id` is unique).
- Migration: `projects/plant-monitor/cloud/supabase/migrations/20261210000014_sensor_id_store.sql` (not applied; owner applies after review). Rollback is one-way for the column (see the migration header and `projects/plant-monitor/cloud/DEPLOY-INGEST.md`).
- Decision 1 and the check in `ingest_batch` are unchanged. The check still runs before any insert.
