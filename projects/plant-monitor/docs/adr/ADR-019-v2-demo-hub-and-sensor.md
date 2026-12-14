# ADR-019: V2 demo hub (ESP32-S3) and BLE plant sensor (CH571F)

Status: Accepted for the V2 one-week demo (owner decisions A-190 to A-195, 5 Dec 2026); pairing `sensor_id` amended 14 Dec 2026 (A-226, see the last section) · Date: 2026-12-05 · Deciders: Arsany (owner), Theo
Scope: V2 demo hardware and firmware only. ADR-001 to ADR-018 keep governing the v1 device. Whether V2 replaces v1 is open (risk R-7).

## Context
V2 moves the heavy work to one home hub. The plant sensor becomes a small BLE-only device that reports to the hub. Source: `projects/plant-monitor/V2.md` (planning note; demo scope section wins).
The reference design (Drive "Plant Buddy v0.1, Variant H", CH571F, not built) differs from the brief in three places, which the owner has now decided:
- Hub MCU and display: ESP32-S3 with OLED touch, not classic ESP32 with 2.8" TFT (A-190).
- Sensor-to-hub link: Nordic UART Service (NUS), not BTHome advertising (A-191).
- Transport: TLS with per-device credentials everywhere; no plaintext MQTT (A-192).
Requirements touched: FR-D01 (plausibility, null means no data), FR-D03 (encrypted setup), FR-A08 (release and re-claim), NFR-04 (data visible within 2 min), NFR-06 (TLS, per-device credentials), NFR-07 (EU hosting, export, deletion).
Reused, not repeated: ADR-002 (claim token), ADR-003 (ingest in an edge function), ADR-004 (per-device bearer token, hashed in DB, pinned CA with the 2 Dec addendum), ADR-008 (premium flag), `interfaces/openapi.yaml` `/ingest`, `interfaces/device-report.schema.json`.
Not changed here: ADR-011 (v1 phone setup: BLE off after setup, no link bonding) and ADR-012 (v1 LAN hub with Mosquitto and Node-RED). The V2 demo uses neither the Pi hub nor a LAN broker.

## Decision
1. **Topology.** Sensor (CH571F, BLE peripheral, NUS server) <-> hub (ESP32-S3, Wi-Fi, OLED touch). The hub is the only cloud client. The sensor never connects to the cloud and never holds a cloud token.
2. **Hub to cloud.** The hub posts batches to the existing `/ingest` as one device, with its own device token (ADR-004), over TLS with the pinned CA. Ingest, claim and the app are unchanged (A-193).
3. **Forecast.** The hub computes a rule-based forecast (thresholds and slopes). No ML model runs in the demo (A-195). FR-E01 to FR-E04 are not built for V2.
4. **Premium views.** The app adds only premium screens for V2, gated by the existing premium flag (ADR-008).

## Pairing flow
Pairing is started on the sensor (button or serial) and completed on the hub.
1. **Sensor pair mode.** Either (a) hold the sensor button for 3 s, or (b) send the pair command on the sensor's local USB serial port. Serial is local only: it has no network path, and it is for bench and demo use. Pair mode advertises NUS for a fixed window (proposed 60 s, firmware constant). The button is SW1, which is also the CH571F boot strap (PB22 low at power-up): the 3 s hold is read only after boot completes (V2.md gap 4).
2. **Hub starts pairing on the OLED touch screen** ("Add sensor"). The hub scans, connects to the sensor's NUS service and starts LE Secure Connections pairing with bonding.
3. **Passkey confirmation (proposed, inside A-191).** The hub shows a 6-digit passkey on the OLED; the user confirms it by touch on the hub. "Just Works" pairing is not allowed, because it gives no protection against a man in the middle on the link.
4. **Bond.** Both sides store the bond keys. The hub stores the sensor's own id with the bond in its NVS (superseded: the hub no longer assigns a local `sensor_id`, see Amendment A-226 below). Re-pairing replaces the bond. Unpair on the hub deletes the bond and `sensor_id`; the sensor clears its copy on unpair or factory reset.
5. **Token to the hub.** The hub's cloud device token comes from the existing claim flow (ADR-002: app issues a one-time claim token, hub presents it on first `/ingest`, receives its token per ADR-004). Sensor pairing makes no cloud call and issues no sensor token.
6. **End.** Pairing ends on success, on the 60 s window expiring, or on touch cancel on the hub. Only one sensor pairs at a time.

## Data flow
1. Sensor samples every 15 min (FR-D04 unit of record: one 15-min sample) and notifies the hub over NUS. Missing values are sent as null, never 0 (V2.md data contract, FR-D01).
2. Hub validates each sample against the FR-D01 ranges (stored and flagged, not dropped, as in `db-schema.sql`), runs the forecast, and keeps a local copy for the OLED.
3. Hub posts batches to `POST /ingest` over TLS 1.2+ with `Authorization: Bearer <hub device token>`. Ingest is idempotent on (device, ts), so retries are safe (openapi `/ingest`).
4. Ingest writes within the NFR-04 budget; the app reads with RLS as today (NFR-07 export and deletion unchanged).

## Security
- Transport: TLS everywhere (NFR-06). The hub trusts only the pinned CA (ADR-004 addendum, 2 Dec). No plaintext MQTT, no LAN broker in V2.
- Credentials: one device token per hub, stored hashed in the DB and in NVS on the hub (ADR-004). The sensor holds no cloud credential. BLE bond keys live only on the hub and the sensor, never in the repo or in cloud rows.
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
| A-191 | Sensor-to-hub BLE is NUS with bonded, encrypted pairing (V2 only; v1 setup stays ADR-011) | FR-D03 (V2 variant) |
| A-192 | TLS with per-device credentials everywhere; no plaintext MQTT | NFR-06 |
| A-193 | Hub posts to the existing ingest over TLS; app unchanged | FR-D02, FR-D04 (hub as uploader), NFR-04 |
| A-194 | Sensor PCB from Variant H (CH571F), for V2.1 only | Hardware, not in v1 FR/NFR |
| A-195 | V2 demo scope: 3 s hold or serial pairing; rule-based forecast, no ML; premium views only; custom enclosure and CE/FCC deferred | FR-E01 to FR-E04 deferred; NFR-08 deferred; FR-P (premium views only) |
| Owner note | Peter is not involved in V2 | TEAM 12 (work orders) |

## Risks and open points
- **R-1 BLE stack unverified.** CH571F NUS, LE Secure Connections with bonding and the passkey flow on the dev board are not checked against the vendor SDK. Status: not verified. Bench check needed before the demo.
- **R-2 No per-sensor field in ingest.** `device-report.schema.json` identifies one device. How sensor readings are tagged inside a hub batch is not in the contract. A contract change needs its own ADR amendment (contract rule). Owner of the answer: Sana with Mira.
- **R-3 Bond revocation on release.** Release does not revoke bonds on the hub through the cloud. Accepted for the demo; the hub clears bonds on unpair.
- **R-4 Hands-on work without Peter.** Flashing, bench tests and the demo build have no owner now. Needs Arsany decision (who does the hardware steps).
- **R-5 Flash encryption and token storage on the V2 hub** are not decided. Needed before any customer unit.
- **R-6 Battery life of the V2 sensor** (CR2032 target) is not measured; the demo does not claim NFR-01.
- **R-7 Numbering and scope.** The owner's brief named this file ADR-009, but ADR-009 already exists (OTA). This record uses ADR-019. Whether V2 replaces the v1 device is open.

## Amendment (A-226, 14 Dec 2026): the sensor's own nw- id, not a local sensor_id
Author: Theo (System Architect). Decision: Arsany, 14 Dec 2026, A-226 option (a). A-226 is not in the repo; the decision text is taken from the owner's answer.
Supersedes: ADR-019 pairing step 4, where the hub assigns a local `sensor_id` (uint32). Does not change ADR-019a, which stays as accepted.

1. **Pairing stores the sensor's id.** At pairing the hub stores, with the bond, the sensor's own id as the sensor reports it: `nw-` plus 12 lower-case hex, taken from the sensor's advertisement. The format is the one `projects/plant-monitor/v2/sensor/src/ble_adv.c` checks (`sensor_id_ok`). The hub assigns no local id. The type changes from uint32 to this string.
2. **Posts unchanged.** The value stored at pairing is the `sensor_id` the hub posts. ADR-019a decision 2 still applies: it must equal the `hw_id` of the token's device, else `403 device_mismatch`.
3. **Unpair and re-pair** work as in ADR-019 step 4: the bond and the stored id are deleted together.
4. **Requirement basis.** FR-D03 is cited for the sensor-to-hub link under A-191 (ADR-019, Requirements touched). The FR-D03 text in `projects/plant-monitor/tests/acceptance-matrix.md` (and `docs/traceability.md`) describes phone-to-device setup and does not mention hub or sensor pairing, so the id rule above rests on A-226, not on FR-D03's text. Requirements v0.1 is a Google Doc not in the repo; its FR-D03 wording was not checked here.
5. **Open points (not decided here).**
   - Transport for the id. ADR-019 decision 1 uses NUS for the sensor-to-hub link, not advertising (A-191). `ble_adv.c` is the sensor's readings advertisement. Whether the id is read over the NUS link or from an advertisement needs Arsany's confirmation.
   - Posting still needs the sensor's own token (ADR-019a open point O-1, needs Arsany).
   - Code: `projects/plant-monitor/v2/hub/src/hub_pairing.c` still uses uint32 `sensor_id`. Mira's change in PR #344 (hub_pairing) follows this amendment. No code is changed here.
