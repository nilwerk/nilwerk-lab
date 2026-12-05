# V2 hub firmware: logic and host tests (task 7.4)

ESP32-S3 hub with OLED touch display, V2 demo scope (see `projects/plant-monitor/V2.md`).
This folder holds the pure-C logic and its host tests. No ESP-IDF, no board needed.

**Not in this round:** the ESP-IDF app (BLE pairing, Wi-Fi, OLED driver), the ESP-IDF TLS
transport behind `ingest_transport_t`, and any flashing. Those need the dev board (Peter, work order).

## Modules (`src/`, headers in `include/`)
- `hub_pairing`: paired sensor ids (max 8), bonded flag (A-191).
- `hub_poll`: poll scheduler, one slot per paired sensor, 60 s interval (`[proposed]`).
- `hub_reading_json`: reading to JSON, schema_version 1; missing values are `null`, never 0.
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
- The readings payload uses `schema_version` and `readings`, as in the V2 plan, but
  `docs/interfaces/device-report.schema.json` uses `v` and `samples`. Which contract does A-193 use?
