# V2 sensor PCB (Plant Buddy, CH571F) - design source

- **Source:** Google Drive `hardware/` folder (id 1IaCxc8YdUrFPsPaHCe524cy_J4vJHNGL): `kicad/`, `pcb/release/`, `fab/`, `pcb/` and `plant_buddy.pretty/`. Copied 2026-12-05, read-only from Drive.
- **This is the Variant H reference design**, approved as the base (A-194) with the PCBA route (A-197, no dev board).
- **Status: the design is not yet fixed.** Only the three fixes below were made on top of the released files.
- **Fix 1, NTC TH1:** NCP15XH103F03RC (LCSC C77131) is "Not For New Designs" at DigiKey and "End of Life" at Mouser. Replaced by Murata NCU15XH103F6SRC (10k, B3380, +/-1%), LCSC C333993. Divider unchanged.
- **Fix 2, fiducials:** footprint `FD-001` (`plant_buddy.pretty/FD-001.kicad_mod`, 1.0 mm copper, 2.0 mm mask opening). Three instances FD1, FD2, FD3 on the PCB, excluded from BOM and CPL. **Panel: not built yet** (see PR 7.2).
- **Fix 3, SW1:** exact orderable code `HX 3x4x2-2P-1.6N` (LCSC C49234124, printed on the datasheet cover). LCSC stock 159,280 on 2026-12-05.
- **Not imported (by choice):** Gerber zip and layers, freerouting logs and `.ses`, `plant_buddy.net.xml`, `build_pcb.py`, `drc_run.py`, `sync_fields.py`, STEP, PDFs, PNG renders.
- `erc.rpt` and `drc.json` are the 2026-12-01 release reports and do not cover the three fixes. Re-run needed.
- ERC/DRC re-run for the current design: 2026-12-05, CI job "V2 sensor board ERC and DRC (errors only)" on branch `agent/devops/7.2-erc-run` (Kai).
