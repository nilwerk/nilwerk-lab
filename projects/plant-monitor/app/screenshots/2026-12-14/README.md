# App screenshots, 14 Dec 2026

Every image: **app screenshot, demo data**. Captured from the Expo web mock builds on `main` (`EXPO_PUBLIC_MOCK_AUTH=1`, plus `EXPO_PUBLIC_MOCK_PREMIUM=1` for the premium images). Viewport 390 x 844 at deviceScaleFactor 2 (780 x 1688 px). The in-app "MOCK: test values..." banner is visible on every image.

**web preview, not run on a phone.** No device or BLE test was done.

Capture script: `e2e/capture-screenshots.js` (run from `projects/plant-monitor/app`: `node e2e/capture-screenshots.js`; it runs `npx expo export --platform web` for the free and the premium mock build, then drives both with Playwright/Chromium).

App source state: the app code under `projects/plant-monitor/app` is identical on this branch and on `main` at `e5aa10e` (checked with `git diff c64c9e74 origin/main -- projects/plant-monitor/app`: empty). The images were captured on 14 Dec from that code (last app commit before capture: `110dbb4`).

Content check (15 Dec, every image opened): demo data only (Basil, Cactus, Fern, Orchid, Rubber tree; fake sensor `NW-d4e5f6`; fake networks HomeNet-2G, Neighbour_5G). No tokens, keys, addresses or personal names. The only e-mail address is the public team contact `nilwerk.team@gmail.com` that the app itself prints on the welcome screen (image 01). All files are under 200 KB.

| File | Screen | Route (tap path) | Data |
|---|---|---|---|
| 01-onboarding-welcome.png | Welcome (onboarding) | start, `/` | web preview / demo data |
| 02-plant-list.png | Plant list | Plants tab, after sign-up | web preview / demo data |
| 03-plant-detail-7-day-chart.png | Plant detail: latest reading and 7-day hourly chart | Plant list -> Basil | web preview / demo data |
| 04-plant-detail-hourly-table.png | Plant detail: hourly readings table (7 days) | Basil, scrolled | web preview / demo data |
| 05-care-tips-free-locked.png | Care tips, free account (Premium gate) | Basil -> Care tips | web preview / demo data |
| 06-setup-find-sensor.png | Device setup, step 1 of 5 on screen: find sensor | Profile -> Add a sensor -> Find my sensor | web preview / demo data (fake BLE, no Bluetooth) |
| 07-setup-connect-code.png | Device setup, step 1 of 5 on screen: sensor code | after finding the sensor | web preview / demo data (fake label) |
| 08-setup-wifi.png | Device setup, step 2 of 5 on screen: Wi-Fi | after connecting | web preview / demo data (fake networks) |
| 09-setup-name-sensor.png | Device setup, step 3 of 5 on screen: name the sensor | after Wi-Fi | web preview / demo data |
| 10-setup-photo.png | Device setup, step 4 of 5 on screen: plant photo | after naming | web preview / demo data |
| 11-setup-plant-details.png | Device setup, step 5 of 5 on screen: plant details | after photo (skipped) | web preview / demo data |
| 12-setup-done.png | Device setup, final screen: done | Save plant | web preview / demo data (fake save, nothing stored) |
| 13-premium-dashboard-30-day.png | Premium dashboard, 30-day daily chart | Profile -> Premium dashboard (premium account) | web preview / demo data |
| 14-premium-dashboard-90-day.png | Premium dashboard, 90-day daily chart | same, 90 days selected | web preview / demo data |
| 15-care-tips-premium.png | Care tips, premium account, error state | Basil -> Care tips | web preview / demo data; shows "Could not load" because the tips client is not wired in the mock build |
| 16-connect-ai-premium.png | Connect your AI, premium account, error state | Profile -> Connect your AI | web preview / demo data; shows "Could not load your keys" because the key service is not wired in the mock build |

Not in this set:
- Populated Care tips and Connect-your-AI screens: the mock build has no tips or key data, so these show their error states. Needs the live backend (not deployed).
- Free-account Premium dashboard and Connect-your-AI screens: Profile hides both entries for free accounts by design (FR-P04), so they are not reachable to capture.
- Real phone, real sensor, real Bluetooth setup: not run here.
