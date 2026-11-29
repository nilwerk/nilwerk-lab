# Plant Monitor v1 (function demo): folder guide

v1 is a **function demo** on a perfboard, with a printed box, for 3 demo units. It proves the chain: sensor, firmware, phone app, cloud, and the MCP connection. It is **not** a product, not splash-proof and not certified.

Start with the **[setup guide](SETUP-GUIDE.md)**. Track progress in the **[readiness checklist](CHECKLIST.md)**.

## What is in this folder

| File | What it is |
|---|---|
| [`SETUP-GUIDE.md`](SETUP-GUIDE.md) | Step-by-step: firmware, wiring, case, app, cloud, first use |
| [`CHECKLIST.md`](CHECKLIST.md) | What is still open to close v1, with owner and evidence |
| [`WIRING.md`](WIRING.md) | Wiring and power guide (parts list, pin map, charging, flashing with J1 open) |
| [`FIRMWARE-BENCH.md`](FIRMWARE-BENCH.md) | First bench run for the firmware: expected serial lines, pass and fail |
| [`wiring-diagram.svg`](wiring-diagram.svg) / [`perfboard-layout.svg`](perfboard-layout.svg) | Diagrams (generated from `gen_wiring.py`) |

## Where the sources are (outside this folder)

| Part | Folder | Notes |
|---|---|---|
| Firmware (ESP32-C3) | [`../firmware/`](../firmware/) | Build option `v1` is in `sdkconfig.defaults.v1`. Pins: `firmware/main/board.h` |
| Phone app (Expo / React Native) | [`../app/`](../app/) | `app/README.md` for run commands |
| Cloud (Supabase) | [`../cloud/`](../cloud/) | Already live on the project nilwerk-cloud. Schema in `docs/interfaces/` |
| Housing (3D print files) | [`../enclosure/v1_demo_compact/`](../enclosure/v1_demo_compact/) | Base and lid files, see SETUP-GUIDE part 3 |
| Housing source (parametric) | [`../mechanical/enclosure_v1_demo/`](../mechanical/enclosure_v1_demo/) | `params_v1.py` is the single source |
| Print rules | [`../../../team/standards/3d-manufacturing.md`](../../../team/standards/3d-manufacturing.md) | PETG, 0.4 mm nozzle |
| Requirements | `docs/` | FR and NFR IDs |

## Status (29 Nov 2026)

- **Software:** merged. Firmware v1 build option, phone app screens, cloud functions (live), hourly history and battery display fixed.
- **Hardware:** not yet proven end to end on a passing bench run. Calibration is still a placeholder. The three demo units are not assembled.
- **Phone:** the app has not yet been run on a real phone or dev build.

The honest list of what is still open is in [`CHECKLIST.md`](CHECKLIST.md).

## Rules that apply to everything here

- Never plug the cell and USB into the perfboard at the same time. Flash with **J1 open** (see WIRING.md section 2.3).
- Charge only with J1 open, supervised, and only with the charge resistor checked (WIRING.md section 2.6).
- Do not commit secrets. Supabase keys and the API URL come from environment variables, never from files.
- Numbers from this demo are not product figures. Anything marked UNVERIFIED or ASSUMED in WIRING.md is not measured yet.
