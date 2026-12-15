#!/usr/bin/env bash
# Hub tree coverage check (Kai, V2 hub). The idf build only compiles what main/CMakeLists.txt lists, so a green build
# can hide a source that is missing or unlisted (PR #359 merge lost hub_link.c, hub_sync.c, hub_port.h, hub_sync.h and
# the build stayed green because nothing referenced them any more). This check fails when:
#   1. a required hub file is absent (REQUIRED below: add a file here when it becomes part of the hub),
#   2. a src/*.c is not listed in main/CMakeLists.txt or test/CMakeLists.txt,
#   3. a main/*.c is not listed in main/CMakeLists.txt (as "name.c"),
#   4. a header in include/ or main/ is included by no file in the hub tree (orphan),
#   5. a "hub_*.h" include does not resolve to a file in include/ or main/.
# Usage: check-hub-coverage.sh [hub dir]   (default projects/plant-monitor/v2/hub)
set -u
H="${1:-projects/plant-monitor/v2/hub}"
REQUIRED="src/hub_link.c src/hub_sync.c src/hub_forecast.c src/hub_ingest.c src/hub_pairing.c src/hub_poll.c src/hub_reading_json.c src/hub_ui_fsm.c
include/hub_link.h include/hub_sync.h include/hub_port.h include/hub_sensor_id.h"
bad=0
err() { echo "::error::hub coverage: $*"; bad=1; }
for f in $REQUIRED; do [ -f "$H/$f" ] || err "required file missing: $H/$f"; done
for c in "$H"/src/*.c; do
  b=$(basename "$c")
  grep -q "src/$b" "$H/main/CMakeLists.txt" || err "$b is not listed in $H/main/CMakeLists.txt (ESP build)"
  grep -q "src/$b" "$H/test/CMakeLists.txt" || err "$b is not listed in $H/test/CMakeLists.txt (host tests)"
done
for c in "$H"/main/*.c; do
  [ -f "$c" ] || continue
  b=$(basename "$c")
  grep -q "\"$b\"" "$H/main/CMakeLists.txt" || err "$b (main/) is not listed in $H/main/CMakeLists.txt (ESP build)"
done
for h in "$H"/include/*.h "$H"/main/*.h; do
  [ -f "$h" ] || continue
  b=$(basename "$h")
  grep -rqE "#include \"$b\"" "$H/src" "$H/include" "$H/main" "$H/test" --include='*.c' --include='*.h' \
    --exclude="$b" || err "header $b is included by no file in the hub tree"
done
for inc in $(grep -rhoE '#include "hub_[a-z_]+\.h"' "$H/src" "$H/include" "$H/main" "$H/test" | sed 's/.*"\(.*\)"/\1/' | sort -u); do
  [ -f "$H/include/$inc" ] || [ -f "$H/main/$inc" ] || err "#include \"$inc\" has no file in $H/include or $H/main"
done
[ "$bad" -eq 0 ] && echo "hub coverage OK: $(ls "$H"/src/*.c | wc -l) sources, $(ls "$H"/include/*.h "$H"/main/*.h 2>/dev/null | wc -l) headers all listed and used"
exit "$bad"
