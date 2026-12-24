#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# real_route.sh, with each object built with the switches the K-UI build gave it (its make log), in
# place of step 0's one switch set for every file: route.c (the fixture with games_native_cache.inc)
# takes games_retail.o's switches; each SDK-check source takes its own object's.
# usage: B2_CORPUS=... REPO_TREE=... KUI_MASK=0x37ff real_route_prod.sh TREE MAKELOG MODULE OUT.jsonl ID...
set -e
TREE=$(readlink -f "$1"); ML=$(readlink -f "$2"); MODULE=$(readlink -f "$3"); OUT=$(readlink -f "$4"); shift 4
H=$(cd "$(dirname "$0")" && pwd); EV=${REPO_TREE:?}/docs/evidence; K=$EV/kui-launch-prep-speed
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
# Launch timing is not linked here, as in step 0.
RF=$(flags src/apps/games_retail.c | tr " " "\n" | grep -v KUI_SMASH_LAUNCH_TIMING | tr "\n" " ")
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach \
  $RF -I include -I "$W" -I tests "$W/route.c" $objs -o "$W/route"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
ASAN_OPTIONS=detect_leaks=0 "$W/route" "$MODULE" < "$W/paths.tsv" > "$OUT"
