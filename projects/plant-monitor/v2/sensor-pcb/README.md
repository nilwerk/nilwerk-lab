# V2 sensor PCB (Plant Buddy, CH571F) - design source

- **Source:** Google Drive `hardware/` folder (id 1IaCxc8YdUrFPsPaHCe524cy_J4vJHNGL): `kicad/`, `pcb/release/`, `fab/`, `pcb/` and `plant_buddy.pretty/`. Copied 2026-12-05, read-only from Drive.
- **This is the Variant H reference design**, approved as the base (A-194) with the PCBA route (A-197, no dev board).
- **Status: the design is not yet fixed.** Only the three fixes below were made on top of the released files.
- **Fix 1, NTC TH1:** NCP15XH103F03RC (LCSC C77131) is "Not For New Designs" at DigiKey and "End of Life" at Mouser. Replaced by Murata NCU15XH103F6SRC (10k, B3380, +/-1%), LCSC C333993. Divider unchanged.
- **A-213 (10 Dec):** FD2 moved from (14, 4.5) to (25.5, 77.5), out of the antenna keep-out. Not KiCad-verified: DRC pending.
- **A-212 (10 Dec):** C1 changed from CL10A226MQ8NRNC (discontinued at DigiKey) to TDK C1608X5R0J226M080AC, LCSC C2167532. Files: bom.csv, bom_jlcpcb.csv, netlist_intent.json, schematic and PCB fields. CPL unchanged (same position and 0603 footprint).
- **Fix 2, fiducials:** footprint `FD-001` (`plant_buddy.pretty/FD-001.kicad_mod`, 1.0 mm copper, 2.0 mm mask opening). Three instances FD1, FD2, FD3 on the PCB, excluded from BOM and CPL. **Panel: not built yet** (see PR 7.2).
- **Fix 3, SW1:** exact orderable code `HX 3x4x2-2P-1.6N` (LCSC C49234124, printed on the datasheet cover). LCSC stock 159,280 on 2026-12-05.
- **Not imported (by choice):** Gerber zip and layers, freerouting logs and `.ses`, `plant_buddy.net.xml`, `build_pcb.py`, `drc_run.py`, `sync_fields.py`, STEP, PDFs, PNG renders.
- `erc.rpt` and `drc.json` are the 2026-12-01 release reports and do not cover the three fixes. Re-run needed.

## DRC fixes (PR 7.2, not yet verified by KiCad)

- **Rules:** `plant_buddy.kicad_pro` sets minimum track width and minimum clearance to **0.15 mm** (was KiCad default 0.20 mm). Source: JLCPCB 1-2 layer standard capability, 0.127 mm trace width and spacing (`skills/vendor/jlcpcb/SKILL.md`), plus 0.023 mm margin. Board edge clearance stays 0.50 mm.
- **Real faults fixed:** fiducial FD2 moved off the IFA radiator leg (25.5, 2.5) to (14, 4.5); fiducial FD3 moved off the GND pour (25, 30) to (14, 76.5). Two signal nudges of 0.01 mm: ANT track at U1.21 (VINTA pad gap) and the SOIL_ADC track at U1.24 (LIGHT_ADC pad gap).
- **Board edge:** GND_F and GND_B fill clipped to 0.52 mm inside the outline, and slivers under 0.2 mm removed. This is a hand clip of the stored fill, not a KiCad refill. Run Edit > Fill All Zones in KiCad 10 and save before the Gerber export.
- **Antenna clearance (CI job 145770197949):** two `[clearance]` errors, /ANT track at (21.46 to 22.40, 10.29) against zone GND_F, actual 0.1905 and 0.1949 mm vs 0.2000 mm. Fix: the stored GND_F fill on F.Cu is clipped locally around the four /ANT F.Cu segments to a 0.21 mm gap (0.15 mm half-width + 0.21 mm). Removed copper is about 0.02 mm² in total. The zone outline, the zone clearance (0.2 mm), the rule clearance and the antenna track are unchanged. Not a KiCad refill: Edit > Fill All Zones should give the same result or better.
- **BOM and CPL:** no part added, removed or rotated. Fiducials are excluded from both.
- **Not run:** DRC and ERC were not run locally (no kicad-cli here). The CI run is the verdict.
