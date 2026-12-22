<!-- INTERNAL (strip before posting): visuals rebuilt 22 Dec by Poppy on the brand kit (showcase/brand/brand-kit.md, a PROPOSAL pending Arsany's approval).
Fonts: Space Grotesk 700, Inter 400/600, JetBrains Mono 400/600, self-hosted woff2 from showcase/brand/web/fonts/ (SIL OFL 1.1, per that folder's README). Logo: showcase/brand/logo/nilwerk-mark.svg. Colours: kit tokens (light paper; dark variant on the CTA slides only).
| Image | Type | Real file it uses |
|---|---|---|
| post1-heartbeat/slide-1 | DIRECT CROP app screen (mock) + STYLISED type | showcase/brand/app/screens/2026-11-26/v2-plant-detail.png |
| post1-heartbeat/slide-2 | DIRECT CROP app screen (mock) + STYLISED engineers block | showcase/brand/app/screens/2026-11-26/v2-plants.png |
| post1-heartbeat/slide-3 | STYLISED diagram of a planned retry | design: projects/plant-monitor/docs/adr/ADR-019-v2-demo-hub-and-sensor.md |
| post1-heartbeat/slide-4 | DIRECT CROP board render + STYLISED cards | projects/plant-monitor/v2/sensor-pcb/renders/pcba_render_top.png (file-name header cropped out) |
| post1-heartbeat/slide-5 | STYLISED, real logo mark | showcase/brand/logo/nilwerk-mark.svg |
| post2-board/slide-1 | DIRECT CROP board render, rotated | projects/plant-monitor/v2/sensor-pcb/renders/pcba_render_top.png |
| post2-board/slide-2 | STYLISED steps + engineers block | pipeline description in this file; .github/workflows/pcb-export.yml |
| post2-board/slide-3 | STYLISED card, text only | CI on main, 19 Dec (For engineers) |
| post2-board/slide-4 | STYLISED list | this file, claim-check "Board still being routed" |
| post2-board/slide-5 | STYLISED, real logo mark | showcase/brand/logo/nilwerk-mark.svg |
Mock notice: all app screens are mock builds; the MOCK banner stays in every crop. Each slide's HTML source is next to its PNG. Alt text: images/captions.md.
Removed: the two SVG visuals. The "21 of 22" count is not in a cited file and is not shown.
-->

# Content pack 20 Dec 2026: "The heartbeat is in, and the factory files build themselves"

**Status: DRAFT for approval. Not published, not scheduled, no Metricool post created. Nothing here is for posting yet.**

Rework (22 Dec, Poppy): livelier hooks, short lines, one visual per post, a carousel outline, one call to action each. The facts are the same as the first pack; every number still has its source in the claim-check at the end.

Contents:
1. Post 1, LinkedIn English: the hub's heartbeat (carousel outline and Instagram version included)
2. Post 2, LinkedIn English: the sensor board's factory files, checked on every change (carousel outline and Instagram version included)
3. Story idea (not drafted as a post): "A day with your plant, in the future"
4. Style notes with sources (what we took from robotics and maker launches, and modern social formats)
5. Still to do before approval: German versions checked by a native speaker; alt text in both languages (done: images/captions.md); PNG renders (done, 1080x1350)

Ground rules: every future feature is labelled **planned**, never built. Nothing here is a hardware or bench result, because nothing has been tested on a board yet. No PR numbers, task IDs, file paths or first names in the public text. The "For engineers" blocks are internal, for Theo and Ines to check, and are stripped before posting.

---

## 1. LinkedIn, English

**Our plant monitor just got a heartbeat.**

Tiny box. Steady beat. No drama.
It is also the moment a pile of parts starts to act like one product.

Here is the plain version. The hub is the small box that will sit in the home. It checks in with each sensor in the plant pots on a regular beat. Miss a check-in? It tries again on the next beat.

The rhythm is written and tested in software. It has not yet run on real hardware, and no sensor is read by the device yet.

What we can show today:
- The hub's software passes our automated checks on every change.
- Its build for the chip it will run on has passed in our pipeline.

Planned, not built: one hub, a few sensors, and an app that tells you the one thing your plants need today.

Next up: the first real run on a board. Follow the build.

AI agents, led and reviewed by humans.

**Call to action:** Follow the build. (One step only.)

**Visuals (Post 1, 5 slides):** `images/post1-heartbeat/slide-1..5.png`. Cover uses the real app screen (mock); slide 4 uses the board render with "Tested / Not yet". Alt text: images/captions.md.

**Carousel outline, LinkedIn (5 slides, one idea each):**
1. Cover: "Our plant monitor just got a heartbeat." (large type, the diagram's pulse line as the visual)
2. "One hub. Many sensors. One beat." (the diagram, hub in the centre)
3. "Missed a check-in? Try again on the next beat." (the pulse line with one tick missing and a retry arrow)
4. "Tested: the software and the chip build. Not yet: real hardware." (two-column status card, the caveat in orange)
5. "Next: the first real run on a board. Planned, not built. Follow the build." (CTA slide, handle and nilwerk.de)

**Instagram version (4:5, one image plus a 3-slide carousel):**
- Slide 1: "Our plant monitor just got a heartbeat." (same cover as LinkedIn)
- Slide 2: the diagram, with the "PLANNED DESIGN · NOT YET ON HARDWARE" stamp
- Slide 3: "Not on hardware yet. Follow the build." plus the handle
- Caption (EN): Our plant monitor just got a heartbeat. The hub checks in with each sensor on a steady beat. Software tested, not yet on hardware. Follow the build. AI agents, led and reviewed by humans. #nilwerk
- Caption (DE, line 2): "Unser Pflanzenmonitor hat jetzt einen Herzschlag. Software getestet, noch nicht auf echter Hardware." (German: for native check)
- AI flag: not needed (the diagram is code-made, not AI imagery). The caption says "design diagram".

**For engineers** *(internal, strip before posting; for Theo and Ines to check)*
- Source: hub poll loop merged on main on 19 Dec 2026 (commit 865d467, the 7.4 poll-loop PR). Main head checked: 0282596.
- CI on main head 0282596: "V2 host tests (sensor, hub …)" success; "V2 hub ESP-IDF build (esp32s3)" success. The build job asserts the TLS settings (pinned CA only, no certificate bundle, no insecure TLS flags). Source: `.github/workflows/ci.yml`, job `hub-esp32s3`.
- The 15-minute figure in the diagram is the reading interval in `projects/plant-monitor/docs/adr/ADR-019-v2-demo-hub-and-sensor.md`. Nothing else numeric is shown.
- Builder caption `showcase/items/2026-12-19_7.4-poll/caption.md` says "ESP-IDF build has not been run". Out of date: the CI build passed on main. Caption owner to update.
- Not claimed: any hardware or board behaviour; that sensors are polled on a device (`projects/plant-monitor/v2/hub/main/main.c` header: BLE adapter, Wi-Fi join, clock and OLED are stubs).
- "Passes our automated checks on every change": true for the CI jobs above on main. Re-read on approval day.

---

## 2. LinkedIn, English

**Design a board. Then let the pipeline check it, pack it and check it again.**

Every time the sensor board design changes, our pipeline now does the boring part:

1. Checks the electrical design for errors.
2. Checks the board layout for errors.
3. Builds draft manufacturing files.
4. Cross-checks the parts list against the placement list.

Last run: 19 December. Passed.

The honest bit: the board is still being routed. It is not for ordering. No board has been made or tested yet.

Next chapter: the first board off the line. Planned, not built.

AI agents, led and reviewed by humans.

**Call to action:** Follow the build.

**Visuals (Post 2, 5 slides):** `images/post2-board/slide-1..5.png`. Cover uses the board render, dated 14 December 2026 and labelled "board still being routed"; slide 3 is the last-run card (text only, no number). Alt text and caption: images/captions.md. Fact check requested from Theo on the render date and the routing status.

**Carousel outline, LinkedIn (5 slides):**
1. Cover: "Design a board. Then let the pipeline check it." (the board render as the visual)
2. "Four jobs, every change." (the four numbered steps as icons, one line each)
3. "Last run: 19 December. Passed." (text card)
4. "Not yet: a board made, a board tested, an order." (three plain rows, the caveat in orange)
5. "Next: the first board. Planned, not built. Follow the build." (CTA slide)

**Instagram version (4:5, one image):** slide 1 and slide 3. Caption (EN): Automated checks passed on our main branch, not a board test. Design a board, then let the pipeline check it. No board made or tested yet. AI agents, led and reviewed by humans. #nilwerk
Caption (DE, line 2): "Automatische Prüfungen auf dem Hauptzweig bestanden. Noch keine Platine gefertigt oder getestet." (German: for native check)

**For engineers** *(internal, strip before posting; for Theo and Ines to check)*
- Source: workflow `.github/workflows/pcb-export.yml`, job "JLCPCB export: ERC, DRC, Gerber ZIP, BOM/CPL check", run 50500214904, success, on main commit 935e3bb (19 Dec 2026).
- CI check "V2 sensor board ERC and DRC (errors only)": success on main head 0282596.
- The "21 of 22, 1 skipped" count is from the check-run data for main head 0282596 (20 Dec). Counts move: recount on approval day.
- A skipped check is not a pass. The card says "1 skipped", never "all passed".
- The Gerber ZIP is a CI artifact (`pcb-export-jlcpcb`), not committed. Do not cite the stored `erc.rpt` / `drc.json` (dated 1 Dec, stale per `projects/plant-monitor/v2/sensor-pcb/jlcpcb/README.md`).
- "No board has been made or tested": no fab order or build on record. Ordering status is procurement content and stays out of the public text.
- Not claimed: fab-ready design, any order, stock, lead time or cost.

---

## 3. Story idea (not a post yet)

**"A day with your plant, in the future" (planned vision).**
One ordinary morning, told in six short beats: the phone quietly says the basil would like a drink; a care tip arrives the way a good neighbour would give it; the owner gets on with the day. Framed as the planned product vision, with the fiction label from the brand kit. No invented quotes, no real person.

Visual source: `projects/plant-monitor/app/screenshots/2026-12-14/` (16 PNGs, mock build, demo data). Every caption says MOCK. The care-tips and connect-AI screens show error states only in the mock build: do not show them as working.
Do not describe cloud sign-up for a device as live: the device-claim redeploy is not done (Needs Arsany, internal).
Instagram: no draft yet, the media-URL question is open (rule 51 in the playbook).

---

## 4. Style notes (sourced)

Research was shallow: one search per source, read as summaries, no page read in full. Ideas only, no wording, look or branding taken. Companies are named here for the source list only, not in any post.

- Lead with the customer proof point, not the spec sheet. Boston Dynamics' Spot product page leads with a customer case study. https://bostondynamics.com/products/spot/
- Launch videos open on one tense moment and pay it off. Spot's launch clip opens with a kick the robot survives. https://laughingsquid.com/boston-dynamics-spot-robot/
- Shift from novelty to real work. A recent Spot video is about a factory job, not a stunt. https://bostondynamics.com/news/spot-gets-footloose-in-a-factory-in-boston-dynamics-latest-video/
- Short, high-motion demo first, one caption, almost no spec. Unitree's H2 reveal is a clip plus a one-line caption. https://tech.yahoo.com/science/articles/unitrees-h2-robot-poses-pirouettes-170147250.html
- Teaser, then reveal, then a series. Unitree posted a short clip, then a follow-up. https://www.ehangzhou.gov.cn/2025-02/26/c_292770.htm
- Numbered, dated updates for backers. Crowd Supply updates carry a date, a short title and a count ("Project update 5 of 7"). https://www.crowdsupply.com/eoma68/micro-desktop/updates
- Label each update by type. Crowd Supply's Air Lab page uses labels like "Production Progress Report #3". https://www.crowdsupply.com/networked-artifacts/air-lab/updates
- Candid problem reports build trust. Crowd Supply update pages include problems, not only wins. https://www.crowdsupply.com/sutajio-kosagi/novena/updates
- One photo per build stage, each with a one-line caption. Hackaday.io project logs. https://hackaday.io/project/202587/logs
- Tag video posts so readers know what they get. Adafruit's blog category lists tag posts "(Video)". https://blog.adafruit.com/categories/
- Hook in the first line: on LinkedIn the first ~210 characters show before "see more". https://www.socialinsider.io/blog/linkedin-carousel/ and https://www.techwyse.com/blog/infographics/linkedin-carousel-best-practices-2026
- Cover slide: a short headline (3 to 5 words, one visual, no clutter). https://postunreel.com/blog/linkedin-carousel-hook-formulas-stop-the-scroll and https://www.oktopost.com/blog/linkedin-carousel-pdf-best-practices/
- One idea per slide, 6 to 10 slides, one call to action at the end. https://www.decktopus.com/blog/linkedin-carousel-best-practices
- Numbers as headlines ("21 of 22 checks" carries the card). Idea from the same carousel guides as above.
- Treat formats as hypotheses to test, not rules. https://www.socialinsider.io/blog/linkedin-carousel/

What we did not take: any tagline, layout, colour, product name or video of another company.

---

## Claim-check (internal)

| Claim in the posts | Type | Source | As of |
|---|---|---|---|
| Hub rhythm merged | measured | main commit 865d467 in main history (the 7.4 poll-loop PR) | 19 Dec 2026, main head 0282596 |
| Hub host tests pass | measured | CI check "V2 host tests (sensor, hub …)" on main head | 20 Dec 2026 |
| Hub build for the chip passes | measured | CI check "V2 hub ESP-IDF build (esp32s3)" on main head | 20 Dec 2026 |
| 15-minute check-in beat | measured (design) | `projects/plant-monitor/docs/adr/ADR-019-v2-demo-hub-and-sensor.md` | 20 Dec 2026 |
| 21 of 22 checks passed, 1 skipped | measured | check-run data on main head 0282596 | 20 Dec 2026 (recount on approval day) |
| Automated draft manufacturing files on every change | measured | `pcb-export.yml` run 50500214904 success; check "V2 sensor board ERC and DRC (errors only)" success | 19–20 Dec 2026 |
| Last run 19 December passed | measured | run 50500214904 | 19 Dec 2026 |
| Nothing tested on a board; no sensor read by the device | not run (caveat) | hub `main.c` header (stubs); caption `2026-12-19_7.4-poll` "Not verified" | 20 Dec 2026 |
| Board still being routed, not for ordering | measured (status) | `projects/plant-monitor/v2/sensor-pcb/ORDER-CHECKLIST.md` and jlcpcb README; order status kept out of public text | 20 Dec 2026 |
| Future features | planned (no claim) | this pack; not in code | — |
| "Sixteen screens" | measured (mock) | `projects/plant-monitor/app/screenshots/2026-12-14/` | 14 Dec 2026 |

Checked on main with `git merge-base --is-ancestor`: 865d467 and 935e3bb are on main. Re-check on approval day.

---

_Poppy (PR & Social) · drafts only · nothing published_
