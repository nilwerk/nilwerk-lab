# V2 sensor PCBA: order checklist (no order placed)

Owner: Emil (PCB Designer). Status as of 2026-12-10 (A-212/A-213 PR; base main 7b783b3). Nothing is ordered, carted or paid.

Done already: DRC/ERC gate. CI job "V2 sensor board ERC and DRC (errors only)" is success on 780c47e (PR #318). The local `drc.json` and `erc.rpt` are from 2026-12-01 and stale.
Note: the stored reports are stale (1 Dec). The current DRC/ERC result is the CI run for the head SHA, not those files. Do not cite the stored files as a result.

| # | Item | Status | Reason / next step |
|---|------|--------|--------------------|
| 1 | Refill both ground zones (GND_F, GND_B) in KiCad 10: Edit > Fill All Zones, save | OPEN | KiCad is needed and the team has none here (no kicad-cli). The current fill is a hand clip (0.52 mm edge, local antenna clip), not a KiCad refill. Must run before the Gerber export. |
| 2 | Gerber export and CPL check in KiCad (fab check, CPL origin convention) | NOT RUN | Needs KiCad and item 1. CPL Y = 80 mm minus PCB Y for 7 parts checked; origin convention not confirmed. |
| 3 | RF check of fiducial FD2 in the antenna keep-out | DONE (A-213 option a, owner 10 Dec) | FD2 moved (14, 4.5) -> (2.5, 10), outside antenna_keepout (x -1..29, y -1..6.6). Nothing else moved. CPL does not list fiducials, so CPL unchanged. Open: FD1 at (2.5, 2.5) is also inside antenna_keepout; not in the owner decision, not moved. Owner to decide. |
| 4 | Assembly side: two-sided as designed | OPEN | Owner decision for Arsany (`SIDE-OPTIONS.md`). Files as imported are two-sided (BT1 on Bottom in CPL). Two-sided needs Standard PCBA. Cost sources disagree; BT1 basic/extended unverified. Bottom fiducials not checked. |
| 5 | Stock and lifecycle check on order day (stock_check, LCSC) | OPEN | Snapshot of 2026-12-05 in `stock_snapshot.csv`: all 19 LCSC lines show stock. Live LCSC check NOT RUN from the sandbox (PartsPlan does not cover LCSC): LCSC figures are NOT CHECKED. Live distributor check for C1, C2/C4, C3/C5/C9: see rows 7 and 8 (2026-12-10). Lifecycle for the other parts not checked. |
| 6 | SW1 height vs enclosure clearance | OPEN | From Yara. `sensor-enclosure/FIT-NOTE.md` lists component heights as UNVERIFIED. SW1 height not in the repo; 2.0 mm actuator is from a Sprout reference only. Needs the datasheet height before the fit check. |
| 7 | C1 22 uF 0603 (CL10A226MQ8NRNC, LCSC C59461): discontinued at DigiKey | OPEN (A-212, owner decision) | PartsPlan check_stock 2026-12-10 22:08 UTC. Original: DigiKey stock 0, "Discontinued at DigiKey", lead 61 wk; Mouser KR 71,279 (product scope); element14 KR 0; TME identity unverified. Proposed replacement GRM188R60J226MEA0D (Murata): DigiKey stock 0, lifecycle Active, lead 17 wk; Mouser KR 0 (on order); element14 KR 0; TME 0 (cannot be ordered). No in-stock replacement found: JMK107BJ226MA-TD DigiKey 5,907 but Not For New Designs (Mouser Obsolete), so rejected; Walsin 0603X226M6R3CT DigiKey 0, Mouser KR 124 (196 d); Yageo CC0603MRX5R6BB226 0 at all; AVX 0603ZD226MAT2A 0 at all. Voltage class and package of replacement: NOT VERIFIED (datasheet not opened). LCSC for replacement: NOT CHECKED. |
| 8 | C2/C4 2.2 uF (CL05A225MQ5NSNC) and C3/C5/C9 100 nF (CL05B104KO5NNNC): zero stock at DigiKey | OPEN (A-212, owner decision) | PartsPlan check_stock 2026-12-10 22:09 UTC. CL05A225MQ5NSNC: DigiKey 0 (Active, lead 61 wk, MOQ 10,000 reel), Mouser KR 0 (364 d), element14 KR no match, TME identity unverified. CL05B104KO5NNNC: DigiKey 0 (Active, lead 61 wk), Mouser KR 0 (on order), element14 KR 525,926 STOCKED (KRW, product scope), TME identity unverified. No replacement proposed yet for C2/C4 (no in-stock alternative found in this check). LCSC: NOT CHECKED. |

## Before order day (any order needs Arsany's approval)
- Items 1, 2 and 3 close the layout. Item 2 needs item 1.
- Items 4 and 6 are open decisions. Order day does not depend on a calendar date alone (playbook rule 2).
- Item 5 is re-run on order day with live stock and lifecycle; mark any unreachable host `unverified`.
