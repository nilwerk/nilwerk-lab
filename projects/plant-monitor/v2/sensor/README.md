# V2 plant sensor firmware (CH571F): host side

Task 7.3. Owner scope of 5 Dec, design in `projects/plant-monitor/V2.md`.
This round is host-only: no SDK, no flashing, no hardware.

## Build and test (host)

    make -C projects/plant-monitor/v2/sensor test       # plain cc, -Werror
    make -C projects/plant-monitor/v2/sensor test-asan  # same tests with ASan + UBSan
    make -C projects/plant-monitor/v2/sensor clean

Needs only a C11 compiler and make.

## What is here

- `src/readings_pack.{h,c}`: one JSON line per reading set. Fields: `schema_version` (1),
  `device_id`, `seq`, `uptime_s`, `readings` (`moisture_pct`, `lux`,
  `temp_c`). A missing sensor is `null`, never 0. Limit 1024 bytes including `\n`.
  The line is never truncated: over the limit or the buffer it returns an error.
- `src/pairing.{h,c}`: state machine `IDLE`, `PAIR_MODE` (60 s), `PAIRED`, `BONDED`.
  A button hold of 3 s enters pair mode once per press; a short press does nothing.
  The serial command `PAIR` (any case) enters pair mode. A stored bond makes a timeout
  return to `BONDED`, not `IDLE`.
- `src/ble_adv.{h,c}`: BLE readings advertisement (ADR-019a decision 3 names, `sensor_id`
  `nw-` + 12 lower-case hex). Missing values are `null`, never 0. Behind a transport interface;
  the tests use a fake transport. No BLE stack here. The payload limit (251 bytes) is `[proposed]`.
- `src/uart_pair.{h,c}`: serial `PAIR` reader on the UART behind `uart_port_t`. It sets 115200 baud (A-215 item 5) and feeds complete lines to `pairing_serial_line`. Lines over 32 bytes are dropped whole.
- `src/sensor_cycle.{h,c}`: one readings cycle. Reads through a `sensor_source_t` and advertises with `ble_adv`. A reading not taken stays null.
- `test/test_sensor.c`: 36 tests, 173 checks. Covers the 3 s hold, the short press, the
  serial command, null for a missing sensor and in the advertisement, the 1024-byte limit,
  the sensor_id format, and golden lines.

## Not in this round (open, not verified)

- No CH571F UART or BLE driver and no soil, light or temperature driver is in the repo. `uart_port_t`, `ble_adv_transport_t` and `sensor_source_t` have no radio or sensor adapter yet.
- BLE advertising on the CH571F SDK and the NUS link are still open: the advertisement layer
  above is host-only and has no radio code.
- BLE advertising and the Nordic UART service (A-191) need the CH571F SDK. The packed
  line is the payload. A 1024-byte line must be chunked to the negotiated NUS MTU.
- Sleep between readings, current per state (NFR-01) and the hardware button: not run.
- Bench steps for the hardware are not run. A bench procedure is still to be written
  under `tests/procedures/`.
- BLE pairing security (A-191) is decided in ADR-019 (Accepted 5 Dec 2026): NUS with bonded,
  encrypted pairing; the passkey step is proposed. TLS (A-192) is not decided here.
