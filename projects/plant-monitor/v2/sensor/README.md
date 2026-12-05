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
  `device_id`, `seq`, `uptime_s`, `readings` (`soil_moisture_pct`, `light_lux`,
  `temperature_c`). A missing sensor is `null`, never 0. Limit 1024 bytes including `\n`.
  The line is never truncated: over the limit or the buffer it returns an error.
- `src/pairing.{h,c}`: state machine `IDLE`, `PAIR_MODE` (60 s), `PAIRED`, `BONDED`.
  A button hold of 3 s enters pair mode once per press; a short press does nothing.
  The serial command `PAIR` (any case) enters pair mode. A stored bond makes a timeout
  return to `BONDED`, not `IDLE`.
- `test/test_sensor.c`: 21 tests, 77 checks. Covers the 3 s hold, the short press, the
  serial command, null for a missing sensor, the 1024-byte limit, and a golden line.

## Not in this round (open, not verified)

- Next slice: BLE advertising (the pair-mode advertisement and the NUS link). This PR has no BLE code;
  the title no longer says BLE.
- BLE advertising and the Nordic UART service (A-191) need the CH571F SDK. The packed
  line is the payload. A 1024-byte line must be chunked to the negotiated NUS MTU.
- Sleep between readings, current per state (NFR-01) and the hardware button: not run.
- Bench steps for the hardware are not run. A bench procedure is still to be written
  under `tests/procedures/`.
- BLE pairing security (A-191) and TLS (A-192) are not decided here.
