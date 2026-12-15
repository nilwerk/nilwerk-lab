# ADR-019: V2 demo hub (ESP32-S3) and BLE plant sensor (CH571F)

Status: Accepted for the V2 one-week demo (owner decisions A-190 to A-195, 5 Dec 2026) · Date: 2026-12-05 · Deciders: Arsany (owner), Theo
Amended 2026-12-14: A-226 answered by Arsany on 14 Dec, option (a): pairing stores the sensor's `nw-` string, not a local uint32 (Pairing step 4, ADR-019a decision 2). Token per sensor per A-202 (sheet row, 5 Dec); the issuing mechanism is A-232 (Done, option a; step 5).
Amended 2026-12-14: the hub reads each sensor's readings as JSON in the hub-mqtt format over BLE, then writes them to the database through `/ingest`. A-233 Done: decided by the Lead on Arsany's instruction of 14 Dec, option (a); Arsany may overrule. No NUS; the hub reads the sensor id at pairing by an encrypted, bonded read of the readings characteristic; no advertised id. Applies to decision 1, pairing steps 1, 2, 4 and data flow 1.
Scope: V2 demo hardware and firmware only. ADR-001 to ADR-018 keep governing the v1 device. Whether V2 replaces v1 is open (risk R-7).

## Context
V2 moves the heavy work to one home hub. The plant sensor becomes a small BLE-only device that reports to the hub. Source: `projects/plant-monitor/V2.md` (planning note; demo scope section wins).
The reference design (Drive "Plant Buddy v0.1, Variant H", CH571F, not built) differs from the brief in three places, which the owner has now decided:
- Hub MCU and display: ESP32-S3 with OLED touch, not classic ESP32 with 2.8" TFT (A-190).
- Sensor-to-hub link: bonded, encrypted BLE with the readings read by the hub, not BTHome advertising (A-191). No NUS (A-233 Done, option (a), decided by the Lead on Arsany's instruction, 14 Dec; Arsany may overrule).
- Transport: TLS with per-device credentials everywhere; no plaintext MQTT (A-192).
Requirements touched: FR-D01 (plausibility, null means no data), FR-D03 (encrypted setup), FR-A08 (release and re-claim), NFR-04 (data visible within 2 min), NFR-06 (TLS, per-device credentials), NFR-07 (EU hosting, export, deletion).
Reused, not repeated: ADR-002 (claim token), ADR-003 (ingest in an edge function), ADR-004 (per-device bearer token, hashed in DB, pinned CA with the 2 Dec addendum), ADR-008 (premium flag), `interfaces/openapi.yaml` `/ingest`, `interfaces/device-report.schema.json`.
Not changed here: ADR-011 (v1 phone setup: BLE off after setup, no link bonding) and ADR-012 (v1 LAN hub with Mosquitto and Node-RED). The V2 demo uses neither the Pi hub nor a LAN broker.

## Decision
1. **Topology.** Sensor (CH571F, BLE peripheral, GATT server with one readings characteristic that requires an encrypted, bonded link; no NUS, A-233 Done, option (a), decided by the Lead on Arsany's instruction, 14 Dec; Arsany may overrule) <-> hub (ESP32-S3, Wi-Fi, OLED touch). The hub is the only cloud client. The sensor never connects to the cloud and never holds a cloud token.
2. **Hub to cloud.** The hub posts batches to the existing `/ingest`, one batch per sensor, each with that sensor's own device token (one token per sensor, ADR-004, A-199, A-202; issued at pairing, ADR-019a decision 4). Mechanism: step 5 (A-232). Over TLS with the pinned CA. Ingest, claim and the app are unchanged (A-193).
3. **Forecast.** The hub computes a rule-based forecast (thresholds and slopes). No ML model runs in the demo (A-195). FR-E01 to FR-E04 are not built for V2.
4. **Premium views.** The app adds only premium screens for V2, gated by the existing premium flag (ADR-008).

## Pairing flow
Pairing is started on the sensor (button or serial) and completed on the hub.
1. **Sensor pair mode.** Either (a) hold the sensor button for 3 s, or (b) send the pair command on the sensor's local USB serial port. Serial is local only: it has no network path, and it is for bench and demo use. Pair mode advertises for a fixed window (proposed 60 s, firmware constant). The advertisement carries no sensor id; the pairing read in step 4 is the only source (A-233, Done). The button is SW1, which is also the CH571F boot strap (PB22 low at power-up): the 3 s hold is read only after boot completes (V2.md gap 4).
2. **Hub starts pairing on the OLED touch screen** ("Add sensor"). The hub scans, connects to the sensor's GATT server and starts LE Secure Connections pairing with bonding.
3. **Passkey confirmation (proposed, inside A-191).** The hub shows a 6-digit passkey on the OLED; the user confirms it by touch on the hub. "Just Works" pairing is not allowed, because it gives no protection against a man in the middle on the link.
4. **Bond.** Both sides store the bond keys. After bonding, the hub reads the sensor's `sensor_id` by an encrypted, bonded read of the readings characteristic (A-233 Done, option (a); no advertised id; decided by the Lead on Arsany's instruction, 14 Dec). It stores the id with the bond in the hub's NVS. The hub posts that string as `sensor_id` (ADR-019a decision 2). A local uint32 index may stay in the hub as an internal slot index, but it is never sent. Re-pairing replaces the bond. Unpair on the hub deletes the bond and the stored id; the sensor clears its copy on unpair or factory reset.
5. **Token to the hub.** The hub's cloud device token comes from the existing claim flow (ADR-002: app issues a one-time claim token, hub presents it on its first `POST /device-claim`, and receives its token per ADR-004. The claim is its own call `/device-claim`, not `/ingest`: `interfaces/README.md` decisions table, row 4 (file line 24), which supersedes ADR-002's `/ingest` wording). Per-sensor tokens come from the same claim call (A-232, Done, Arsany 14 Dec, option a: extend the existing claim flow, ADR-002). The hub's `POST /device-claim` (claim token, `hw_id`, `fw`) also carries the `hw_id` of each sensor paired on the hub. The 200 response returns one `device_token` per sensor next to the hub's own. Each token is random and only its SHA-256 is stored (ADR-004). The hub stores each sensor token in NVS under that sensor's `sensor_id`. The sensor never receives a token: it holds only its bond (ADR-019a decision 4, A-202). The `/device-claim` request and response schema change in the 7.7 PR. How a sensor paired after the claim gets its token is not decided (7.7). A-232 names a second call only as option (b), and the sheet does not decide it. A claim token is single-use (ADR-002).
6. **End.** Pairing ends on success, on the 60 s window expiring, or on touch cancel on the hub. Only one sensor pairs at a time.

## Data flow
1. Sensor samples every 15 min (FR-D04 unit of record: one 15-min sample). The hub reads each sensor's readings over the encrypted BLE link as one JSON object in the hub-mqtt format: `interfaces/hub-mqtt.md` section 3 (lines 33-49). The object carries `v`, `ts` and the six reading fields; `forecast_h` and `fw` are not in the sensor reading. Missing values are sent as null, never 0 (V2.md data contract, FR-D01). Timestamps (engineering default; Arsany can overrule): the sensor has no clock. It keeps `seq`, its sample number (+1 per 15-min sample, kept in flash, never reset), and stores each sample with its `seq` and readings. `ts` is computed at read time: `ts = base + seq × 900`. At its first successful connection the hub reads the sensor's `seq_now`; the base write carries `seq_now`, and the hub computes `base = hub_unix_now − seq_now × 900` and writes `base` once. The sensor keeps `base` in flash and refuses any later write. Samples taken before the first connection are not dropped: they wait in the buffer, and their `ts` is computed at the first read after the base exists. The buffer holds 96 samples (FR-D04, 24 h). Overflow: at 96 samples, the oldest is dropped. Drift: the sensor's 15-min timer is uncalibrated; over a 24 h outage at 100 ppm the error is about 9 s. A read returns the oldest unacknowledged sample from the sensor's offline buffer (FR-D04: 96 samples, 24 h). Ack rule: after a successful `/ingest` for a sample, the hub writes an ack carrying that sample's `ts` to the readings characteristic. The ack is an encrypted, bonded write. The sensor drops a sample only when the ack with its `ts` arrives. An un-acked sample stays at the head of the buffer, and the next read returns it again; ingest is idempotent on (device, ts), so the re-send is safe. No sample is lost for an outage of up to 24 h (96 samples); a longer outage drops the oldest. This is an engineering default; Arsany can overrule it.
2. Hub validates each sample against the FR-D01 ranges (stored and flagged, not dropped, as in `db-schema.sql`), runs the forecast, and keeps a local copy for the OLED.
3. Hub posts one batch per sensor to `POST /ingest` over TLS 1.2+ with `Authorization: Bearer <that sensor's device token>`, `sensor_id` set to the sensor's paired `nw-` id (ADR-019a decisions 2 and 4). The hub's own token is used only for hub-level calls: the claim exchange in step 5 and `/device-release` (Security). Ingest is idempotent on (device, ts), so retries are safe (openapi `/ingest`). The ack after a successful `/ingest` follows the ack rule in step 1.
4. Ingest writes within the NFR-04 budget; the app reads with RLS as today (NFR-07 export and deletion unchanged).

## Security
- Transport: TLS everywhere (NFR-06). The hub trusts only the pinned CA (ADR-004 addendum, 2 Dec). No plaintext MQTT, no LAN broker in V2.
- BLE: the readings characteristic requires an encrypted, bonded link for read. Without that, the bond protects nothing. The ack write (data flow step 1) is an encrypted, bonded write, under the same rule. The passkey step (pairing step 3) is part of the same pairing.
- Credentials: one device token per sensor (plus the hub's own), stored hashed in the DB and in NVS on the hub (ADR-004, ADR-019a decision 4). The sensor holds no cloud credential. BLE bond keys live only on the hub and the sensor, never in the repo or in cloud rows.
- Release (FR-A08): releasing the hub in the app revokes its device token (`/device-release`). The hub then clears its bonds on next boot or on its own unpair. Known gap: the released hub's bonds are not revoked by the cloud call (R-3).
- Flash: no flash encryption for the demo (owner decision A-155 accepted this risk for the v1 demo; V2 hub needs its own decision before any customer unit, R-5).

## Out of scope for the demo
- Custom hub enclosure and custom hub PCB; sensor PCB Variant H and JLCPCB sensor PCBA are V2.1 (A-194). The demo uses dev boards and perfboard.
- CE RED and FCC radio certification, antenna tuning, child-safe battery door (NFR-08 and V2.md section 6 are deferred).
- Edge-AI ML (FR-E01 to FR-E04), TFLite models and model OTA (A-195).
- Raspberry Pi hub, Node-RED, LAN MQTT broker, own web dashboard (FR-H01 to FR-H03, ADR-012), and the Home Assistant bridge (FR-I01).
- Hub OTA (FR-D05) and battery life measurement (NFR-01): not decided for V2; the demo is flashed by hand.
- Peter is not involved in V2 (owner). Bench and flashing steps therefore have no work order yet (R-4).

## Requirement changes for the Requirements doc
These are decisions by the owner, recorded here so the Requirements doc can be updated later. Nothing in the v0.1 text is edited here.

| Ref | Change | Requirement IDs affected |
|---|---|---|
| A-190 | Hub is ESP32-S3 with OLED touch (replaces the reference's classic ESP32 with TFT) | FR-D02 (hub role), TEAM 6 MCU list |
| A-191 | Sensor-to-hub BLE is bonded, encrypted pairing (V2 only; v1 setup stays ADR-011). No NUS (A-233 Done, option (a), decided by the Lead on Arsany's instruction, 14 Dec); readings read as JSON in the hub-mqtt format | FR-D03 (V2 variant) |
| A-192 | TLS with per-device credentials everywhere; no plaintext MQTT | NFR-06 |
| A-193 | Hub posts to the existing ingest over TLS; app unchanged | FR-D02, FR-D04 (hub as uploader), NFR-04 |
| A-194 | Sensor PCB from Variant H (CH571F), for V2.1 only | Hardware, not in v1 FR/NFR |
| A-195 | V2 demo scope: 3 s hold or serial pairing; rule-based forecast, no ML; premium views only; custom enclosure and CE/FCC deferred | FR-E01 to FR-E04 deferred; NFR-08 deferred; FR-P (premium views only) |
| Owner note | Peter is not involved in V2 | TEAM 12 (work orders) |

## Risks and open points
- **R-1 BLE stack unverified.** CH571F GATT read of the readings characteristic, LE Secure Connections with bonding and the passkey flow on the dev board are not checked against the vendor SDK. Status: not verified. Bench check needed before the demo.
- **R-2 Per-sensor field in ingest.** Schema done on main (`device-report.schema.json` line 14, optional `sensor_id`, pattern `^nw-[0-9a-f]{12}$`, ADR-019a decision 2). `ingest_batch` check done (migration `20261205000013_ingest_sensor_id.sql`). Still open: the sensor token mechanism (ADR-019a decision 4, O-1).
- **R-3 Bond revocation on release.** Release does not revoke bonds on the hub through the cloud. Accepted for the demo; the hub clears bonds on unpair.
- **R-4 Hands-on work without Peter.** Flashing, bench tests and the demo build have no owner now. Needs Arsany decision (who does the hardware steps).
- **R-5 Flash encryption and token storage on the V2 hub** are not decided. Needed before any customer unit.
- **R-6 Battery life of the V2 sensor** (CR2032 target) is not measured; the demo does not claim NFR-01.
- **R-7 Numbering and scope.** The owner's brief named this file ADR-009, but ADR-009 already exists (OTA). This record uses ADR-019. Whether V2 replaces the v1 device is open.
