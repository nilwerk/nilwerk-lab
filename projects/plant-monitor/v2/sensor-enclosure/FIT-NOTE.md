# V2 sensor enclosure: fit note (7.6)

**Status: design only.** No print files, nothing printed or uploaded. Owner: Yara (3D Product Designer), 2026-12-05.
**Board basis:** `agent/pcb/7.2-fix` @ 54ed1a8 (PR #304), Variant H with the three PCB README fixes. The DRC/ERC reports are stale, so every number can move after a re-run.

Labels: `[file]` = sourced from the named file (`K` = `projects/plant-monitor/v2/sensor-pcb/`). `[Sprout]` = Drive reference `case/README.md` or `case/fit_report.json`, a PLA design on an Ultimaker, reference only. `[proposed]` = our choice, not yet measured. `UNVERIFIED` = not in any file here.

## 1. Board outline
- Body 28.0 x 34.0 mm (x 0–28, y 0–34). Stalk 10.0 mm wide (x 9–19) from y 34 to 74, tip at (14, 80). Overall 28 x 80 mm. `[K/plant_buddy.kicad_pcb, Edge.Cuts]`
- Corners R3 at the base, R2 at the top shoulders. Board thickness 1.6 mm. `[K/plant_buddy.kicad_pcb]`

## 2. Mounting holes
- **None.** No mounting hole or NPTH in `K/plant_buddy.kicad_pcb` (grep checked). `[file]`
- Retention `[proposed]`: two M2 screws into case bosses beside the board, plus a 0.8 mm front ledge and back rim (the Sprout method). Adding holes to the PCB is a board change, so it is an Emil decision.

## 3. Components that drive the case
| Ref | x, y (mm) | Side | Size / note | Source |
|---|---|---|---|---|
| U1 CH571F | 19.5, 11.5 | top | WQFN 4x4 | K |
| SW1 button | 14.0, 27.5 | top | body 4.0 x 3.0 | K-MOD |
| U2 ALS-PT19 | 6.0, 9.0 | top | 1.7 x 0.8 | K-MOD |
| D2 / D3 LEDs | 8, 19 / 20, 19 | top | 0603 | K |
| TH1 NTC | 14.0, 46.0 | top, in stalk | 0402 | K |
| E1 soil electrode | pad x 10.5–17.5, y 50–74 | top | 7 x 24, no mask opening | K-MOD |
| BT1 CR2032 holder | 14.0, 22.5 | **back** | courtyard 20.9 x 9.0; cell Ø20 | K-MOD |
| AE1 IFA antenna | keep-out x 7–26, y 0.9–7.5 | top | courtyard | K-MOD |
| TP1–TP10 pads | x 12.73 / 15.27, y 36.5–46.66 | **back**, stalk | Ø1.0, 2.54 pitch; TIO, TCK, RST, USB_DP, USB_DM, BTN, UART_TX/RX | K + netlist_intent.json |
| FD1–FD3 | (2.5, 2.5), (25.5, 2.5), (25, 30) | top | fiducials, panel only | K |

- Component heights: **UNVERIFIED**, not in the repo. The 27 3D-model references in the PCB file were not read.
- Switch actuator 2.0 mm high `[Sprout fit_report]`, to be checked against the datasheet.

## 4. Sizes
- Board clearance 0.3 mm per side `[proposed]`, inside the 0.2–0.4 mm sliding-fit range `[team/standards/3d-manufacturing.md §3]`.
- Wall 3.0 mm `[owner target]`. Floor 1.2 mm `[team/roles/mechanical.md]`.
- Body cavity 28.6 x 34.6 mm `[proposed]`. Outer body with 3 mm walls 34.6 x 40.6 mm `[proposed]`.
- Battery side: cell Ø20 x 3.2 mm (nominal CR2032, `[proposed]`) plus clip and holder heights `UNVERIFIED`.
- Component side: depth set by the tallest top part, `UNVERIFIED`.
- Antenna: cell edge at y 12.5 clears the keep-out top at y 7.5 by 5.0 mm `[computed from K]`.

## 5. Features
- Light window: Ø3.2 through the front wall over U2 (6, 9), 33° view `[Sprout]`, `[proposed]` for V2.
- Button: cap opening about 4.4 x 3.4 mm (switch + 0.2 mm per side) `[proposed]`. The Sprout cap (9.7 x 5.6) is for a different switch.
- LED windows: Ø2.2 over D2/D3 with light tubes `[Sprout]`, `[proposed]`.
- Stake exit: slot 10.6 mm wide (stalk 10.0 + 0.3) at the case end `[proposed]`. Soil line and case-end y are open (Q1).
- NTC: vent above TH1 (14, 46), air path to vents `[proposed]`.
- USB: **none** on the V2 PCBA (no connector in `bom.csv`). Programming uses TP pads on the back, inside the stalk. Access `[proposed]`: a back-cover window over x 11–17, y 35–48.
- Battery: back cover on 2 x M2 heat-set inserts `[proposed, standard §6]`. CR2032 is not rechargeable, so the charge-safety rules do not apply, but say so in the guide.

## 6. Print (P1S, 0.4 mm, PETG only)
- Black, grey or white PETG; no supports; walls ≥ 1.2 mm; clearances 0.2–0.4 mm `[standard §2–3]`.
- Print a fit coupon (board corner, boss, insert) before the full case `[proposed]`.

## 7. Open questions
- **Emil:** (Q1) Stake end: does the case cover the stalk to y ≈ 48 (TH1 and TP pads inside) or stop at y 34 (they sit outside, need conformal coat)? (Q2) PCB has no holes: bosses and ledges, or add holes? (Q3) Max top height and battery holder height from datasheets.
- **Owner:** (Q4) Is 3 mm a hard wall target or a stiffness goal? (Q5) Production programming: pogo fixture on the TP pads, or BLE-only updates? (Q6) Balcony use needs UV resistance: is ASA required (Needs-Arsany item, not decided here)?
