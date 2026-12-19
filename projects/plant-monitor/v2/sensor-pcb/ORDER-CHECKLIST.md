# V2 sensor PCBA: order checklist (7.5 order package, no order placed)

Owner: Emil (PCB Designer). Updated 2026-12-16 (A-241: source order, element14 fallback, gate 7.11 order day). Earlier: 2026-12-15 (A-235 approval), 2026-12-06. Nothing is ordered, carted or paid. Ordering stays with Arsany (A-206: focus on the PCBA, delay accepted).

Traceability: A-206 is the Needs Arsany sheet row (not in `team/reports/2026-12-05.md`). Report IDs in `team/reports/2026-12-05.md` cited here: A-198, A-201, A-202. FR/NFR: none cited. This order package closes no FR/NFR ID; NFR-09 (BOM at 1k pcs, `projects/plant-monitor/tests/acceptance-matrix.md`) stays open until the 1k-pcs pricing is done.

## Files (this folder)
- Board: `plant_buddy.kicad_pcb` (KiCad 10 file, version 20260206). Schematic: `plant_buddy.kicad_sch`.
- BOM: `bom_jlcpcb.csv` (21 LCSC lines, 28 placed parts). CPL: `cpl_jlcpcb.csv` (28 rows, Bottom: BT1 only).
- Gerber and drill: NOT generated here (see item 2). Stored `drc.json` and `erc.rpt` are from 1 Dec and are stale.
- Assembly side: two-sided, BT1 battery holder on the bottom (A-201). Two-sided needs the JLCPCB Standard PCBA tier. Source for the tier claims: `skills/vendor/jlcpcb/SKILL.md`, "Economic vs Standard Assembly" table (Economic: top only; Standard: top + bottom). JLCPCB's own site was NOT checked: tier and fee claims are **unverified** until the order form shows them. Cost sources disagree (open item 8).

## A-235 (15 Dec 2026): capacitor parts APPROVED by Arsany
C2/C4 = Yageo CC0402MRX5R5BB225 (LCSC C106860); C3/C5/C9 = Murata GRM155R71C104KA88D (LCSC C71629). `bom_jlcpcb.csv` and `bom.csv` already carry them (since b55798e); no BOM change in this round. Sourcing evidence: `capacitor-sourcing-2026-12-15.md` (PR #368). Source order: see A-241 below. Re-checked 15 Dec: every one of the 21 BOM lines has an LCSC number; BOM = CPL = board (28 parts, 0 mismatches, `jlcpcb/check_bom_cpl.py`). LCSC live stock of C106860 and C71629 is still **unverified** (page shows no figure); the cart shows it on order day. The table rows below for C2/C4 and C3/C5/C9 describe the replaced originals (C12530, C1525), kept as history.

## A-241 (16 Dec 2026): source order, element14 fallback, gate 7.11 order day
Owner answer: "accept all recommendations" (Arsany, 16 Dec). Doc only: no BOM, Gerber or CI change, nothing ordered, bought or sent.
- **Source order** for every BOM line: 1. LCSC (the BOM LCSC number, the only route into the JLCPCB build), 2. element14 for C3/C5/C9 only (GRM155R71C104KA88D), and only when LCSC is out of stock on order day. No element14 fallback for C2/C4 (C106860) or any other line. DigiKey and Mouser are stock and lifecycle checks only (table below): no step in this file buys from them, and a DigiKey or Mouser part does not enter the build.
- **How element14 enters the build (C3/C5/C9 fallback):** the order steps read only `bom_jlcpcb.csv`, which has LCSC C71629. An element14 part is bought separately and reaches the JLCPCB build only as a user-supplied (consigned) part. Whether the JLCPCB order form accepts it for this line is **UNVERIFIED** (the vendor skill describes consigned parts, not this order). Before the order is placed, its MPN must equal GRM155R71C104KA88D and its value must match the BOM line (100 nF, 0402, 16 V, X7R; 3 pcs per board). If the form does not accept it, the fallback does not apply: stop and tell Emil.
- **LCSC stock of C71629: UNVERIFIED.** Not checked in this round (no LCSC lookup run here). Check it on order day in the LCSC cart.
- **Order day for gate 7.11 (A-218):** the gate date is set from the day Arsany places the order. Emil's proposal: order day + about 10 to 16 days. **Lead time UNVERIFIED**: no DigiKey, Mouser, LCSC, element14 or JLCPCB lead time was read. No order day or gate date is set in this file.
- `projects/plant-monitor/V2.md` still says gate 7.11 "Fri 11 Dec". That date is past and is superseded by this rule.

## A-198 change list (checked against main)
| Item | State | Evidence |
|---|---|---|
| NTC TH1 to active 10k B3380 | DONE (PR #318 merge) | TH1 = NCU15XH103F6SRC (C333993). DigiKey: Active, 49k in stock (6 Dec). Replaces EOL C77131. |
| Fiducials FD1-FD3 | DONE, FD2 moved (A-213, 10 Dec) | FD-001 excluded from BOM and CPL. FD2 now (25.5, 77.5), outside the antenna keep-out. FD1 (2.5, 2.5) is also inside the keep-out (item 3). |
| Panel | DECIDED per A-201 | JLCPCB panelization: single-board files, no KiCad panel built. Confirm in the JLCPCB order form. |
| SW1 exact code | BOM code set; buyability NOT VERIFIED | HX 3x4x2-2P-1.6N (C49234124). No distributor listing found under this code (6 Dec). See the BOM table below. |
| Two-sided, battery holder on bottom | DONE per A-201 | BT1 on B.Cu; CPL Bottom, 180 deg. |

## Checks run here (6 Dec 2026, live distributor data via PartsPlan)
- CPL vs board file: all 28 rows match. Y = 80 mm minus PCB Y, X equal, rotation equal to the KiCad value. JLCPCB's own rotation correction table was NOT checked (no JLCPCB access here). Check in the JLCPCB preview.
- BOM vs CPL designators: 28 and 28, same set. Fiducials and test points excluded from both.
- Stock and lifecycle, per exact MPN at DigiKey and Mouser (KR), element14 and TME where listed. LCSC stock is not reachable from here: the LCSC column is the 5 Dec snapshot in `stock_snapshot.csv`, not a live value.

| BOM line (LCSC) | Live result (6 Dec) | Status |
|---|---|---|
| TH1 NCU15XH103F6SRC (C333993) | DigiKey Active, 49k | OK |
| C6,C8 CL05A105KA5NQNC (C52923) | DigiKey Active, 1.5M | OK |
| L1 MLZ1608M220WT000 (C383393) | DigiKey Active 32k; Mouser 23.8k | OK |
| Q1 AO3401A (C15127) | DigiKey Active 414k | OK |
| U2 ALS-PT19-315C/L177/TR8 (C146233) | DigiKey Active 42.5k | OK |
| C1 CL10A226MQ8NRNC (C59461) | Replaced (A-212, 10 Dec). DigiKey "Discontinued at DigiKey", 0; Mouser KR 71,399 (original, still listed) | Replaced by C1608X5R0J226M080AC (LCSC C2167532, TDK) |
| C2,C4 CL05A225MQ5NSNC (C12530) | DigiKey 0 (61 wk, Active); Mouser KR 0 (364 d); element14 KR no match; TME identity unverified. LCSC NOT QUERIED (10 Dec) | RISK: no verified stock |
| C3,C5,C9 CL05B104KO5NNNC (C1525) | DigiKey 0 (61 wk, Active); Mouser KR 0 (order-only); element14 KR 525,926 (stocked, 10 Dec); TME identity unverified. LCSC NOT QUERIED | RISK: LCSC stock UNVERIFIED |
| R1-R8 UNI-ROYAL 0402WGF... (C17168, C25744, C26083, C25741, C25879, C11702) | No UNI-ROYAL listing at DigiKey; Royalohm (same MPN, other brand) at Mouser and TME | NOT VERIFIED: LCSC only |
| D1 BAT54WS MSKSEMI (C17702994) | No MSKSEMI listing; other makers' BAT54WS only | NOT VERIFIED |
| D2,D3 KT-0603R Kento (C2286) | no match at any distributor | NOT VERIFIED |
| C7 0402B102K500NT FH (C1523) | no FH listing; Knowles candidate only | NOT VERIFIED |
| BT1 MY-2032-16 MYOUNG (C2902340) | no match at any distributor | NOT VERIFIED |
| SW1 HX 3x4x2-2P-1.6N (C49234124) | no match at any distributor | NOT VERIFIED |
| U1 CH571F WCH (C2856288) | no match at any distributor | NOT VERIFIED |
| Y1 X201632MOB4SI YXC (C2682773) | no match at any distributor | NOT VERIFIED |

Lifecycle: checked only where a distributor gives a label (Active, or "Discontinued at DigiKey" for C1). Not checked for the rest.

## Open items
| # | Item | Status | Next step |
|---|---|---|---|
| 1 | Refill GND_F and GND_B in KiCad 10 (Edit > Fill All Zones), save | OPEN | Needs KiCad 10. Not possible here: apt offers KiCad 7 only, which cannot open a v10 file. |
| 2 | Gerber, drill and CPL export; ERC and DRC on the saved files | NOT RUN | Needs item 1. Run in CI (job "V2 sensor board ERC and DRC (errors only)") or on a KiCad 10 machine. Cite the CI run and SHA, not the stored reports. |
| 3 | FD2 inside antenna keep-out | MOVED (A-213); DRC pending | FD2 (14, 4.5) to (25.5, 77.5). Keep-out `antenna_keepout` is x -1..29, y -1..6.6. Clearance to nearest copper 8.7 mm (scripted check, not KiCad). FD1 at (2.5, 2.5) is still inside the keep-out: not moved (not in A-213); flag for Lead/RF decision. Announce the board change to Lead. |
| 4 | Stock: C1, C2/C4, C3/C5/C9 at distributors; NOT VERIFIED lines | C1 DONE (A-212); C2/C4 and C3/C5/C9 parts APPROVED (A-235), LCSC stock open | C1: TDK C1608X5R0J226M080AC, DigiKey Active 33,344 (10 Dec, PartsPlan check_stock); rating 6.3 V X5R 0603 from the TDK code, datasheet read pending. C2/C4 and C3/C5/C9: LCSC not queried; check LCSC live on order day. |
| 5 | SW1 height vs enclosure | OPEN | Datasheet or calipers on a received switch. Enclosure v3 fit depends on it (A-202 context). |
| 6 | Bottom fiducials for the two-sided build | OPEN | Not checked. Add if JLCPCB requires them on the bottom. |
| 7 | CPL origin convention (carried from the 5 Dec list) | OPEN | Y = 80 mm minus PCB Y and rotation match the board file (checks above). Origin convention and JLCPCB rotation table NOT confirmed. Confirm in the JLCPCB preview. |
| 8 | Cost sources disagree on Standard (carried from the 5 Dec list) | OPEN | `skills/vendor/jlcpcb/SKILL.md`: $3 per extended part for both tiers. `projects/plant-monitor/hardware/bom/bom-draft.md` (read 7 Nov, not re-read): 1.53 USD per unique part for Standard. Two-sided surcharge NOT verified. Cart quote is the final word. |
| 9 | BT1 C2902340 basic or extended status (carried from the 5 Dec list) | NOT VERIFIED | No source in the repo for basic/extended status. No distributor match (see BOM table). Check on LCSC on order day. |

## Order steps for Arsany (no step is done by the team; Emil orders nothing)
1. Get the Gerber/drill ZIP: open the CI run of the latest head of PR #357 (job "JLCPCB export: ERC, DRC, Gerber ZIP, BOM/CPL check"), download artifact `pcb-export-jlcpcb`, file `jlcpcb/plant-buddy-jlcpcb-gerber.zip`. Order only if that job and "V2 sensor board ERC and DRC" are green. Open item 1 (zone refill in KiCad 10) is not covered by CI: if the zip shows empty GND pours, stop and tell Emil.
2. jlcpcb.com > PCB + PCB Assembly. Upload the ZIP. Settings: 2 layers, 1.6 mm, panel by JLCPCB, **PCB quantity 5** (minimum for assembly per the vendor skill; use more only if you want spares), assembly side **both** (BT1 on the bottom), Standard tier, quantity of assembled boards 5. Tier and fee are unverified until the form shows them.
3. Upload `bom_jlcpcb.csv` and `cpl_jlcpcb.csv`. Confirm the 21 lines match and every line shows stock. Watch C106860 and C71629 (LCSC stock unverified) and the lines marked NOT VERIFIED above. If a line is short, do not substitute: tell Emil. Only exception: the A-241 element14 fallback for C3/C5/C9 when LCSC is out of stock.
4. In the preview, check rotation, polarity and pin 1 on U1, SW1, Y1, U2, BT1. Fix rotation in the preview, not in the files.
5. Pick shipping to Reutlingen (DHL or UPS express; the form shows price and days), review the quote, pay. Only Arsany does this.
6. Send Emil the order day, so the 7.11 gate date can be set (A-218).

## Remaining gaps (15 Dec, honest)
- ERC/DRC and the Gerber export are produced only by CI; stored `erc.rpt`/`drc.json` (1 Dec) are stale. Status cited in PR #357 for the head SHA.
- LCSC stock of C106860 and C71629, and of the NOT VERIFIED lines in the table above: not readable from here, shown only in the cart.
- Zone refill (item 1), SW1 height (5), bottom fiducials (6), CPL origin and rotation table (7), tier fee (8), BT1 basic/extended (9) stay open as listed.
- Order day and lead time for gate 7.11: open until Arsany gives the order day (A-241, lead time UNVERIFIED).
