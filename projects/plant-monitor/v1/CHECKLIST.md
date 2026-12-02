# Plant Monitor v1: readiness checklist

Goal: v1 function demo on **3 units**, all checks passed or explicitly accepted by the owner.
Status as of **29 Nov 2026**. Tick a box only with evidence (log, photo, measurement, PR or test output).

Legend: `[x]` done with evidence · `[ ]` open · **Owner**: who acts next.

## A. Software and cloud

- [x] Firmware v1 build option compiles (CI job and FIRMWARE-BENCH step 0). *Evidence: CI `firmware` job.*
- [x] Firmware host tests pass. *Evidence: `firmware/tests`.*
- [x] App unit tests and typecheck pass (587 tests, tsc clean). *Evidence: PR #273.*
- [x] App hourly table: only hours with data; battery volts visible without scrolling (web render). *Evidence: PR #273, web render only.*
- [x] Cloud schema, RLS and functions live on nilwerk-cloud (claim, ingest, export, delete account, analytics, API keys). *Evidence: smoke tests 29 Nov.*
- [x] Hourly rollup cron fixed and succeeding. *Evidence: PR #268, cron history 29 Nov.*
- [x] MCP read functions applied (A-175). *Evidence: migration `20261123000010` live.*
- [ ] Phone run of the app with a dev build (test 5.5 not done). **Owner: Leo + Arsany (phone).**
- [ ] Live check of create and revoke API key with a real user token (test 5.6). **Owner: Kai.**
- [ ] Android 12+ check of the splash logo on a real phone (PR #269 merged, device check open). **Owner: Arsany.**

## B. Firmware on the bench

- [x] Bench pipeline: serial capture fails when no device is attached; redaction check gated (PR #270). *Evidence: merged to main.*
- [ ] Firmware soil calibration set from real air and water readings (`PLANT_SOIL_DRY_RAW` / `WET_RAW` are placeholders 20 / 360). **Owner: Mira, from Peter's readings.**
- [ ] Battery reading checked on the cell (not USB): the value falls in 3000 to 4250 mV. **Owner: Peter (bench step).**
- [x] One bench run from main passing all steps (flash, provisioning, app flow on phone step d, serial, cloud check, E2E, redaction check). *Evidence: run 46313838196 on main, 29 Nov 2026, success.* Note: this was the self-hosted bench; the v1 bench sections S1 to S8 by Peter are still to be run on the perfboard.
- [ ] Per-unit provisioning (security-2 salt and verifier) for each of the 3 units (task 4.F2b). **Owner: Mira + Peter.**

## C. Hardware and wiring

- [ ] Perfboard built for unit 1 (WIRING.md section 3 pin map). **Owner: Arsany or Peter.**
- [ ] Cell polarity checked with the multimeter before first plug-in (WIRING.md 2.5). **Owner: Peter.**
- [ ] TP4056 charge current resistor checked and changed if needed (WIRING.md 2.6, target 0.5C). **Owner: Peter.**
- [ ] J1 switch fitted and tested (open for flashing, closed for battery). **Owner: Peter.**
- [ ] Sensors checked: BH1750 (0x23), AHT20 (0x38), soil sensor reads in air and in water. **Owner: Peter.**
- [ ] Battery life measured (task 5.4), best and typical scenario. **Owner: Arsany.**
- [ ] Sensor accuracy against reference meters (task 5.3). **Owner: Arsany.**
- [ ] Hardware tests: rails, charge, sleep current (task 5.2). **Owner: Arsany.**

## D. Case

- [x] Compact round 2 housing designed and fit-checked on paper (`enclosure/v1_demo_compact`). *Evidence: fit-check report.*
- [ ] Test print of the USB-C openings (bridges) and the light window. **Owner: Arsany.**
- [ ] BH1750 window position confirmed on the printed lid (A-164 closed by owner). **Owner: Yara if the print shows a problem.**
- [ ] Base and lid printed (PETG, P1S), fit with perfboard and parts. **Owner: Arsany.**
- [ ] Enclosure tests: fit, splash test, stake in real soil, light window (task 5.7). **Owner: Arsany.**

## E. Security and privacy

- [x] Security and privacy checklist written (61 items). *Evidence: task 5.9 draft.*
- [x] Decisions taken: F-02 device token in plain flash accepted for the demo (A-155); F-04 tips stay rule-based, live LLM off (A-156).
- [x] Open finding F-03 (photo storage policy) accepted for v1 (A-179, 1 Dec 2026), fix in v2. F-01 (pin on the device upload) is closed in code (a071978); its OTA path is accepted for v1 under A-179 (owner decision A-181 (1), 2 Dec 2026), fix in v2. The F-01 pin is not yet compiled or checked on the live endpoint (security checklist F-08). **Owner: Theo (ADR), Firmware and Cloud backend fix in v2.**
- [ ] Re-run of the checklist after the fixes. **Owner: Ines.**

## F. End-to-end and gates

- [ ] End-to-end test (task 5.6): 2 users, 3 devices, free vs premium, tips, charts, MCP question answered. **Owner: Ines + Arsany.**
- [ ] Setup on a real phone within 3 minutes (NFR-03). **Owner: Arsany.**
- [ ] Inspection and release review of the 3 units (task 5.10, gate G5). **Owner: Arsany.**
- [ ] Gate G6 (handover, task 6.6): Arsany's acceptance.

## G. Assembly and handover

- [ ] Assemble, flash, label and charge the 3 demo units (task 6.1). **Owner: Arsany + Peter.**
- [ ] Documentation package: quick start, architecture, test report, final BOM (task 6.2). **Owner: Nora.**
- [ ] Source and design files handover (task 6.3). **Owner: Nora.**
- [ ] Photos and a 60-second demo video (task 6.4). Peter's photos need his OK for public use. **Owner: Arsany + Peter.**
- [ ] Case study page (task 6.5, can slip a few days). **Owner: Poppy + Arsany.**
- [ ] Retrospective and estimation update (task 6.7). **Owner: Nora.**

## Open decisions for the owner

- **A-176 closed**, but note: a serial-port setup failure on an existing port still exits 0 with a warning. Not changed in code. Say if you want it changed.
- **Version stamp** of migration `20261123000010` differs from the live version (accepted, not renamed).
- **v1 scope:** MCP connect is shown but not active. Edge AI on the device is moved to v1.1.

## Summary: what is left, in order

1. Bench: calibrate soil, check battery on the cell, pass one full bench run (Peter, Mira).
2. Hardware: build 3 perfboards, charge-resistor and polarity checks, measure battery and accuracy (Peter, Arsany).
3. Case: test print, then print and fit 3 boxes (Arsany).
4. App: one phone run with a dev build, then the setup test (Leo, Arsany).
5. Security: F-03 accepted for v1 (A-179); F-01 closed in code, OTA path accepted under A-179 (A-181 (1)); re-run done 2 Dec (Ines, `projects/plant-monitor/qa/security-checklist.md`). Needs Arsany: F-08 and F-09.
6. Tests and gates: 5.6 end to end, 5.10 release review, G6 acceptance (Ines, Arsany).
7. Handover docs, photos, retro (Nora, Poppy).
