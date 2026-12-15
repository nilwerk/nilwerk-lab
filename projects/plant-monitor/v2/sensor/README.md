# V2 plant sensor firmware (CH571F): host side

Task 7.3. Owner scope of 5 Dec, design in `projects/plant-monitor/V2.md`. Transport decided 14 Dec (ADR-019 amendment).
This round is host-only: no SDK, no flashing, no hardware.

## Build and test (host)

    make -C projects/plant-monitor/v2/sensor test       # plain cc, -Werror
    make -C projects/plant-monitor/v2/sensor test-asan  # same tests with ASan + UBSan
    make -C projects/plant-monitor/v2/sensor clean

Needs only a C11 compiler and make.

## What is here

- `src/ble_adv.{h,c}`: the readings object the hub reads (`interfaces/hub-mqtt.md` section 3):
  `v` = 1, `ts`, `moisture_pct`, `moisture_raw`, `temp_c`, `rh_pct`, `lux`, `vbat_mv`. No `sensor_id`,
  `forecast_h` or `fw`. Missing values are `null`, never 0. Max 1 KiB.
- `src/sample_buffer.{h,c}`: 96 samples (FR-D04). Each sample holds its `seq`, not a `ts`. Overflow drops the
  oldest and counts it. The ack drops only the sample with that `ts` (ts maps to seq).
- `src/sensor_store.{h,c}`: `seq` and the sample clock `base` in flash. Each sample takes the next seq when it is
  taken, also before the hub connects. The hub writes `base` once; a second write is refused.
  `ts = base + seq * 900` is computed at read time, so samples taken before the first connection are kept and
  get their ts once the base exists.
- `src/sensor_cycle.{h,c}`: one cycle stores a sample (seq saved first). The readings are served only through
  `sensor_readings_read`, `sensor_readings_ack` and `sensor_readings_write_base`, each gated on a bonded and
  encrypted link (`SENSOR_ERR_NOT_BONDED` otherwise). Nothing is served before the base exists. The read does
  not drop a sample: only the hub's ack does (ack-after-ingest).
- `src/uart_pair.{h,c}`: serial `PAIR` reader on the UART behind `uart_port_t`. It sets 115200 baud (A-215 item 5)
  and feeds complete lines to `pairing_serial_line`. Lines over 32 bytes are dropped whole.
- `src/pairing.{h,c}`: state machine `IDLE`, `PAIR_MODE` (60 s), `PAIRED`, `BONDED`. A button hold of 3 s enters
  pair mode once per press. The serial command `PAIR` (any case) enters pair mode.
- `src/readings_pack.{h,c}`: an older JSON line (`schema_version`, `device_id`, `seq`). It is not the readings
  characteristic format. Kept, not deleted (TEAM §5); retiring it is Arsany's call.
- `test/test_sensor.c`: 47 tests, 350 checks. Covers the object's golden line and nulls, the 96-sample buffer and
  the ack rule, the 3 s hold, the serial `PAIR` through the UART reader, and the 1024-byte limit.

## Not in this round (open, not verified)

- No CH571F UART or GATT driver and no soil, light or temperature driver is in the repo. `uart_port_t` and
  `sensor_source_t` have no radio or sensor adapter yet.
- The readings characteristic is read over an encrypted, bonded link only (ADR-019 decision 1, Amendment 14 Dec).
  The CH571F GATT stack and the bond are not written here. NUS is dropped (Arsany 14 Dec): no NUS UUID and no NUS MTU.
- The flash driver for the CH571F is not written: `sensor_flash_t` is the seam (the tests use an in-memory fake).
- The bonded GATT characteristic and the bond itself are not written (no SDK); the gate in `sensor_cycle` is the check the stack must call.
- Sleep between readings, current per state (NFR-01) and the hardware button: not run.
- Bench steps for the hardware are not run. A bench procedure is still to be written under `tests/procedures/`.
- BLE pairing security (A-191) is decided in ADR-019 (Accepted 5 Dec 2026, amended 14 Dec): bonded, encrypted
  pairing; the passkey step is proposed. TLS (A-192) is not decided here.
