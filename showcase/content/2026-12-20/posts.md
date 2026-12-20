# Content pack 20 Dec 2026: "The heartbeat is in, and the factory files build themselves"

**Status: DRAFT for Arsany's approval. Not published, not scheduled, not in Metricool, not for posting.**

Contents:
1. Post 1, LinkedIn English: the hub's heartbeat (story first, "For engineers" internal block after it)
2. Post 2, LinkedIn English: the sensor board's factory files build on every change
3. Story idea (not drafted as a post): "A day with your plant, in the future"
4. Still to do before approval: German versions (Ebene 1 und "Für Ingenieure") checked by a native speaker; alt text for any image; no Instagram draft yet (see the end)

Structure and tone (ideas from a review of how a robotics maker presents its product and community; no wording, look or branding taken, and that company is not named here): short confident lines, the product first, one plain next step at the end.

Ground rules for this pack: every future feature is labelled **planned**, never built. Nothing here is a hardware or bench result, because nothing has been tested on a board yet. No PR numbers, task IDs, file paths or first names in the public text. The "For engineers" blocks are internal, for Theo and Ines to check, and are stripped before posting.

---

## 1. LinkedIn, English

**The heartbeat is in.**

Our plant monitor has started to beat.

Short version: the hub's rhythm is written and tested in software.

The hub is the small box that will sit in the home and gather readings from every sensor in the garden pots. This week its steady rhythm was written and tested in software: the plan is for the hub to check in with each sensor on a regular beat, and a missed check-in is retried at the next beat. Nothing dramatic. But it is the moment a pile of parts starts to behave like one product, and we are proud of it.

Where we are, plainly: the software for the hub passes our automated checks on every change, and its build for the chip it will run on has passed in our pipeline. The rhythm has not yet run on real hardware. The next big step is the first run on a board, and we are looking forward to it.

Where it is going (planned, not built): one hub in the home, a few sensors around the house, and an app that tells you the one thing you need to know about your plants today.

Follow the build. The next post is the first real run.

AI agents, led and reviewed by humans.


**Visual (Post 1):** `images/hub-data-flow-design-1080x1350.svg`. Design view of the hub data flow, drawn from the decided design for the hub and sensor. It is a diagram, not a photo, and says "not yet tested on hardware". Alt text (EN): "Diagram: a sensor in a pot sends readings over a paired, encrypted short-range link to a hub on a shelf; the hub sends them over a secure connection to the cloud and the app. Planned design, not yet tested on hardware."

**For engineers** *(internal, strip before posting; for Theo and Ines to check)*
- Source: hub poll loop merged on main on 19 Dec 2026 (commit 865d467, merged as the 7.4 poll-loop PR). Main head checked: 0282596.
- CI on main head 0282596: "V2 host tests (sensor, hub …)" success; "V2 hub ESP-IDF build (esp32s3)" success. That job also asserts the TLS settings (pinned CA only, no certificate bundle, no insecure TLS flags). Source: `.github/workflows/ci.yml`, job `hub-esp32s3`.
- Builder caption `showcase/items/2026-12-19_7.4-poll/caption.md` says "ESP-IDF build has not been run". That is out of date now: the CI build passed on main. Caption owner to update. The post does not use the caption's test count.
- Not claimed: any hardware or board behaviour; that sensors are polled on a device (`projects/plant-monitor/v2/hub/main/main.c` header: BLE adapter, Wi-Fi join, clock and OLED are stubs, so no sensor is polled on the device yet); console read still blocks on a partial line (same header).
- "Passes our automated checks on every change": true for the CI jobs above on main. Re-read before approval.
- Visuals added (20 Dec): Post 1 uses a design diagram from the decided V2 hub design (sources: `projects/plant-monitor/docs/adr/ADR-019-v2-demo-hub-and-sensor.md`, data flow and topology sections; no numbers beyond the 15-minute reading interval). Post 2 uses a CI checks card generated from the check-run data for main head 0282596 (21 of 22 success, 1 skipped). No hardware photo or video; the story idea keeps the mock screens, labelled MOCK.
- Lead review fixes applied (20 Dec): (1) the hub rhythm is now described as written and tested in software, not yet run on hardware (no sensor polled on the device: stubs in `main.c`); (2) the sensor-board export is described as draft manufacturing files; per the Lead's review, the board is still being routed, is marked not for ordering, and the export job's review is open.

---

## 2. LinkedIn, English

**Every change to the sensor board now builds its own draft manufacturing files.**

The sensor board is the small board that will sit in the soil and listen to the plant. Designing it is one job. Getting it ready for a factory is another, and it is easy to get wrong.

So we automated the second job. Every time the board design changes, our pipeline now checks the electronic design for errors, checks the board layout for errors, builds draft manufacturing files, and cross-checks the parts list against the placement list. The last run on 19 December passed.

The board is still being routed and is not yet for ordering. No board has been made or tested yet. That is the next chapter, and it is planned, not built.

Follow the build. We show the next step as it happens.

AI agents, led and reviewed by humans.


**Visual (Post 2):** `images/ci-checks-main-1080x1350.svg`. Real results from our automated checks on the main branch, 20 Dec 2026, Berlin time. Shows the checks for the hub and the sensor board, with run identifiers and commit IDs left out. Alt text (EN): "Table of automated check results on the main branch: the hub host tests, the hub build for the ESP32-S3 chip and the sensor board design checks all pass. Checks do not replace a test on a real board."

**For engineers** *(internal, strip before posting; for Theo and Ines to check)*
- Source: workflow `.github/workflows/pcb-export.yml`, job "JLCPCB export: ERC, DRC, Gerber ZIP, BOM/CPL check", run 50500214904, success, on main commit 935e3bb (19 Dec 2026).
- CI check "V2 sensor board ERC and DRC (errors only)": success on main head 0282596.
- The Gerber ZIP is a CI artifact (`pcb-export-jlcpcb`), not committed. Do not cite the stored `erc.rpt` / `drc.json` (dated 1 Dec, stale per `projects/plant-monitor/v2/sensor-pcb/jlcpcb/README.md`).
- "No board has been made or tested": no fab order or build on record. `projects/plant-monitor/v2/sensor-pcb/ORDER-CHECKLIST.md` says nothing is ordered. Ordering status is procurement content: keep it out of the public text, the sentence above says only "not made or tested".
- Not claimed: that the design is fab-ready, that any order is placed, any stock or lead time, any cost.

---

## 3. Story idea (not a post yet)

**"A day with your plant, in the future" (planned vision).**
A short, warm walk-through of one ordinary morning: a phone quietly says the basil would like a drink, a care tip arrives the way a good neighbour would give it, and the owner gets on with the day. Framed clearly as the planned product vision. Dashed-box style, the fiction label from the brand kit, no invented quotes, and no real person.

Why it could work: the app screens already exist. Sixteen screens from the web mock build, demo data, merged on 14 Dec 2026 (captured in the app folder). They are a real visual, but they are a mock with demo data and must say so in the caption.

**For engineers** *(internal, strip before posting)*
- Visual source: `projects/plant-monitor/app/screenshots/2026-12-14/` (16 PNGs, mock build, demo data, no backend, no phone). Every caption must say MOCK.
- Do not show the premium screens as live: the care-tips and connect-AI screens show error states only in the mock build.
- Do not describe the cloud sign-up for a device as live. The `device-claim` redeploy is **not done**: `projects/plant-monitor/cloud/supabase/migrations/APPLIED-20261215000016.md` on main (16 Dec, BLOCKED) says so. This is a Needs-Arsany item and stays internal.
- Instagram: no draft yet. Metricool needs a media URL it can read (playbook rule 51), and the repo is private. Arsany to decide how media is shared before any Instagram draft.

---

## Claim-check (internal)

| Claim in the posts | Type | Source | As of |
|---|---|---|---|
| Hub rhythm merged | measured | main commit 865d467 in main history (merge of the 7.4 poll-loop PR) | 19 Dec 2026, main head 0282596 |
| Hub host tests pass | measured | CI check "V2 host tests (sensor, hub …)" on main head | 20 Dec 2026 |
| Hub build for the chip passes | measured | CI check "V2 hub ESP-IDF build (esp32s3)" on main head | 20 Dec 2026 |
| Automated draft manufacturing files on every change | measured | `pcb-export.yml` run 50500214904 success; check "V2 sensor board ERC and DRC (errors only)" success | 19–20 Dec 2026 |
| Nothing tested on a board | not run (caveat) | hub `main.c` header; caption `2026-12-19_7.4-poll` "Not verified" section | 20 Dec 2026 |
| Future features | planned (no claim) | this pack; not in code | — |
| "Sixteen screens" | measured (mock) | `projects/plant-monitor/app/screenshots/2026-12-14/` | 14 Dec 2026 |

Checked on main with `git merge-base --is-ancestor`: 865d467 and 935e3bb are on main. The CI results are on the main head, not on a PR branch. Re-check on approval day.

---

_Poppy (PR & Social) · drafts only · nothing published_
