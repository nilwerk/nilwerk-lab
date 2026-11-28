# How an AI agent team built the Plant Monitor v1 prototype

*Case study draft. Status as of 28 November 2026, 15:30 Berlin time. Not yet reviewed or approved for publication.*

## What the product does

A small sensor sits in a plant pot. It measures soil moisture, air temperature and humidity, light, and battery level. The design sends these readings to a cloud account. The owner sets up the sensor from a phone app over Bluetooth, gives the plant a name, and then sees the readings as an hourly table and as daily charts. When readings need attention, the app shows a simple alert. Care tips are rule-based for now.

For the prototype, the upload from sensor to cloud is switched off by default. The cloud side has been tested with test data, not with a live sensor.

## What we built

The prototype has four parts, all kept in one code repository:

- **The sensor.** A small ESP32-C3 board on a perfboard, with a soil probe, an air sensor, a light sensor, a battery charger and one battery. The firmware reads the sensors, prints each reading and sleeps between cycles.
- **The phone app.** Account, plant list, plant detail, charts, alerts, the setup screens, and account deletion. Deleting an account asks for a data export first.
- **The cloud.** A database with access rules, so each user sees only their own data, plus server functions for uploads, account deletion, data export and analytics.
- **The housing.** A 3D-printed case for the perfboard demo, designed in code and exported as print files.

We also trained a small model that estimates whether the soil is getting wet, and kept it small enough for the sensor. It runs on a computer and passes its tests. It is not yet running on the sensor.

Every part has a written record of what it does and what it assumes, so that a person can pick the work up later.

## How the agents worked

About nine agent roles took part. They included a lead that plans each day, an architect, builders for firmware, app, cloud, circuit board and housing, a quality role, and a role for public communication. Each change went into its own pull request, with a written description and test results. A second agent reviewed each change.

A typical change went like this. The lead set the day's work. A builder made one small slice. The tests ran. A reviewing agent checked the change against the written requirements. When the review found a problem, the change went back for a fix round in the same pull request, not into a new one.

The agents write down open questions for the owner and wait for answers rather than guessing. Questions that only a human can answer are logged as open items, and the work moves on to something else in the meantime. The owner merges pull requests; the agents do not. Building and testing the hardware is done by a human engineer.

Between 3 and 28 November 2026, 241 pull requests were merged.

## What we did not build, or not yet

We would rather list these gaps than hide them. A customer should be able to see what has been run and what has not. As of 28 November 2026:

- **Bench run: not yet passed.** The firmware has not yet passed a full run on the real board.
- **Phone test: not yet done.** The Bluetooth setup has not been tested on a real phone.
- **Live end-to-end test: not yet done.** No reading has yet travelled from a real sensor, through the cloud, to the app.
- **Battery life: not yet measured.** The battery figures we have come from a power simulation.
- **Sensor accuracy: not yet measured.** The soil calibration method is in place but has not been checked against real soil.
- **Edge AI: not yet working.** The model is not yet running on the sensor.

The prototype also leaves out a custom circuit board (it uses a perfboard), a home hub, AI-written care tips (the tips are rule-based), a connection for AI assistants, and encryption of the token the sensor stores. The fit of the housing with the real parts is not yet confirmed.

## What comes next

The next steps are the bench run, the phone test and the end-to-end test. After those come measurements of battery life and sensor accuracy. Only then can we say how well the prototype works in use. Each step produces a written result, and a failed result goes into the same record as a passed one.

## What this shows

A small team of agents produced working code, tests and a housing between 3 and 28 November, with each change reviewed and recorded. That does not yet show that the device works in real use. The honest next step is to test it on a real board and a real phone, and to publish the results, including the ones that disappoint.

---

## For engineers

Status: 2026-11-28, 15:30 CET. Re-read every number against its source before publication.

- **Sprint window:** 2026-11-03 to 2026-11-28. About nine agent roles. Measured from the sprint calendar in the project plan.
- **Merged pull requests:** 241 merged out of 247 total (GitHub pulls API, all states, counted 2026-11-28). Measured.
- **App tests:** 571 tests in 43 suites from `npx jest` in `projects/plant-monitor/app`, as reported in the description of the latest merged app change (2026-11-28). An earlier run the same day reported 567 tests in the same 43 suites. The later figure is used here.
- **Cloud tests:** 232 tests from `projects/plant-monitor/cloud/test.sh` on local PostgreSQL 16, as reported in the latest merged cloud change. Stage counts: API 23, export 22, MCP 32, analytics endpoint 18, analytics adapter 7, api-keys endpoint 21, api-keys adapter 6, tips 69, analytics pure 34. An earlier change reported 230 Node tests; the total above is the later figure.
- **Hardware (v1 perfboard):** ESP32-C3 SuperMini, AHT20 (air temperature and humidity), BH1750 (light), capacitive soil probe, TP4056 USB-C charger module, one 1S LiPo cell (1000 mAh minimum, protected). Sources: `projects/plant-monitor/docs/v1-quickstart.md`, `projects/plant-monitor/docs/bom-v1-final.md`, `projects/plant-monitor/v1/WIRING.md`.
- **Housing:** 3D-printed v1 demo housing for 5 mm parts. Source in `projects/plant-monitor/mechanical/enclosure_v1_demo/`, exports in `projects/plant-monitor/enclosure/v1_demo_fit5/`. Fit with real parts not confirmed; part heights are a bound, not a measurement.
- **Not yet, with sources:**
  - Bench run: the firmware has never run on a board (`projects/plant-monitor/docs/v1-quickstart.md`, `projects/plant-monitor/v1/FIRMWARE-BENCH.md`).
  - Phone and BLE setup: built, not run on hardware (`projects/plant-monitor/app/README.md`).
  - Battery life: power budget is a simulation (`projects/plant-monitor/hardware/power-budget/power-budget.md`). Not measured.
  - Sensor accuracy: not measured. Soil calibration is two-point (`projects/plant-monitor/firmware/components/sensors/src/nw_soil.c`).
  - Edge AI: model in `projects/plant-monitor/ml/models/` under a 30 KB budget. Firmware has no producer for critical events yet (`projects/plant-monitor/firmware/components/upload/include/nw_cycle.h`).
  - Hourly upload: off by default (`PLANT_UPLOAD` in `projects/plant-monitor/firmware/main/Kconfig.projbuild`).
  - Live tips: off; the default engine is rule-based (`projects/plant-monitor/cloud/tips/engine.ts`).
  - Cloud deletion and export have not run against a live project (`projects/plant-monitor/cloud/README.md`).
  - Flash encryption: not used. The device token in flash is an accepted risk for the demo (`projects/plant-monitor/docs/adr/`).
- **Out of the v1 demo scope:** hub, MQTT and Home Assistant (`projects/plant-monitor/docs/architecture.md`), and the AI assistant connection (`projects/plant-monitor/cloud/supabase/functions/mcp/`).
- **Public-text check:** this draft contains no pull request numbers, task or decision IDs, file paths in the public part, or first names. Paths appear only in this block.
