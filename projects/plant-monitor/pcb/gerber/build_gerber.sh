#!/bin/bash
# JLCPCB export step 1 of 3 (build_gerber.sh -> package_jlc.py -> verify_gerber.py), run by CI job `pcb`
# (.github/workflows/ci.yml, image kicad/kicad:9.0) and runnable on any host with kicad-cli 9.0.x.
# Writes the board and panel exports, the panel board, CPL, schematic PDF and BOM, and the DRC reports.
# Usage (absolute paths):  build_gerber.sh <pcb-dir> <out-dir> <work-dir>
#   <pcb-dir>   projects/plant-monitor/pcb (plant-monitor.kicad_pcb, .kicad_sch, jlcpcb/panel.py)
#   <out-dir>   artifact root: panel/, cpl.csv, schematic.pdf, bom.csv, reports/
#   <work-dir>  raw Gerber/drill folders for package_jlc.py (work/raw/board, work/raw/panel); not uploaded
# A missing board is a hard error here (exit 1). CI job `pcb` skips the three steps that call this script
# (export, zips, verify) when plant-monitor.kicad_pcb is absent, so this exit only fires for a direct call.
# The board's DRC gate at error level is in ci.yml (job pcb); this script gates the panel at error level.
# Nothing is uploaded or ordered.
set -euo pipefail
[ $# -eq 3 ] || { echo "usage: build_gerber.sh <pcb-dir> <out-dir> <work-dir>" >&2; exit 2; }
for p in "$1" "$2" "$3"; do case "$p" in /*) ;; *) echo "::error::paths must be absolute: $p" >&2; exit 2;; esac; done
HERE=$(cd "$(dirname "$0")" && pwd)
PCB=$1; OUT=$2; WORK=$3
BOARD="$PCB/plant-monitor.kicad_pcb"
PANEL="$OUT/panel/plant-monitor-panel.kicad_pcb"
LAYERS=F.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,Edge.Cuts
[ -f "$BOARD" ] || { echo "::error::no $BOARD" >&2; exit 1; }
kicad-cli version
mkdir -p "$OUT/panel" "$OUT/reports" "$WORK/raw/board" "$WORK/raw/panel"

# Panel board: copies the board N times from jlcpcb/panel.py (also copies the .kicad_pro, so DRC rules match).
python3 -I "$HERE/make_panel.py" "$BOARD" "$PCB/jlcpcb" "$PANEL"

# Board: warnings count (report only; the error gate is in ci.yml), then the fab exports.
kicad-cli pcb drc --severity-all -o "$OUT/reports/drc-board-all.rpt" "$BOARD" || true
kicad-cli pcb export gerbers -o "$WORK/raw/board/" --layers "$LAYERS" "$BOARD"
kicad-cli pcb export drill -o "$WORK/raw/board/" --excellon-separate-th --generate-map --map-format gerberx2 --generate-report "$BOARD"
kicad-cli pcb export pos --format csv --units mm -o "$OUT/cpl.csv" "$BOARD"
# STEP of the board (kept from the earlier CI export, not in the JLCPCB zips). A failure is a warning, not a gate.
kicad-cli pcb export step -o "$OUT/board.step" "$BOARD" || echo "::warning::STEP export failed (not a gate; the JLCPCB zips do not need it)"

# Panel: DRC at error level (gate, exit on violation), warnings report, then the same exports.
kicad-cli pcb drc --severity-error --exit-code-violations -o "$OUT/reports/drc-panel-error.rpt" "$PANEL" || { cat "$OUT/reports/drc-panel-error.rpt"; exit 1; }
kicad-cli pcb drc --severity-all -o "$OUT/reports/drc-panel-all.rpt" "$PANEL" || true
kicad-cli pcb export gerbers -o "$WORK/raw/panel/" --layers "$LAYERS" "$PANEL"
kicad-cli pcb export drill -o "$WORK/raw/panel/" --excellon-separate-th --generate-map --map-format gerberx2 --generate-report "$PANEL"

# Schematic PDF and BOM for the same artifact.
SCH=$(ls "$PCB"/*.kicad_sch | head -1)
kicad-cli sch export pdf -o "$OUT/schematic.pdf" "$SCH"
kicad-cli sch export bom -o "$OUT/bom.csv" "$SCH"

# NOT-FOR-ORDER marker. Written on every run for now: the README open items are not closed (routing, panel
# breakaway tabs, silkscreen, placeholder E1 footprint). Only a later PR that closes them may remove this line.
UNCONN=$(grep -oE 'Found [0-9]+ unconnected' "$OUT/reports/drc-board-all.rpt" | grep -oE '[0-9]+' || echo "?")
cat > "$OUT/NOT-FOR-ORDER.txt" <<NOTE
NOT FOR ORDER. Do not upload these zips to JLCPCB or any fab.
Built by CI from an unrouted board: $UNCONN unconnected items at all severities (DRC error level is clean).
Open before any order: routing, panel breakaway tabs, silkscreen, placeholder E1 footprint. See projects/plant-monitor/pcb/gerber/README.md.
NOTE
ls -la "$OUT" "$OUT/panel" "$OUT/reports"
