#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# N1's reviewed records (docs/cdda-sg2-plasma-study.md 7.3): builds
# tools/native_large_rows.c as docs/evidence/cdda-cl-batch2-failure/real_route_prod.sh
# builds K-UI's launch check (games_retail.o's switches from a K-UI make log, each
# SDK-check source with its own object's) and runs it with reader M's module and
# a direct-tail reader's on
# the original programs, read in place. Every program in the tool's list must be
# given; their order does not matter.
#   tools/native_large_rows.sh MAKELOG M.kui TAIL.kui PROGRAM...          rows to stdout
#   tools/native_large_rows.sh --check MAKELOG M.kui TAIL.kui PROGRAM...  regenerate and
#       compare with src/apps/games_native_large_rows.inc
# TAIL.kui: a CD music reader that publishes the direct tail (KUIXRL01 bit 19), for
# the rows that no reader's edit helps. One file that publishes both words may be
# given for both. The table does not depend on which builds are given.
# KUI_MASK: K-UI's exit rule bits (default 0x37ff, as the combined round's run).
# The report (each program's launches, the pool, the replay) goes to stderr.
set -e
CHECK=0; if [ "$1" = --check ]; then CHECK=1; shift; fi
test $# -ge 4 || { echo "usage: $0 [--check] MAKELOG M.kui TAIL.kui PROGRAM..." >&2; exit 2; }
ML=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); TAIL=$(readlink -f "$3"); shift 3
TREE=$(cd "$(dirname "$0")/.." && pwd)
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I "$TREE/docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py" \
    "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
flags() { grep -E " $1( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID -e CDDA_MANIFEST | tr '\n' ' '; }
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c
 src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c
 src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c
 src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c src/core/native_scan_index.c src/core/hash.c src/core/data.c"
cd "$TREE"
objs=""
for f in $SRC; do
  o="$W/$(basename "$f" .c).o"; F=$(flags "$f"); test -n "$F" || { echo "no flags for $f" >&2; exit 5; }
  cc -std=c11 -O1 -g -w -fno-pie -c $F -I include "$f" -o "$o"; objs="$objs $o"
done
# games_retail.o's switches without launch timing and without N1 itself (the
# program is held whole here, and the rows are this tool's output); the memory
# fit and port-split catalogs with the rows of the programs the reader edits
# (one switch for each program's or reader's rows); the capture hook.
RF=$(flags src/apps/games_retail.c | tr ' ' '\n' | grep -v -e KUI_SMASH_LAUNCH_TIMING -e KUI_NATIVE_LARGE_ROWS | tr '\n' ' ')
test -n "$RF" || { echo "no flags for src/apps/games_retail.c" >&2; exit 5; }
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update \
  $RF -DKUI_NATIVE_SG2=1 -DKUI_NATIVE_PLASMA_E=1 -DKUI_NATIVE_STUNT_GP=1 -DKUI_NATIVE_CACHE_CAPTURE=large_rows_capture -DLARGE_ROWS_RULE_BITS="${KUI_MASK:-0x37ff}u" \
  -I include -I "$W" -I tests tools/native_large_rows.c $objs -o "$W/native_large_rows"
if [ $CHECK = 1 ]; then
  "$W/native_large_rows" "$MODULE" "$TAIL" "$@" > "$W/rows.inc"
  cmp "$W/rows.inc" src/apps/games_native_large_rows.inc && echo "rows: same as src/apps/games_native_large_rows.inc" >&2
else
  "$W/native_large_rows" "$MODULE" "$TAIL" "$@"
fi
