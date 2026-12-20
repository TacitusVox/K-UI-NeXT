#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# real_route_prod.sh (docs/evidence/cdda-cl-batch2-failure), with the program list given as a file of
# "id<TAB>path" lines in place of corpus ids, so a game program behind a launcher can be checked.
# usage: REPO_TREE=... KUI_MASK=0x37ff route_paths.sh TREE MAKELOG MODULE OUT.jsonl PATHS.tsv
set -e
TREE=$(readlink -f "$1"); ML=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); OUT=$(readlink -f "$4"); PATHS=$(readlink -f "$5")
EV=${REPO_TREE:?}/docs/evidence; K=$EV/kui-launch-prep-speed; H=$EV/cdda-cl-batch2-failure
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
python3 -I "$H/make_real_route.py" "$K/kspeed_route.c" "${KUI_MASK:?}" "$W/route.c"
flags() { grep -E " $1( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID -e CDDA_MANIFEST | tr '\n' ' '; }
source <(grep -E '^SRC=' "$K/kspeed_route.sh")
SRC="$SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c"
cd "$TREE"
objs=""
for f in $SRC; do
  o="$W/$(basename "$f" .c).o"; F=$(flags "$f"); test -n "$F" || { echo "no flags for $f"; exit 5; }
  cc -std=c11 -O1 -g -w -fno-pie -c $F -I include "$f" -o "$o"; objs="$objs $o"
done
RF=$(flags src/apps/games_retail.c | tr " " "\n" | grep -v KUI_SMASH_LAUNCH_TIMING | tr "\n" " ")
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach -Wl,--wrap=kui_vmu_native_resolution_cache_build_heap \
  $RF -I include -I "$W" -I tests "$W/route.c" "$H7_WRAP" $objs -o "$W/route"
ASAN_OPTIONS=detect_leaks=0 "$W/route" "$MODULE" < "$PATHS" > "$OUT"
