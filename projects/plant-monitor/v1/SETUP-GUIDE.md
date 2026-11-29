# Plant Monitor v1: setup guide

Step by step, one part at a time. Do the parts in order: **1 firmware, 2 wiring, 3 case, 4 app, 5 cloud, 6 first use**. Where a detail is in a source file, the step links to it.

Keep J1 open whenever USB is connected to the perfboard. Keep the cell unplugged while you solder.

---

## 1. Firmware (ESP32-C3 SuperMini)

**You need:** a computer (Windows, Linux or macOS), git, Python 3, ESP-IDF **v5.4**, a USB **data** cable, the SuperMini.

1. Install ESP-IDF v5.4. Follow [`firmware/DEV_GUIDE.md`](../firmware/DEV_GUIDE.md) section 2.
2. Clone the repo and open the ESP-IDF terminal every time you work (DEV_GUIDE 2.5).
3. Go to the firmware folder:
   ```
   cd projects/plant-monitor/firmware
   ```
4. Build the v1 option (from [`FIRMWARE-BENCH.md`](FIRMWARE-BENCH.md) section 2):
   ```
   idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.v1" set-target esp32c3
   idf.py build
   ```
   Done when the last line says `Project build complete`. If you build again later with another board, delete `sdkconfig` first.
5. Flash and watch the serial output. Use the exact command for your OS in [`DEV_GUIDE.md`](../firmware/DEV_GUIDE.md) section 3.2 (the v1 command needs `-B build-v1 -DSDKCONFIG=sdkconfig.v1`).
6. Before flashing, make sure J1 is open and the USB data cable goes into the SuperMini only (part 2).
7. Check the first lines against [`FIRMWARE-BENCH.md`](FIRMWARE-BENCH.md) section 4 (steps S1 to S9). Write each result in the table. Do not decide anything yourself: send the log.

**Do not:** set a real API URL or secret in any tracked file. The bench run does not use the network.

---

## 2. Wiring and components (perfboard)

**You need:** the parts in [`WIRING.md`](WIRING.md) section 1, the perfboard (70 x 50 mm), a soldering iron with flux, a multimeter.

1. Read the **power rules** first: [`WIRING.md`](WIRING.md) sections 2 and 2.1. The cell feeds OUT+ and OUT-, never B+ and B- directly.
2. Solder the perfboard following [`perfboard-layout.svg`](perfboard-layout.svg) and the pin map in WIRING.md section 3. The pin headers go in first.
3. Solder the **pigtail** from the TP4056 module to the cell's JST plug (red = +, black = -).
4. Check **polarity with the multimeter before the first plug-in** (WIRING.md section 2.5). Cell unplugged first.
5. Fix the **charge current resistor** on the TP4056 module before charging (WIRING.md section 2.6). Charging at the default is not acceptable.
6. Set **J1 as a switch**: use a slide switch, not a shunt (WIRING.md section 2.3). Keep J1 open for flashing.
7. Connect the sensors:
   - BH1750 light sensor (I2C, address 0x23)
   - AHT20 temperature and humidity (I2C, address 0x38)
   - Capacitive soil sensor (3 pins: GND, VCC, AOUT) on J3
8. Check continuity and shorts with the meter before any power (WIRING.md section 7, steps 1 to 5).

**Do not:** connect the 2 x AA holder or the WeMos D1 mini. They are not used in v1.

---

## 3. Case (3D print)

**You need:** the Bambu Lab P1S with AMS, black, grey or white PETG, one spool each.

1. Use the **compact round 2** housing: [`../enclosure/v1_demo_compact/`](../enclosure/v1_demo_compact/).
   - Base: `enclosure_v1_demo_base.3mf` (print) or `.stl` (other slicers).
   - Lid: `enclosure_v1_demo_lid.3mf` (print) or `.stl`.
   - Use the `.3mf` files first: the print orientation is already set in them.
   - Reference only, not printed: `enclosure_v1_demo_assembly_with_reference_parts.step`.
2. Print settings (from [`team/standards/3d-manufacturing.md`](../../../team/standards/3d-manufacturing.md)):
   - Material: **PETG**, 0.4 mm nozzle only
   - Layer height 0.16 to 0.20 mm, 4 to 5 wall loops, infill 20 to 35 %
   - Minimise supports
3. Print a **test first** of the USB-C opening area, because the bridges over the openings are not yet proven (CHECKLIST item).
4. Fit-check with the perfboard and parts before gluing or closing the box. Use a caliper.
5. Never close the box while the cell is charging. Charge with the lid open.

**Known limit:** the box is indoor only: not splash-proof, not IP rated.

---

## 4. Phone app

Two ways to use the app. Start with the first one.

### 4a. Try the app in a browser (no phone, no hardware)

From `projects/plant-monitor/app`:
```
npm ci
npm run typecheck && npm test
EXPO_PUBLIC_MOCK_AUTH=1 npx expo start --web
```
Done when the browser opens the app and you can move through the screens with fake data.

### 4b. Run on a real phone (needed for setup of a real sensor)

1. Build a **development build**. Expo Go cannot do Bluetooth. Use `npx expo run:android` (or `run:ios`), or an EAS development profile. See `app/README.md`.
2. Set these environment variables before the build. **Names only here; the values come from Arsany and are never written into a file:**
   - `SUPABASE_URL`
   - `SUPABASE_PUBLISHABLE_KEY`
3. Install the build on the phone and sign in.

**Not done yet:** the app has not been run on a real phone. Test 5.5 (setup with a real sensor) is still open.

---

## 5. Cloud (Supabase)

The cloud project **nilwerk-cloud** is already live: database, storage, cron jobs and the edge functions (device claim, ingest, export, delete account, analytics, API keys). For the demo you do not deploy anything.

1. To check the cloud code and tests: from `projects/plant-monitor/cloud`, run `bash test.sh` (needs Postgres 16; the test script explains the setup).
2. Schema and API contract: `docs/interfaces/db-schema.sql` and `docs/interfaces/openapi.yaml`.
3. The MCP connection for an AI assistant is in the app under **Connect your AI** (premium accounts). It is shown but not active in v1 (decision A-162).

**Do not:** commit a service key or database password. The publishable key goes into the app build only, from the environment.

---

## 6. First use of the prototype

1. Power the perfboard from the cell (J1 **closed**, USB unplugged). Check the battery reading in the serial output is plausible.
2. Put the soil sensor in a pot. Note that the **soil calibration is a placeholder** until Mira sets it from the air and water readings (FIRMWARE-BENCH S5). Until then the soil percentage is not meaningful.
3. Put the unit where the light sensor is not blocked and it can see the room.
4. Open the app, sign in, and add the sensor (setup flow). The setup needs the real phone build (4b).
5. Check the readings over the next hours in the hourly table. Empty hours are not shown; each shown hour has a reading.
6. **Never** charge the cell inside the closed box or unattended.

**If something fails:** write down the step, the serial line or the screen, the date and time. Send it to Nora (for the sheet) or to Mira (firmware) or to Leo (app). Do not change calibration, wiring or the cell yourself without the owner's OK.
