# V2 hub firmware: logic and host tests (task 7.4)

ESP32-S3 hub with OLED touch display, V2 demo scope (see `projects/plant-monitor/V2.md`).
This folder holds the pure-C logic and its host tests. No ESP-IDF, no board needed.

## ESP32-S3 ESP-IDF app (A-211)
`CMakeLists.txt` and `main/` build the hub logic for `esp32s3` (`idf.py set-target esp32s3 && idf.py build`, CI job `hub-esp32s3`).
Stubbed in `main/main.c`: BLE pairing, Wi-Fi and the TLS ingest transport, OLED and touch, SNTP, the serial pair handler.
Not verified on hardware: no bench run.

**Not in this round:** the drivers listed above, the ESP-IDF TLS transport behind `ingest_transport_t`, and any flashing. Those need the dev board (Peter, work order).

## Modules (`src/`, headers in `include/`)
- `hub_pairing`: paired sensor ids (max 8), bonded flag. A-191 is decided (ADR-019, Accepted 5 Dec 2026): sensor-to-hub BLE is NUS with bonded, encrypted pairing; the 6-digit passkey step is proposed within it.
- `hub_poll`: poll scheduler, one slot per paired sensor, 60 s interval (`[proposed]`).
- `hub_reading_json`: report to JSON, `docs/interfaces/device-report.schema.json` (`v`, `sent_at`, `trigger`, `fw`, `samples` with `ts`); missing values are `null`, never 0; refused before SNTP sync (time below 2023-11-14).
- `hub_forecast`: rule-based dry-soon when moisture < 30 % (`[proposed]`, not calibrated).
- `hub_ui_fsm`: touch screen states home, sensor list, pair mode.
- `hub_ingest`: POST client; refuses non-`https://` URLs and missing or placeholder tokens.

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
- Open: the approved per-sensor id has no field in the schema (`samples` and the top level are
  `additionalProperties: false`). This round the id is not in the body; the token identifies the sensor.
  Adding an id needs a schema change (ADR). Also, PR #303 (cloud) accepts the older `schema_version`/`readings` body and must match this shape.
