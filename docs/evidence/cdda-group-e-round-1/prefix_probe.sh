#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, S2's prefix SHA path for the three Re-Volt rows: prefix_probe.c compiled in TREE with
# vmu_native_heap.o's K-UI switches (the zero tail, S2's marks, S3's store, the late route and this round's
# KUI_NATIVE_ENTRY_ROOT), run on the given programs of the 426 (read in place).
# usage: B2_CORPUS=... prefix_probe.sh TREE OUT.jsonl ID...
set -e
TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2"); shift 2
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/native_sdk_sci_family.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_ENTRY_ROOT=1"
cc -std=c11 -O1 -g -w -fno-pie -no-pie $DEF -I include "$H/prefix_probe.c" $SRC src/core/hash.c src/core/data.c -o "$W/probe"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$W/paths.tsv"
: > "$OUT"
while IFS="$(printf '\t')" read -r id path; do "$W/probe" "$id" "$path" >> "$OUT" || true; done < "$W/paths.tsv"
echo "tree $TREE; switches: $DEF" >&2
cat "$OUT"
