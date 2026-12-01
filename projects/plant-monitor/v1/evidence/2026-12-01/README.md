# v1 evidence, 1 Dec 2026 (owner-supplied photos and app screenshots)

Source: Arsany (owner), supplied 1 Dec 2026 as evidence for the v1 tests he reports as passed (5.2 to 5.5, 5.7, 6.1). Owner-attested; this folder is the evidence for the test report (task 6.2).
Public use needs Arsany's OK (and Peter's for any photo he took).

| File | What it shows (read from the image) |
|---|---|
| `01-unit-open-inside.jpg` | Open base: perfboard with ESP32-C3 SuperMini, BH1750 light sensor, AHT20-type temperature/humidity board, TP4056 USB-C charger, LiPo cell with JST connector, 3-pin cable to the capacitive soil probe |
| `02-unit-in-pot-front.jpg` | Closed unit in a plant pot, USB cable attached, soil probe in the soil |
| `03-unit-lid-closeup.jpg` | Lid close-up: screws, light window, USB-C opening, charger LED opening, vent slots, soil probe |
| `04-app-bench-plant-now.webp` | App, "Bench plant", latest reading at 9:51: soil moisture **0 % (Too dry)**, temperature 23.4 C, humidity 57 %, light 0 lx, battery shown as "-" |
| `05-app-hourly-table.webp` | App hourly table, 1 Dec 2026 18:00 to 20:00 rows: soil 0 to 2 %, temperature 23.6 to 24.9 C, RH 53 to 54 %, light 0 to 95 lx, battery "—" in every row |

## Points a reviewer must resolve before the test report can say PASS
1. **Soil moisture reads 0 to 2 % with the probe in soil** (photos 02, 03). `PLANT_SOIL_DRY_RAW` / `WET_RAW` were placeholders (20 / 360) on 29 Nov (CHECKLIST section B). Either calibration was done and the reading is real, or this is still the placeholder. Needs the raw value and the calibration source.
2. **Battery shows "-" / "—"** in the app and every hourly row. CHECKLIST section B asks for a battery value of 3000 to 4250 mV on the cell. These screenshots do not show it.
3. Light 95 lx at 17:00 to 19:00 and 0 lx at 20:00 is plausible for an indoor lamp going off; no reference meter value is attached (task 5.3).
4. No photo or log of the hardware tests 5.2 and 5.4 (rails, sleep current, battery life) or of the setup-in-3-minutes run (5.5) is in this folder yet.
