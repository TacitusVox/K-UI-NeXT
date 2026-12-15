#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up, check 1 (docs/kui-launch-prep-speed-spec.md 9.1, 9.2, 9.3): kspeed_route.c on the
# 426 (or the given IDs), read in place, compiled in TREE with K-UI's games_retail.o switches (the S3 spec's s23_run.sh
# DEF with S2's and round 2b's switches) plus EXTRA_DEF (for example -DKUI_NATIVE_SCAN_INDEX=1, the shadow
# -DKUI_NATIVE_SCAN_INDEX_SHADOW=1, mutations -DKUI_NATIVE_SCAN_INDEX_TEST=1 with SCAN_MUTATION=n), with the actual
# CD music reader 713ffc33dbcf's published word and lease (MODULE). VMU=1: the Virtual VMU On form. Four processes.
# usage: B2_CORPUS=... [VMU=1] [EXTRA_DEF=...] [MODULE=...] kspeed_route.sh TREE OUT.jsonl [ID...]
set -e
TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2"); shift 2
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$TREE" rev-parse --show-toplevel); EV=$R/docs/evidence
MODULE=${MODULE:-$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui}
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
cp "$H/kspeed_route.c" "$W/kspeed_route.c"
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
[ -f src/core/native_scan_index.c ] && SRC="$SRC src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1 ${EXTRA_DEF:-}"
WRAP=; case "$DEF" in *-DKUI_NATIVE_SCAN_INDEX=1*) WRAP=-Wl,--wrap=kui_native_scan_index_detach;; esac
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $WRAP $DEF -I include -I "$W" -I tests \
  "$W/kspeed_route.c" $SRC src/core/hash.c src/core/data.c -o "$W/route"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if not want or c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
split -n r/4 -d "$W/paths.tsv" "$W/part."
for k in 0 1 2 3; do
  ASAN_OPTIONS=detect_leaks=0 "$W/route" "$MODULE" < "$W/part.0$k" > "$W/out.$k" 2> "$W/err.$k" &
done
wait
python3 -I -c "
import json,sys
rows=[json.loads(l) for k in range(4) for l in open(sys.argv[1]+'/out.%d'%k)]
order=[l.split('\t')[0] for l in open(sys.argv[1]+'/paths.tsv')]
rows.sort(key=lambda r:order.index(r['id']))
open(sys.argv[2],'w').write(''.join(json.dumps(r,separators=(',',':'))+'\n' for r in rows))" "$W" "$OUT"
cat "$W"/err.* | grep -v '^scan-shadow-site' | sort | uniq -c | sort -rn | head -20 >&2 || true
echo "tree $TREE; rows $(wc -l < "$OUT"); vmu ${VMU:-0}; switches: $DEF" >&2
