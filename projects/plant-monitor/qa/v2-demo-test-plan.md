# V2 demo test plan and bench steps (task 7.9)

Author: Ines (QA & Test Engineer). Sprint V2-2, from 14 Dec 2026. Gate: 7.11, date set after the PCBA order (A-218).
Status: plan only. Nothing has been run on hardware. Sensor and hub host logic is on `main` (repo claims re-checked at 6f141d2, 16 Dec 2026); the hub app, the sensor radio and the boards are not.
Source: `projects/plant-monitor/V2.md` (demo scope, owner direction 5 Dec). The demo decision is in ADR-019 (Accepted 5 Dec 2026, amended for A-226, A-232 and A-233); where the two differ, the ADR wins.

Words used here:
- **Hub**: the ESP32-S3 board with a small touch screen (OLED). It sits at home, reads the sensors and sends data to the cloud.
- **Sensor**: the CH571F plant board, powered by one CR2032 coin cell. It sends readings over Bluetooth Low Energy (BLE).
- **Pair**: the hub learns the sensor and remembers it.
- **Null**: "no reading". It is never shown or stored as 0.
- **Serial console**: a text window on a laptop that shows the messages a board sends over USB.
- **TLS**: an encrypted connection (https-style).
- **[proposed]**: a value this plan suggests. The owner has not confirmed it.
- **[7.9: mismatch Mn]**: the bench step is expected to FAIL on today's `main` until the gap is closed. It is a work item, not a plan error. Gaps (state of `main` at e5aa10e, 15 Dec 2026):
  - **M1** no sensor app calls the pair reader or prints "pair mode": `uart_pair_poll` is called only from `sensor/test/test_sensor.c` and `sim/sim.c`, and `pairing_button_down` and `pairing_button_up` (the 3 s hold) are called only from `sensor/test/test_sensor.c`; `sim/sim.c` drives the serial path, not the button. The sensor has no app `main` (the only `main` is the test runner, `test_sensor.c:1007`).
  - **M4** the hub has no Wi-Fi join and no OLED driver: `hub/main/main.c:6-7` (the STUBBED comment) lists both as STUBBED. The TLS transport exists (`hub/main/hub_tls_transport.c`). The console `claim` command reaches its claim transport without Wi-Fi (`hub_tls_claim_transport`, `hub/main/main.c` `.transport = &hub_tls_claim_transport`, called through `hub_claim_cmd_handle` at `main.c:96`), whether a claim works with Wi-Fi down is **NOT VERIFIED**: the Wi-Fi join is a stub (`hub/main/main.c:6-7`), so nothing run so far has given the board a network path for the TLS request. The OLED port only mirrors each row to the serial console as `[oled] <row>: <text>`, which is not the screen. The comment at `hub/include/hub_ingest.h:3` still says the TLS transport is not written; that comment is stale.
  - **M5** no hub code shows an "updated x s ago" text.
  - **M7** no hub code logs "publish failed".
  - **M8** no hub code marks a sensor "offline", and no sensor log line shows a restart.
  - **M9** no firmware drives LED D2 or D3.
  M2, M3 and M6 are not used in this plan.

## 1. Acceptance criteria

Test types: **host** = runs on a computer, no hardware. **bench** = a person with the real boards. **cloud** = checks the cloud database or API.

**Status: bench and cloud criteria are NOT RUN** (16 Dec 2026). No hardware log, cloud row or phone test exists. Host criteria are verified only by the PR runs named in section 2.

**AC-01 Sensor pairs by a 3 s button hold** (bench) · Req: FR-D03
- Pass: holding SW1 for 3 s puts the sensor in pair mode (serial log line "pair mode") [7.9: mismatch M1, expected to fail on `main`: no log line exists, only comments], and the hub lists it within 30 s. A 1 s press does not start pairing.
- Fail: no pair-mode line, or no listing within 30 s, or a 1 s press starts pairing.

**AC-02 Sensor pairs by a serial command** (bench) · Req: FR-D03
- Pass: the command `pair` (any case in code, comment on `pairing_serial_line` in `v2/sensor/src/pairing.h:47-49`, parser `pairing_serial_line` in `pairing.c`) typed in the sensor serial console gives "pair mode" [7.9: mismatch M1, expected to fail on `main`: the parser is called only by tests and the sim], and the hub lists the sensor within 30 s.
- Fail: no reply within 5 s, or no listing within 30 s.

**AC-03 Paired sensor stays paired after a hub restart** (bench) · Req: FR-D03
- Pass: after a hub power cycle, the sensor is online again within 2 min with no new pairing.
- Fail: the sensor has to be paired again.

**AC-04 Hub shows readings on the OLED** (bench) · Req: none in repo for the OLED screen (FR-D01 covers the five values in reports, not the display) · Needs Arsany item (open) (A-252): which requirement ID covers the OLED display
- Pass: the OLED shows soil moisture (%), light and temperature (°C), each with "updated x s ago" [7.9: mismatch M4 and M5, expected to fail on `main`: no OLED screen output and no "updated" text exist. The `[oled] <row>: <text>` serial lines do not count as a PASS]. The values match the sensor's serial log for the same sequence number (`seq`). Temperature may differ by at most 1 °C [proposed].
- Fail: a value is blank, or shows 0 where the sensor sent a reading, or differs from the serial log beyond the tolerance.

**AC-05 OLED touch changes the view**: removed from the 11 Dec run (A-215 (3)). The "tap anywhere" test is removed from the plan; the hub reacts only to named buttons (`v2/hub/include/hub_ui_fsm.h:17-19`), so a named-button test is not defined here. · Req: none in repo (criterion removed).

**AC-06 Every reading reaches the cloud over TLS** (cloud, plus bench log check) · Req: NFR-06
- Pass: each reading the hub shows is one cloud row with the same `device_id` and `seq` within 2 min. The hub log shows a TLS connection with certificate check on [7.9: mismatch M4, expected to fail on `main`: no reading is sent over TLS, because the poll loop and the Wi-Fi join are stubs (`hub/main/main.c:6-7`). The console `claim` command can start a TLS request through `hub_tls_claim_transport` (`hub/main/hub_tls_transport.c:83`) without Wi-Fi is **NOT VERIFIED**: the Wi-Fi join is a stub (`hub/main/main.c:6-7`) and nothing has run on a board. This is a separate claim step, NOT RUN.]
- Fail: a row missing after 2 min, or any plain (unencrypted) connection attempt.

**AC-07 No duplicate or lost readings in a 1 h run** (cloud) · Req: FR-D04
- Pass: each (`device_id`, `seq`) pair appears once, and at least 90 % of expected samples arrive in 1 h [proposed]. Expected: 60, one per minute (hub poll interval, `v2/hub/include/hub_poll.h:13`).
- Fail: any duplicate, or below 90 %.

**AC-08 The cloud refuses a post with no or a wrong device token** (cloud) · Req: NFR-06
- Pass: the request gets 401 or 403, and no row is written.
- Fail: any row is written.

**AC-09 Null shows as "no data", never 0** (host, and bench step 11) · Req: FR-D01 (null rule per ADR-019 and V2.md:36)
- Pass: a null reading shows "no data" on the OLED and in the app, and is stored as NULL in the cloud. No 0 appears in any of the three.
- Fail: any 0 in place of a missing reading.

**AC-10 Sensor loses power and recovers** (bench, plus cloud check) · Req: FR-D04
- Pass: within 5 min of power loss the hub shows the sensor as offline, not as live values [7.9: mismatch M8, expected to fail on `main`: no "offline" state exists in hub code]. After a new coin cell, it is online within 2 min, with no pairing. Rows for the gap are missing or NULL, not 0.
- Fail: old values shown as live, no recovery within 10 min, or 0 values in the gap.

**AC-11 Premium view in the app, for premium accounts only** (bench on a phone, plus host gate test) · Req: FR-P04, FR-P01, NFR-06
- Pass: a premium test account sees the premium view, and its latest value matches the OLED. A free test account sees no premium data.
- Fail: a free account sees premium data (stop and tell Arsany at once), or the premium view is empty while the cloud has rows.

**AC-12 Rule-based forecast on the hub** (host) · Req: none in repo for the rule-based forecast (ADR-019 line 21: "No ML model runs in the demo (A-195). FR-E01 to FR-E04 are not built for V2."; the ML requirement is FR-E01 "Thirst forecast on device", acceptance-matrix.md line 39) · Needs Arsany item (open) (A-253): which requirement ID covers the rule-based forecast
- Pass: each rule in the 7.4 rule list gives the expected output for a fixture written by hand (not produced by the code under test).
- Fail: any rule gives a different output.

**AC-13 No secrets in the repo** (host) · Req: NFR-06
- Pass: a search of the PR diff finds no Wi-Fi password, cloud key or device token. The hub reads them from local config.
- Fail: any hit.

## 2. Host tests (what the 7.3, 7.4, 7.7 and 7.8 PRs must run)

Run on the PR head commit. Each PR states the command, the test count from the job log, and the number of test files in the folder. A count mismatch is a QA fail.

- **7.3 sensor firmware:** build passes. Host unit tests for the pair logic: 3 s hold accepted, 1 s rejected, serial command enters pair mode (AC-01, AC-02). The encoder never writes 0 for a missing reading (AC-09).
- **7.4 hub firmware:** paired-sensor list survives a restart (AC-03). The OLED text for null is "no data" (AC-09). Forecast rules with hand-written fixtures (AC-12). The publish code has certificate check on (AC-06). Mutation check: flip the null check and the TLS flag; each must fail at least one test.
- **7.7 cloud ingest:** contract test for the payload fields `schema_version`, `device_id`, `seq`, `uptime_s`, `readings`. Null stored as NULL. A duplicate (`device_id`, `seq`) stored once (AC-07). Missing or wrong token gets 401 or 403 (AC-08). Run `cloud/test/rls_isolation.sql`: user A cannot read user B.
- **7.8 app:** premium gate test: free user gets no premium data (AC-11). Null renders as "no data" (AC-09). Lint, typecheck and unit tests pass.
- **All four:** secret search on the diff (AC-13).
- **Mutation rule:** for null handling, at least one mutant must hit the screen code in 7.4 and in 7.8.

## 3. Bench sequence (for Arsany)

Arsany runs these steps himself. Peter is not on V2.

**Status of steps 1 to 12: NOT RUN** (16 Dec 2026). No step has been run on hardware, so no step has a result. A mismatch note says what is expected on `main` today, not what happened.

You need: hub and sensor boards (dev boards, or the first JLCPCB board if the owner has said go), one CR2032, a USB-C cable, a laptop with a serial console (hub: USB-Serial/JTAG, ttyACM, per A-220; sensor pair command: 115200 baud per A-215 (5), set by `uart_pair_init` via `PAIR_SERIAL_BAUD`, `sensor/src/pairing.h:19`; the hub console has no baud to set), a phone with a premium and a free test account (log-ins from your password manager, not from the repo), and the cloud view link from the Lead. Write the time and PASS or FAIL for each step. On any FAIL, take a photo of the OLED and save the serial log, then stop and follow the fail action.

1. **Power the hub.** Plug in USB-C and wait 60 s. Expect: the OLED home screen shows Wi-Fi connected and cloud connected. The serial log has a "TLS" line with no error. [7.9: mismatch M4, expected to FAIL on `main`: the Wi-Fi join and the OLED driver are stubs (`hub/main/main.c:6-7`), so no TLS connection is made; today the hub logs only "hub start: N sensors paired; console commands: pair, claim <token>" (`ESP_LOGI` in `app_main`, `main.c:80`)] If not: check the Wi-Fi settings in local config, reboot once. Still failing: stop, raise it to the Lead.
2. **Pair by button.** With the sensor already running (do not hold the button while the battery goes in), hold SW1 for 3 s. SW1 is not a boot button: the netlist wires it between BTN and GND (`v2/sensor-pcb/netlist_intent.json:309-314`), and BTN connects to CH571F pin 17 (`:431`) and test point TP8 (`:405`) (A-215 (1)). Expect: "pair mode" in the sensor serial log [7.9: mismatch M1, expected to FAIL on `main`: no log line exists, and `pairing_button_down` and `pairing_button_up` (the hold) have no caller outside `sensor/test/test_sensor.c`], and the sensor is listed on the hub within 30 s. If not: repeat once. Still failing: go to step 3 and note it as a FAIL.
3. **Pair by serial command.** Use a sensor that is not yet paired: "forget sensor" is not in the 11 Dec demo (V2.1, A-215 (2)). In the sensor serial console, type `pair` and press Enter. Expect: "pair mode" in the log [7.9: mismatch M1, expected to FAIL on `main`: `uart_pair_poll` has no caller outside tests and the sim], and the sensor is listed within 30 s. If not: stop and record the FAIL. Pairing by serial is required for the demo.
4. **Readings on the OLED.** Wait up to 60 s for the first reading. Expect: moisture (%), light and temperature are shown, each "updated" under 60 s ago [7.9: mismatch M4 and M5, expected to FAIL on `main`: no OLED screen output, no "updated" text. The `[oled] <row>: <text>` serial lines do not count as a PASS]. Note the `seq` number and compare with the serial log: the same `seq` shows the same values (temperature within 1 °C). If not: a blank or 0 where the sensor sent a number is a FAIL. Stop.
5. **Touch.** Not in the 11 Dec run: the plan has no touch test (AC-05 removed, A-215 (3)). Skip to step 6.
6. **Data arrives in the cloud.** Open the cloud view. Expect: within 2 min a row with the same `device_id` (the ID on the sensor label) and the same `seq` as the OLED. Over 10 min, the `seq` values have no duplicates. If not: check the hub log for "publish failed" [7.9: mismatch M7] or TLS errors, then stop.
7. **Premium view, premium account.** Log in on the phone with the premium account, open the plant, open the premium view. Expect: a chart whose latest value matches the OLED. If not: stop and record the FAIL.
8. **Premium view, free account.** Log in with the free account, open the same plant. Expect: no premium data (locked or hidden). If premium data shows: stop at once, tell Arsany and the Lead. This is a security FAIL.
9. **Sensor loses power.** Take the CR2032 out and wait 5 min. Expect: the hub shows the sensor as offline [7.9: mismatch M8, expected to FAIL on `main`: no "offline" state in hub code], with no new live values. If old values show as live, or a 0 appears: FAIL, stop.
10. **Sensor recovers.** Put the CR2032 back in, do not press SW1. Expect: within 2 min the hub shows the sensor online with new values, and no pairing is needed. The serial log shows a restart [7.9: mismatch M8, expected to FAIL on `main`: the sensor has no log output]. If not back within 10 min: pair again with step 2, and record the FAIL.
11. **Null shows as "no data".** In the cloud view, look at the gap from step 9. Expect: missing rows or NULL values, and "no data" on the OLED and on the phone for the same time. Any 0 in the gap: critical FAIL, stop the demo run.
12. **Hub restart and 1 h soak.** Unplug the hub for 10 s, plug back in. Expect: online within 2 min and the sensor still listed, with no pairing. Then leave it running 1 h. Expect at least 54 of 60 readings in the cloud [90 %, proposed]. If below: record the count and tell the Lead.

## 4. Gate rule for 7.11 (date set after the PCBA order, A-218)

**"The demo works"** is said only when:
- every **must-pass** criterion passes on the **same commit** for the 7.3, 7.4, 7.7 and 7.8 PRs, with the bench log from steps 1 to 12 (or the waived steps marked);
- the host tests for the four PRs are green on that commit (section 2);
- a dry run of steps 1 to 12 has been done at least 2 working days before the gate [proposed].

**Must pass, no waiver:** AC-01, AC-02, AC-04, AC-06, AC-07, AC-08, AC-09, AC-11, AC-13.

**May be waived by the owner** (each waiver is a Needs Arsany item with its reason): AC-03 (demo can re-pair by hand after a hub restart), AC-10 timing (5 min offline may become 15 min), AC-12 (fewer forecast rules, if 7.4 lists them), AC-07 at 80 % instead of 90 %.

**Never waivable:** AC-06 TLS, AC-09 (no 0 for a missing reading), AC-11 (free account sees no premium data), AC-13 (no secrets).

A criterion not run (no hardware, no account, no cloud access) is "not run", never "pass". A waived criterion is "waived", never "pass", in the acceptance matrix.

## 5. Open questions for the owner

1. Serial command `pair`: the parser exists (`pairing_serial_line`, `v2/sensor/src/pairing.c`). It is called by `end_line`, which `uart_pair_poll` calls (`v2/sensor/src/uart_pair.c:10`), and `uart_pair_poll` and `uart_pair_init` are called only from `v2/sensor/test/test_sensor.c` and `v2/sim/sim.c`. No sensor app calls them, so typing `pair` on a device does nothing on `main` yet [7.9: mismatch M1]. Baud 115200 is `PAIR_SERIAL_BAUD` in the sensor (`v2/sensor/src/pairing.h:19`), set by `uart_pair_init` (`uart_pair.c:25`) behind a port interface that has no ESP or CH571F implementation in the repo. The hub has no baud setting: `HUB_PAIR_SERIAL_BAUD` (`v2/hub/include/hub_pairing.h:21`) is a reference copy that hub logic does not use, and the hub console is USB-Serial/JTAG (`v2/hub/sdkconfig.defaults:4`, A-220) (A-215 (5)).
2. Owner answer A-197: status LED present. The netlist has two LEDs: D2 (LED_L, `v2/sensor-pcb/netlist_intent.json:179-188`, CH571F pin 6 at `:448`) and D3 (LED_R, `:189-198`, pin 25 at `:440`). Choice: D2, the first listed; to verify on the board (A-215 (4)). No firmware on `main` drives either LED [7.9: mismatch M9]. No bench step uses an LED yet.
3. Owner answer A-197: 60 s. In code this is the hub poll interval (`v2/hub/include/hub_poll.h:13`). The sensor's own sample interval is not in code, so it is confirmed for the hub poll only.
4. V2.md says bench steps are work orders for Peter. You said Arsany runs them. Shall I change V2.md to match?
5. Are the demo sensors the dev boards or the first JLCPCB board? The JLCPCB lead time decides the bench date.
6. Pairing security (A-191) is still open. Does the demo accept an unencrypted pairing step?
