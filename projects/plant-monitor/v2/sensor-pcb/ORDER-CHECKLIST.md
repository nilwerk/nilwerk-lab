# V2 sensor PCBA: order checklist (7.5 order package, no order placed)

Owner: Emil (PCB Designer). Updated 2026-12-06 (sandbox run, Berlin 23:12). Nothing is ordered, carted or paid. Ordering stays with Arsany (A-206: focus on the PCBA, delay accepted).

Traceability: A-206 is the Needs Arsany sheet row (not in `team/reports/2026-12-05.md`). Report IDs in `team/reports/2026-12-05.md` cited here: A-198, A-201, A-202. FR/NFR: none cited. This order package closes no FR/NFR ID; NFR-09 (BOM at 1k pcs, `projects/plant-monitor/tests/acceptance-matrix.md`) stays open until the 1k-pcs pricing is done.

## Files (this folder)
- Board: `plant_buddy.kicad_pcb` (KiCad 10 file, version 20260206). Schematic: `plant_buddy.kicad_sch`.
- BOM: `bom_jlcpcb.csv` (21 LCSC lines, 28 placed parts). CPL: `cpl_jlcpcb.csv` (28 rows, Bottom: BT1 only).
- Gerber and drill: NOT generated here (see item 2). Stored `drc.json` and `erc.rpt` are from 1 Dec and are stale.
- Assembly side: two-sided, BT1 battery holder on the bottom (A-201). Two-sided needs the JLCPCB Standard PCBA tier. Source for the tier claims: `skills/vendor/jlcpcb/SKILL.md`, "Economic vs Standard Assembly" table (Economic: top only; Standard: top + bottom). JLCPCB's own site was NOT checked: tier and fee claims are **unverified** until the order form shows them. Cost sources disagree (open item 8).

## A-198 change list (checked against main)
| Item | State | Evidence |
|---|---|---|
| NTC TH1 to active 10k B3380 | DONE (PR #318 merge) | TH1 = NCU15XH103F6SRC (C333993). DigiKey: Active, 49k in stock (6 Dec). Replaces EOL C77131. |
| Fiducials FD1-FD3 | DONE, one position open | FD-001 excluded from BOM and CPL. FD2 at (14, 4.5) is inside the antenna keep-out (item 3). |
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
| C1 CL10A226MQ8NRNC (C59461) | DigiKey "Discontinued at DigiKey", 0; Mouser KR 78k | RISK: replace before order |
| C2,C4 CL05A225MQ5NSNC (C12530) | DigiKey 0 (61 wk); Mouser 0 (364 d) | RISK: no distributor stock |
| C3,C5,C9 CL05B104KO5NNNC (C1525) | DigiKey 0 (61 wk); Mouser order-only; element14 KR 758k | RISK: check LCSC |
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
| 3 | FD2 inside antenna keep-out | OPEN | Location: `plant_buddy.kicad_pcb:13596` (`antenna_keepout`, x -1..29, y -1..6.6); FD2 at (14, 4.5) is inside it. RF decision: move FD2 (board change, announce to Lead) or accept. Not moved here. |
| 4 | Stock: C1, C2/C4, C3/C5/C9 at distributors; NOT VERIFIED lines | OPEN | Replace C1 with a live-stock equivalent (same 0603 footprint, voltage and dielectric checked) before order, or confirm LCSC stock. Check LCSC live on order day. |
| 5 | SW1 height vs enclosure | OPEN | Datasheet or calipers on a received switch. Enclosure v3 fit depends on it (A-202 context). |
| 6 | Bottom fiducials for the two-sided build | OPEN | Not checked. Add if JLCPCB requires them on the bottom. |
| 7 | CPL origin convention (carried from the 5 Dec list) | OPEN | Y = 80 mm minus PCB Y and rotation match the board file (checks above). Origin convention and JLCPCB rotation table NOT confirmed. Confirm in the JLCPCB preview. |
| 8 | Cost sources disagree on Standard (carried from the 5 Dec list) | OPEN | `skills/vendor/jlcpcb/SKILL.md`: $3 per extended part for both tiers. `projects/plant-monitor/hardware/bom/bom-draft.md` (read 7 Nov, not re-read): 1.53 USD per unique part for Standard. Two-sided surcharge NOT verified. Cart quote is the final word. |
| 9 | BT1 C2902340 basic or extended status (carried from the 5 Dec list) | NOT VERIFIED | No source in the repo for basic/extended status. No distributor match (see BOM table). Check on LCSC on order day. |

## Order steps for Arsany (no step is done by the team)
1. Decide item 4 (C1 replacement, or accept the LCSC stock risk).
2. Run items 1 and 2 (KiCad 10 or CI). Check that the Gerber zip, drill and CPL match this folder.
3. Upload the Gerber zip to JLCPCB. Choose: 2 layers, PCBA, Standard tier (two-sided), panel by JLCPCB, assembly side both.
4. Upload `bom_jlcpcb.csv` and `cpl_jlcpcb.csv`. Check every part in JLCPCB's preview (rotation, polarity, pin 1 on U1, SW1, Y1, BT1). Fix any rotation there, not in the files.
5. Accept the quote and pay. Only Arsany does this.
