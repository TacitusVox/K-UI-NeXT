#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# C-L batch 2 failure diagnosis: K-UI's SDK check (games_native_cache.inc through the fixture, as step 0)
# for the listed programs, read in place, with the REAL reader file's payload as the package K-UI reads
# (make_real_route.py), compiled with step 0's switch set (step0r.sh / step0run.sh at b83e285f).
# usage: B2_CORPUS=... REPO_TREE=... KUI_MASK=0x37ff FORM3_DEF=... real_route.sh TREE MODULE OUT.jsonl ID...
set -e
TREE=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); OUT=$(readlink -f "$3"); shift 3
H=$(cd "$(dirname "$0")" && pwd); EV=${REPO_TREE:?}/docs/evidence; K=$EV/kui-launch-prep-speed
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
python3 -I "$H/make_real_route.py" "$K/kspeed_route.c" "${KUI_MASK:?}" "$W/route.c"
EXTRA_DEF="-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1 -DKUI_NATIVE_ENTRY_ROOT=1 ${FORM3_DEF}"
source <(grep -E '^(SRC|DEF)=' "$K/kspeed_route.sh")
( cd "$TREE" && cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach \
    $DEF -I include -I "$W" -I tests "$W/route.c" $SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c -o "$W/route" )
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
ASAN_OPTIONS=detect_leaks=0 "$W/route" "$MODULE" < "$W/paths.tsv" > "$OUT"
