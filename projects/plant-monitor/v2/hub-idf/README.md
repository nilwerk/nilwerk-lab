# V2 hub: ESP-IDF scaffold (ESP32-S3)

Task A-211 (Arsany, 10 Dec 2026: option (a), yes). ESP-IDF project for the V2 hub on ESP32-S3, ESP-IDF v5.x (CI pins v5.4).

## Scope of this slice
- Built: `main/main.c` boots and logs the chip info and the scope line.
- Built: the pure-C hub logic from `../hub/src` (pairing, poll, reading JSON, forecast, UI FSM, ingest), compiled unchanged. Its host tests stay in `../hub/test`.
- **Not in this slice:** BLE pairing (NUS, ADR-019), Wi-Fi and the TLS transport behind `ingest_transport_t`, the OLED and touch driver, OTA, power management, and any flashing or bench run.
- The pin map and board variant are not defined here. They come with the board work (Peter, work order).

## Build
```
. $IDF_PATH/export.sh
cd projects/plant-monitor/v2/hub-idf
idf.py set-target esp32s3
idf.py build
```
CI job `hub-idf` (name "V2 hub ESP-IDF build (esp32s3, scaffold only)") runs `idf.py build && idf.py size` with `espressif/esp-idf-ci-action@v1`, ESP-IDF v5.4.

## Host tests (unchanged)
```
cmake -S projects/plant-monitor/v2/hub/test -B build-hub-host && cmake --build build-hub-host && ctest --test-dir build-hub-host --output-on-failure
```

## Not verified on hardware
Nothing here has been flashed or run on an ESP32-S3 board. Boot and log output are unverified on hardware.
