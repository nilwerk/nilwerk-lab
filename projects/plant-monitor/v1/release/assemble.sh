#!/usr/bin/env bash
# Assemble the v1 release files into a folder, from the repo plus the built firmware and APK.
# Usage: assemble.sh <tag> <firmware-build-dir> <apk-file> <out-dir>
# Used by .github/workflows/release.yml; also runnable on a PC. No secrets are read or written.
set -euo pipefail
tag="${1:?tag}"; fw="${2:?firmware build dir}"; apk="${3:?apk}"; out="${4:?out dir}"
P="projects/plant-monitor"
[ -f "$P/v1/release/README.md" ] || { echo "run from the repo root"; exit 1; }
rm -rf "$out"; mkdir -p "$out" "$out/.w"
out="$(cd "$out" && pwd)"
w="$out/.w"

# firmware: exactly the flash files named in flasher_args.json (no sdkconfig, no logs), plus the pairing tool
mkdir -p "$w/fw/tools"
test -s "$fw/flasher_args.json"
for f in $(jq -r '.flash_files[]' "$fw/flasher_args.json"); do
  case "$f" in /*|*..*) echo "unsafe path in flasher_args.json: $f"; exit 1;; esac
  test -s "$fw/$f"
  cp "$fw/$f" "$w/fw/$(basename "$f")"
done
cp "$fw/flasher_args.json" "$w/fw/"
cp "$P/firmware/tools/nw_sec2_gen.py" "$w/fw/tools/"

# case
mkdir -p "$w/case"
cp "$P"/enclosure/v1_demo_compact/enclosure_v1_demo_{base,lid}.{3mf,stl,step} "$w/case/"
cp "$P/enclosure/v1_demo_compact/enclosure_v1_demo_assembly_with_reference_parts.step" "$w/case/"

# wiring
mkdir -p "$w/wiring"
cp "$P"/v1/{WIRING.md,wiring-diagram.svg,wiring-diagram.png,perfboard-layout.svg,perfboard-layout.png} "$w/wiring/"

# images
mkdir -p "$w/images/app-designs" "$w/images/app-icon" "$w/images/case" "$w/images/wiring" "$w/images/unit" "$w/images/pcb-v2-preview"
cp "$P"/app/wireframes/*.png "$w/images/app-designs/"
cp "$P"/app/assets/{icon-1024,splash-light-1284x2778,splash-dark-1284x2778}.png "$w/images/app-icon/"
cp "$P"/enclosure/v1_demo_compact/renders/*.png "$w/images/case/"
cp "$P"/v1/{wiring-diagram.png,perfboard-layout.png} "$w/images/wiring/"
cp "$P"/v1/evidence/2026-12-01/0[123]-*.jpg "$w/images/unit/"
cp "$P/mechanical/jlc_prep/out/board-top-view.png" "$w/images/pcb-v2-preview/"
echo "v2 PCB preview only. v1 is a perfboard. Do not order this board." > "$w/images/pcb-v2-preview/README.txt"

# zips (fixed order, so the same inputs give the same listing)
( cd "$w/fw" && zip -qr "$out/plant-monitor-$tag-firmware.zip" . )
( cd "$w/case" && zip -qr "$out/plant-monitor-$tag-case.zip" . )
( cd "$w/wiring" && zip -qr "$out/plant-monitor-$tag-wiring.zip" . )
( cd "$w/images" && zip -qr "$out/plant-monitor-$tag-images.zip" . )
cp "$apk" "$out/plant-monitor-$tag.apk"
sed "s/{{TAG}}/$tag/g" "$P/v1/release/README.md" > "$out/README.md"
rm -rf "$w"
( cd "$out" && sha256sum -- * > SHA256SUMS )
ls -l "$out"
