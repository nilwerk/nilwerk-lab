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
   - `ts` (required): the reading's time, unix s. The sensor sets it at read time from the base the hub writes at first connection (`ts = base + seq × 900`, ADR-019 data flow step 1).
   - `moisture_pct`, `moisture_raw`, `temp_c`, `rh_pct`, `lux`, `vbat_mv`: the names in the schema. A reading the sensor did not send is `null`, never 0; an omitted key is stored as null.
   - The sensor-to-hub BLE reading JSON (A-199; no NUS, A-233 Done, decided by the Lead on Arsany's instruction, 14 Dec) uses the same six names as `hub-mqtt.md` section 3. The hub passes them through without renaming.
4. **Identity and tokens (A-199).** One device token per sensor (ADR-004). The hub stores the sensor tokens in its NVS; the sensor never holds a cloud token. Each sensor is one `devices` row, and a token writes only its own device (existing rule).
   - **O-1 (principle decided, mechanism decided by A-232):** Sheet row A-202 (5 Dec, Arsany accepted all recommended): "O-1: each sensor gets its own token, issued at pairing through the existing claim flow (ADR-002)." A-232 (Done, Arsany 14 Dec, option a): the hub's `POST /device-claim` returns one token per sensor, as ADR-019 step 5 describes. The `/device-claim` schema change and the late-pairing case are open for the 7.7 PR.
5. **Transport and errors.** HTTPS only, TLS 1.2+, pinned CA (ADR-004 addendum). Plain HTTP gets `426`. Errors: `401` token_invalid or token_revoked; `403` device_mismatch; `400` bad_request; `413` payload_too_large. A retry is safe: the idempotency key is (device, ts).
6. **Status of the change.** The schema change is done on main: `sensor_id` is one optional property in `device-report.schema.json` (line 14, pattern `^nw-[0-9a-f]{12}$`). The `ingest_batch` `device_mismatch` check is done in migration `20261205000013_ingest_sensor_id.sql`. Still in the 7.7 PR: replacing `validateHubV2` and the V2 text in `openapi.yaml` from PR #303, and the mechanism for the sensor token (O-1 in decision 4).

## Consequences
- PR #301 (hub) and PR #303 (ingest) change their body to decision 2 and 3. PR #300 uses the names in decision 3.
- PR #302 keeps its forecast badge only if the hub sends `forecast_h`.
- The traceability rows for FR-D01, FR-D04 and NFR-06 point to this ADR for the V2 body.
- ADR-019 scope text (custom sensor PCB as V2.1; dev boards and perfboard) is stale after A-197 (PCBA direct). Not changed here; Arsany decides whether ADR-019 is edited.

## Addendum (A-223, 12 Dec 2026): sensor_id is read by join, not stored per row
Arsany's answer to A-223: option (b). This supersedes the A-214 addendum (10 Dec 2026, option (a): a nullable `readings.sensor_id` column written by `ingest_batch`). That column is not in this branch and must not be applied.
- `sensor_id` is NOT stored per row. It is read by join to `devices.hw_id`: `plant_status.sensor_id` (migration `20261212000014_plant_status_sensor_id.sql`) and the export's `readings.sensor_id` (migration `20261212000015_export_sensor_id.sql`).
- Decision 2 (the field is sent and must equal the token's `hw_id`) and decision 4 (one token and one `devices` row per sensor) are unchanged, so the join gives the same value the report carried.
- v1 rows (no `sensor_id` in the report) also show `hw_id` through the join. This is the accepted trade-off of A-223.
- `ingest_batch` is not changed by this addendum; its `device_mismatch` check is unchanged.
