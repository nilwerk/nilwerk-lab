# JLCPCB package: V2 sensor PCBA

**For JLCPCB upload after Arsany's order approval.** Nothing in this folder is ordered, carted or paid. Ordering stays with Arsany.

## Status (15 Dec 2026)

A-235 approved the C2/C4 and C3/C5/C9 parts (BOM unchanged). The Gerber ZIP is built by CI (workflow `pcb-export.yml`, artifact `pcb-export-jlcpcb`), not committed. Order steps: `../ORDER-CHECKLIST.md`.

## Status (14 Dec 2026, sandbox, kept as history)

| File | State |
|---|---|
| Gerber + drill ZIP | **NOT PRODUCED, NOT COMMITTED.** KiCad cannot export in this sandbox (no `kicad-cli`, no `pcbnew`, KiCad 10 not installable here). No substitute was built or committed. Export on a KiCad 10 machine or in CI, after Fill All Zones (ORDER-CHECKLIST item 1). When made, the ZIP and drill files go in this folder, and the ZIP header must read **NOT FOR ORDER until Arsany approves**. |
| BOM | `../bom_jlcpcb.csv`: 21 lines, 28 parts. Regenerated from the board: not possible here, checked instead (see below). |
| CPL | `../cpl_jlcpcb.csv`: 28 rows, Top 27 + Bottom 1 (BT1). Checked against the board, 0 mismatches. |
| ERC / DRC | **NOT RUN.** No KiCad CLI. Stored `../erc.rpt` and `../drc.json` are 1 Dec and stale. Cite the CI job and commit SHA. |
| Renders | `../renders/pcba_render_top.png`, `pcba_render_bottom.png`. Pad and outline render, **render, not a photo**. |

## Upload (once the ZIP exists)

1. **Gerber ZIP:** `plant_buddy_gerber.zip` (not yet made, see above).
2. **Board settings:** 2 layers, 1.6 mm thickness, single board files (panel decided in A-201: JLCPCB panelizes, no KiCad panel built). Confirm the panel in the order form.
3. **PCBA:** LCSC assembly. Assembly side: **both** (BT1 holder on the bottom, A-201). Two-sided needs the Standard tier. This tier claim is from the local vendor skill and is **not checked on JLCPCB's site**: confirm the tier and fee in the order form.
4. **BOM:** upload `../bom_jlcpcb.csv`. **CPL:** upload `../cpl_jlcpcb.csv`.
5. In JLCPCB's preview, check rotation, polarity and pin 1 on U1, SW1, Y1, U2, BT1. Fix rotation in the preview, not in the files. CPL origin and JLCPCB's rotation table are not confirmed (ORDER-CHECKLIST item 7).

## Parts: stock and LCSC status

Not verified, so do not treat these lines as orderable (details in ORDER-CHECKLIST, "Checks run"):
- **Stock at LCSC not read** for C2/C4, C3/C5/C9 (distributors show 0 or no verified stock). `../stock_snapshot.csv` is a 5 Dec snapshot, not live.
- **No distributor match found** for R1-R8 (UNI-ROYAL), D1 (MSKSEMI), D2/D3 (Kento), C7 (FH), BT1 (MYOUNG), SW1 (HX 3x4x2-2P-1.6N), U1 (WCH CH571F), Y1 (YXC). LCSC lists them, the distributors do not.
- **Lifecycle** checked only where a distributor gives a label.
- C1 was replaced in A-212 (TDK C1608X5R0J226M080AC, DigiKey active).

## Check run (14 Dec 2026, `check_bom_cpl.py`, pure Python)

Command: `python3 jlcpcb/check_bom_cpl.py plant_buddy.kicad_pcb bom_jlcpcb.csv cpl_jlcpcb.csv` (from this folder's parent).

- Board: 45 footprints. Placed, not DNP, not excluded, not TP or FD: **28**.
- Excluded: C10 and C11 (DNP, excluded from BOM), E1 SOIL_PROBE and AE1 IFA (exclude_from_BOM, not placed), TP1-TP10, FD1-FD3.
- BOM: 21 lines, 28 designators, quantity sum 28, no duplicates. BOM set = CPL set = placed set (no differences).
- CPL vs board: 28 rows, 0 mismatches in X, Y (80 mm minus PCB Y), rotation and side.
- Not checked: JLCPCB's rotation table and fiducial rules (preview only).
