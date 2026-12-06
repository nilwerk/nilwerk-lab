# Daily content pack, 2026-12-06 (EN drafts)

Status: drafts only, not approved, not posted. Sources as of 2026-12-06 07:45 Berlin, from main (merges of 5 Dec 2026). Human review line on every text: "AI agents, led and reviewed by humans."

---

## Post 1 · LinkedIn · Our plant sensor passed its tests. On a laptop.

**Layer 1: the story**

Our little plant sensor sits in the soil and sends its readings over Bluetooth to a home hub, and the hub sends them to the cloud.

This week the software for both pieces passed automated tests. The tests check pairing with a 3-second button hold, and the rule that a missing reading stays "missing", never zero. A zero would look like dry soil, and that is a lie.

No board has been flashed yet. The bench steps are planned, not done. Tested on a computer, not yet on the hardware.

**For engineers:**
- Sensor firmware: 29 host test functions, plain C, `-Werror`, no SDK. Runs in the team's CI on main (source: sensor firmware readings and pairing code and its test file, merged 5 Dec 2026).
- Hub firmware: host tests (CMake and ctest) in the same CI job, success on main, 5 Dec 2026 (source: CI check "V2 host tests", commit on main 5 Dec 2026).
- Missing values are `null`, never 0, in the sensor packet and the hub report.
- Not yet tested on hardware. The sensor's Bluetooth layer is host-only with a fake transport; no radio code runs yet. The hub's ESP-IDF app, OLED driver and TLS transport are not written in this round.

---

## Post 2 · LinkedIn · Every reading now says which sensor it came from

**Layer 1: the story**

Until this week, the hub could send readings without a clear owner. Now there is one format for the hub's upload. Each batch names its sensor. The cloud checks that name against the sensor the key belongs to, and refuses the batch if they do not match. A sensor's key can only write that sensor's own data.

The cloud side has tests for this rule, and the sensor board's electrical and layout checks run automatically whenever the V2 folder changes. None of it is live yet. Deploying the cloud part is a step for the owner, and nothing has been run.

**For engineers:**
- Ingest contract (accepted 5 Dec 2026, source: the V2 ingest decision record on main): one body, the existing device report. The hub sends `sensor_id` (`nw-` plus 12 lower-case hex), required on hub posts. A mismatch with the token returns 403 `device_mismatch` and writes nothing. Samples: 1 to 96 per request, with a `ts` each; missing values are `null`.
- Cloud tests for the hub body run in CI on main, 5 Dec 2026: edge functions (Deno lint and typecheck) and cloud DB tests, both success. The full mutation suite was skipped on that run, so no mutation result is claimed.
- Sensor board: KiCad ERC and DRC, errors only, CI job "V2 sensor board ERC and DRC", success on main, 5 Dec 2026. Not yet done: Gerber export, the pick-and-place check, and the ground-zone refill (source: the sensor board's order checklist on main, 5 Dec 2026).
- Not yet tested on hardware. Not deployed to the cloud.

---

## Story · Plain language · A case for a board that is not printed yet

Our sensor needs a case that fits its circuit board, keeps the battery in, and lets the light reach the light sensor and the LEDs.

This week the team took the board's outline from the board file and wrote a fit note: where the screws could go, where the button sits, where the battery goes. The numbers are proposals. A gap of 0.3 mm around the board. Walls of 3 mm.

Two things are still open: how tall some of the parts are, and whether the case should hold the board with screws at all. Nothing is printed, and the fit has not been tried on a real board. The case is a design on paper for now.

**For engineers:**
- Board body 28.0 × 34.0 mm, 80 mm overall with the stalk. Source: the board file, read by the enclosure fit note, 5 Dec 2026.
- Clearance 0.3 mm per side (proposed, inside the 0.2 to 0.4 mm sliding-fit range); wall 3.0 mm (owner target); floor 1.2 mm.
- Component heights unverified: the switch height comes from a reference design, not a datasheet. The board has no mounting holes yet.
- Not yet tested on hardware. No print made.
