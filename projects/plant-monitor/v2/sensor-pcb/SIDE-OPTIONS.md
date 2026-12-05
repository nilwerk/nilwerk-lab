# V2 sensor PCBA: side options (owner decision open)

Decision for Arsany: **two-sided** (JLCPCB places holder BT1 on the bottom) or **top-side** (holder hand-soldered). Not chosen here.

As imported on this branch, the files are two-sided: BT1 is on B.Cu in `plant_buddy.kicad_pcb`, and `cpl_jlcpcb.csv` lists it on Bottom, rotation 180.

| | Two-sided (files as imported) | Top-side, holder hand-soldered |
|---|---|---|
| BOM (`bom_jlcpcb.csv`) | BT1 row stays (C2902340, MY-2032-16) | BT1 row removed; holder goes on the hand-solder list |
| CPL (`cpl_jlcpcb.csv`) | BT1 row stays, Bottom, 180 deg | BT1 row removed (BOM and CPL stay one-to-one) |
| Board | BT1 on B.Cu | Holder still on B.Cu: solder from the bottom, or move pads to F.Cu (design change, not made here) |
| Fiducials | FD1-FD3 are on F.Cu only; bottom-side fiducials not checked | Not needed for BT1 |
| Assembly tier | Two-sided needs Standard PCBA (`jlcpcb` skill: Economic = top only) | Economic possible (top only) |

Cost (what the sources say):
- `skills/vendor/jlcpcb/SKILL.md`: extended part fee $3 per unique part; no setup fee for basic parts. Standard listed at $3 per extended part.
- `hardware/bom/bom-draft.md` (read 2026-11-07, not re-read today): Economic 3.07 USD per Extended part, setup 8.18, stencil 1.53; Standard 1.53 per unique part. **The two sources disagree on Standard.**
- Two-sided surcharge: not verified. BT1 basic or extended status: not verified (no source for C2902340).
- Hand-soldering labour and the cell holder outside JLCPCB: not costed.
- Cart quote is the final word for every figure above.

Checks done on both options:
- CPL Y equals 80 mm minus PCB Y for all 7 parts checked (U1, SW1, BT1, TH1, U2, Y1, R1). Confirm the origin convention in the fab check.
- BOM and CPL designator sets match (28 refs in each file, same set).
