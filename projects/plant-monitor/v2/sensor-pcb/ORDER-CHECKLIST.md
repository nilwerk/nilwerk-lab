# V2 sensor PCBA: order checklist (no order placed)

Owner: Emil (PCB Designer). Status as of 2026-12-05 on main (PR #318 merged). Nothing is ordered, carted or paid.

Done already: DRC/ERC gate. CI job "V2 sensor board ERC and DRC (errors only)" is success on 780c47e (PR #318). The local `drc.json` and `erc.rpt` are from 2026-12-01 and stale.
Note: the stored reports are stale (1 Dec). The current DRC/ERC result is the CI run for the head SHA, not those files. Do not cite the stored files as a result.

| # | Item | Status | Reason / next step |
|---|------|--------|--------------------|
| 1 | Refill both ground zones (GND_F, GND_B) in KiCad 10: Edit > Fill All Zones, save | OPEN | KiCad is needed and the team has none here (no kicad-cli). The current fill is a hand clip (0.52 mm edge, local antenna clip), not a KiCad refill. Must run before the Gerber export. |
| 2 | Gerber export and CPL check in KiCad (fab check, CPL origin convention) | NOT RUN | Needs KiCad and item 1. CPL Y = 80 mm minus PCB Y for 7 parts checked; origin convention not confirmed. |
| 3 | RF check of fiducial FD2 in the antenna keep-out | OPEN | FD2 is at (14, 4.5) (copper 1.0 mm), inside AE1 keep-out x 7-26, y 0.9-7.5. Owner or RF engineer to decide: move FD2 (a board change, announce to Lead) or accept. Not moved here. |
| 4 | Assembly side: two-sided as designed | OPEN | Owner decision for Arsany (`SIDE-OPTIONS.md`). Files as imported are two-sided (BT1 on Bottom in CPL). Two-sided needs Standard PCBA. Cost sources disagree; BT1 basic/extended unverified. Bottom fiducials not checked. |
| 5 | Stock and lifecycle check on order day (stock_check, LCSC) | OPEN | Snapshot of 2026-12-05 in `stock_snapshot.csv`: all 19 LCSC lines show stock (lowest: BAT54WS C17702994, 3,250). Live check NOT RUN: no order day set and no live query made, so status is unverified. Lifecycle (active/NRND/EOL) not checked for any part. Key parts: SW1 C49234124 (159,280), TH1 C333993 (26,780), U1 C2856288 (1,969). |
| 6 | SW1 height vs enclosure clearance | OPEN | From Yara. `sensor-enclosure/FIT-NOTE.md` lists component heights as UNVERIFIED. SW1 height not in the repo; 2.0 mm actuator is from a Sprout reference only. Needs the datasheet height before the fit check. |

## Before order day (any order needs Arsany's approval)
- Items 1, 2 and 3 close the layout. Item 2 needs item 1.
- Items 4 and 6 are open decisions. Order day does not depend on a calendar date alone (playbook rule 2).
- Item 5 is re-run on order day with live stock and lifecycle; mark any unreachable host `unverified`.
