#!/usr/bin/env bash
# Byte check of the deployed edge function against the repo source (no hand-copying).
#
# STATUS: SELFTEST ONLY. Only `selftest` and the `compare` logic it exercises are tested (no network, no token). `fetch` is
# UNVERIFIED: the endpoint it calls (GET https://api.supabase.com/v1/projects/<ref>/functions/<slug>/body) was never called and
# is not confirmed to exist or to return the bundle. The ESZIP is not extracted, so `compare` cannot run on a real deployed
# bundle yet. Do not treat this script as proof that the deployed function equals the repo until both are done and verified.
#
#   ingest-bytecheck.sh fetch   <out_dir>
#       Download the deployed bundle of function "ingest" (read-only GET,
#       token from SUPABASE_ACCESS_TOKEN, never printed). Writes <out_dir>/ingest.eszip
#       and prints its sha256 and size. UNVERIFIED endpoint (see STATUS). NOT YET DONE: extracting the ESZIP into files.
#       That needs an ESZIP reader (npm @deno/eszip), which was not installable in the
#       Lead's session, so the compare step below cannot run on a real bundle yet.
#
#   ingest-bytecheck.sh compare <deployed_dir> [repo_functions_dir]
#       Compare every file under <deployed_dir> with the same relative path under
#       the repo's supabase/functions/ (default). cmp per file, sha256 in the report.
#       Files only in the repo are listed as "not in bundle" (type-only modules are
#       dropped by the bundler and are not a difference). Exit 1 on any byte difference.
#
#   ingest-bytecheck.sh selftest
#       Builds a fixture from the repo files, expects IDENTICAL, then a one-byte
#       change, expects DIFFERENT. Needs no network and no token.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_FN_DEFAULT="$HERE/../supabase/functions"
PROJECT_REF="${PROJECT_REF:-lrlyzbzrvkehjvjcxgpc}"   # nilwerk-cloud
SLUG="${SLUG:-ingest}"

cmd_fetch() {
  local out="${1:?usage: fetch <out_dir>}"
  : "${SUPABASE_ACCESS_TOKEN:?SUPABASE_ACCESS_TOKEN is not set in this environment}"
  mkdir -p "$out"
  local url="https://api.supabase.com/v1/projects/$PROJECT_REF/functions/$SLUG/body"
  local http
  http=$(curl -sS -o "$out/$SLUG.eszip" -w '%{http_code}' \
        -H "Authorization: Bearer $SUPABASE_ACCESS_TOKEN" "$url")
  if [ "$http" != "200" ]; then
    echo "fetch failed: HTTP $http for $SLUG on $PROJECT_REF" >&2
    rm -f "$out/$SLUG.eszip"; exit 2
  fi
  echo "bundle: $out/$SLUG.eszip"
  echo "sha256: $(sha256sum "$out/$SLUG.eszip" | cut -d' ' -f1)"
  echo "bytes:  $(stat -c %s "$out/$SLUG.eszip")"
  echo "next:   extract to <deployed_dir>, then run: compare <deployed_dir>"
}

cmd_compare() {
  local dep="${1:?usage: compare <deployed_dir> [repo_functions_dir]}"
  local repo="${2:-$REPO_FN_DEFAULT}"
  [ -d "$dep" ] || { echo "no such dir: $dep" >&2; exit 2; }
  [ -d "$repo" ] || { echo "no such repo dir: $repo" >&2; exit 2; }
  local diffs=0 same=0 only_dep=0
  echo "path                                  result"
  while IFS= read -r rel; do
    rel="${rel#./}"
    if [ ! -f "$repo/$rel" ]; then
      echo "$rel  NOT IN REPO"; only_dep=$((only_dep+1)); diffs=$((diffs+1)); continue
    fi
    if cmp -s "$dep/$rel" "$repo/$rel"; then
      echo "$rel  IDENTICAL $(sha256sum "$dep/$rel" | cut -c1-12)"; same=$((same+1))
    else
      echo "$rel  DIFFERENT (deployed $(sha256sum "$dep/$rel" | cut -c1-12) vs repo $(sha256sum "$repo/$rel" | cut -c1-12))"
      diffs=$((diffs+1))
    fi
  done < <(cd "$dep" && find . -type f | sort)
  # Repo-side files the bundle does not hold: informational only.
  local bundled; bundled="$(cd "$dep" && find . -type f | sort)"
  if [ -d "$repo/ingest" ]; then
    while IFS= read -r rel; do
      rel="${rel#./}"
      grep -qx "./$rel" <<<"$bundled" || grep -qx "$rel" <<<"$bundled" || \
        echo "$rel  not in bundle (type-only or off the import path; not a difference)"
    done < <(cd "$repo" && find ingest _shared -type f 2>/dev/null | sort)
  fi
  echo "---"
  echo "identical: $same   different/not-in-repo: $diffs"
  [ "$diffs" -eq 0 ] && echo "VERDICT: IDENTICAL" || { echo "VERDICT: DIFFERENT"; exit 1; }
}

cmd_selftest() {
  local tmp; tmp="$(mktemp -d)"
  trap 'rm -rf "$tmp"' RETURN
  mkdir -p "$tmp/dep"
  cp -r "$REPO_FN_DEFAULT/ingest" "$tmp/dep/"
  cp -r "$REPO_FN_DEFAULT/_shared" "$tmp/dep/" 2>/dev/null || true
  # The fixture is a full copy of the repo's ingest/ and _shared/ trees (nothing is dropped), so case 1 must report IDENTICAL.
  echo "== case 1: deployed copy equals repo"
  if ( cmd_compare "$tmp/dep" ) >"$tmp/out1"; then echo "PASS: identical as expected"; else cat "$tmp/out1"; echo "FAIL"; return 1; fi
  echo "== case 2: one byte changed"
  printf ' ' >>"$tmp/dep/ingest/index.ts"
  if ( cmd_compare "$tmp/dep" ) >"$tmp/out2"; then cat "$tmp/out2"; echo "FAIL: change not detected"; return 1; fi
  grep -q 'ingest/index.ts  DIFFERENT' "$tmp/out2" && echo "PASS: change detected and exit 1"
  echo "selftest OK"
}

case "${1:-}" in
  fetch)    shift; cmd_fetch "$@" ;;
  compare)  shift; cmd_compare "$@" ;;
  selftest) cmd_selftest ;;
  *) sed -n '2,27p' "${BASH_SOURCE[0]}"; exit 2 ;;
esac
