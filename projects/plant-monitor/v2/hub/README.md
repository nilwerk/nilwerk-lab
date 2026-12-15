# V2 hub firmware: logic and host tests (task 7.4)

ESP32-S3 hub with OLED touch display, V2 demo scope (see `projects/plant-monitor/V2.md`).
This folder holds the pure-C logic and its host tests. No ESP-IDF, no board needed.

## ESP32-S3 ESP-IDF app (A-211)
`CMakeLists.txt` and `main/` build the hub logic for `esp32s3` (`idf.py set-target esp32s3 && idf.py build`, CI job `hub-esp32s3`).
Wired in `main/main.c`: the serial `pair` and `claim <token>` console commands (A-220), the NVS token store and the TLS transports (`main/hub_tls_transport.c`: esp_http_client with the pinned CA from `nw_ingest_ca.h`, no certificate bundle; an empty pin refuses the send). The status view runs through a console mirror of the OLED. Stubbed: the BLE adapter (scan, bond, encrypted read), Wi-Fi join, the OLED driver and touch, SNTP, the poll loop. **Clock:** SNTP is a stub, so the first real TLS handshake fails on the 1970 clock (certificate validity) until SNTP is wired; do SNTP before claim on the bench.
Set the cloud base URL with `idf.py menuconfig` > Nilwerk hub (`HUB_CLOUD_BASE_URL`, https only, not a secret); empty means not configured.
Not verified on hardware: no bench run.

**Not in this round:** the drivers listed above and any flashing. Those need the dev board (Peter, work order).

## Modules (`src/`, headers in `include/`)
- `hub_pairing`: paired sensor ids (`nw-` strings, max 8; refused unless `nw-` plus 12 lower-case hex), bonded flag. A-191 (ADR-019, Accepted 5 Dec 2026) set bonded, encrypted sensor-to-hub BLE; A-233 (14 Dec) replaced NUS with an encrypted bonded read of the readings characteristic (no advertised id). The 6-digit passkey step is proposed within the bonded pairing.
- `hub_pair_cmd`: the serial `pair` command (USB-Serial/JTAG console, A-220). It calls `ble.pair_read_id` (scan, bond, encrypted bonded read of the readings characteristic, A-226/A-233), refuses a link that is not encrypted and bonded, refuses an id that is not `nw-` + 12 lower-case hex (and drops that bond), and stores the sensor as bonded. Replies `ok nw-...` or `err <reason>`.
- `hub_http_policy`: the checks in front of the TLS transport: `https://` only (no user info, no blanks, no REPLACE placeholder), bearer header only from a clean token (no CR/LF injection), base URL + path join. `hub_claim_cmd`: the serial `claim <token>` command; the reply never contains the token.
- `hub_ui_view`: minimal OLED status view, driven by `hub_ui_fsm` (home: sensors, Wi-Fi, clock, cloud; sensor list: id tail + moisture or `no data`, never 0; pair mode). Draws only through `hub_oled_port_t.show_line`, writes every row each time. Until the display driver exists, `main.c` mirrors the rows to the console as `[oled] <row>: <text>`. [assumption: 128x64, 6 rows x 21 characters.]
- `hub_poll`: poll scheduler, one slot per paired sensor, 60 s interval (`[proposed]`).
- `hub_reading_json`: report to JSON, `docs/interfaces/device-report.schema.json` (`v`, `sent_at`, `trigger`, `fw`, `sensor_id`, `samples` with `ts`); missing values are `null`, never 0; refused before SNTP sync (time below 2023-11-14).
- `hub_forecast`: rule-based dry-soon when moisture < 30 % (`[proposed]`, not calibrated).
- `hub_ui_fsm`: touch screen states home, sensor list, pair mode.
- `hub_ingest`: POST client; refuses non-`https://` URLs and missing or placeholder tokens. Maps HTTP status: 401 auth, 403 `device_mismatch`, 400/413/426 refused, 5xx and no answer retry.
- `hub_port`: port interfaces for the BLE central, Wi-Fi, OLED, touch and SNTP clock (FR-D03, ADR-019 steps 4 and 5). Host tests pass fakes. **The ESP-IDF adapters are not written** (no ESP-IDF in the sandbox, no bench).
- `hub_link`: parses the sensor's readings object, the hub-mqtt telemetry format (`interfaces/hub-mqtt.md` section 3): `v` = 1, `ts`, six reading fields. No `sensor_id` in the object. A null stays absent, never 0. Values are kept in hundredths.
- `hub_sync`: one poll per paired sensor. (1) On the first connection the hub writes the sample clock base once (`base` = SNTP now; PR #365); a refused write is not retryable. (2) It reads the oldest unacknowledged sample over the bonded link and refuses any peer that is not the stored `sensor_id` (identity from the bond, since the object has no `sensor_id`). (3) It posts with the stored `sensor_id`. (4) It writes the ack only after the cloud returns 2xx. A refused or failed post is not acked. A `device_mismatch` is refused and not retried.
- `hub_claim`: claim client (ADR-019 step 5, A-232 option a). ONE `POST /device-claim` with `hw_id`, `claim_token`, `fw` and `sensors[]` (the paired ids) returns the hub token and one token per sensor (openapi on PR #370). The whole answer is checked first (same sensors, each once, tokens 64 lower-case hex and all different); then each token is stored under its hw_id (`main/hub_nvs_tokens.c`, NVS key = hw_id, plaintext NVS). `hub_sync_poll_sensor_tok` posts each sensor with its own token; a sensor without a token is not polled (`SYNC_ERR_NO_TOKEN`). Late pairing after the claim is V2.1 (re-claim).

## Host simulation (sensor and hub linked)
`make -C projects/plant-monitor/v2/sim test`: mocked sensors, a fake UART, BLE link and cloud. Not QEMU. Not wired into CI yet.

## Build and test (host)
```
cmake -S projects/plant-monitor/v2/hub/test -B build-hub-host
cmake --build build-hub-host
ctest --test-dir build-hub-host --output-on-failure
```

## Config and secrets
- The device token is never in the repo. The port layer reads it from
  `config/ingest.local.json` (git-ignored). Copy `config/ingest.example.json` and fill it in on the bench machine.
- `REPLACE_ME` as the token is refused by `ingest_init` and `ingest_post`.

## Open questions for the Lead
- Poll interval (60 s) and dry threshold (30 %) are `[proposed]`; neither is in V2.md.
- Decided: the POST body follows `device-report.schema.json` (`v`, `samples`), one token per sensor.
- Decided (A-203, ADR-019a decision 2): every hub post carries a top-level `sensor_id`, `nw-` plus 12 lower-case hex. The schema has it as an optional property (A-196); the encoder refuses a report without a valid one. The server requires it to equal the token's device `hw_id` (otherwise `403 device_mismatch`).
- Decided (A-226 option a, ADR-019a decision 2): `hub_pairing` stores the sensor's `nw-` id as the pairing stores it. The hub reads it at pairing by an encrypted, bonded read (A-233); nothing is advertised. Future contract: the port layer passes the stored id into `hub_report_t.sensor_id`. `main.c` is still a stub, so no post sends it yet.
- Open: PR #303 (cloud) accepts the older `schema_version`/`readings` body and must match this shape.
