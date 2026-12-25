#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S2/S3 specs, step 0: s23_route.c on the 426 (or the given IDs), read in place, compiled in TREE with K-UI's
# games_retail.o switches as A1's check 4 (round 1b's route_run.sh DEF, rounds 2's, 1b's and 3's switches) plus
# EXTRA_DEF, with the actual reader 75805fbde542's published word and lease.
# usage: B2_CORPUS=... [EXTRA_DEF=...] [PRELOAD=dir] [DUMP=dir] s23_run.sh TREE OUT.jsonl [ID...]
set -e
TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2"); shift 2
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel); EV=$R/docs/evidence
MODULE=$EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
python3 -I "$H/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
cp "$H/s23_route.c" "$W/s23_route.c"
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I "$W" -I tests \
  "$W/s23_route.c" $SRC src/core/hash.c src/core/data.c -o "$W/route"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if not want or c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
[ -n "${DUMP:-}" ] && mkdir -p "$DUMP"
ASAN_OPTIONS=detect_leaks=0 "$W/route" "$MODULE" < "$W/paths.tsv" > "$OUT"
echo "tree $TREE; rows $(wc -l < "$OUT"); switches: $DEF" >&2
