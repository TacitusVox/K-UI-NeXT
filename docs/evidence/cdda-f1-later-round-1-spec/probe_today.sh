#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec 3.1: probe_today.c built in TREE (the base) with K-UI's switches, run on the 14.
# usage: B2_CORPUS=... probe_today.sh TREE
set -e
E=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "$1")
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
SRC="src/core/vmu_native_program.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1"
(cd "$T" && cc -std=c11 -O1 -w $DEF -I include "$E/probe_today.c" $SRC src/core/hash.c src/core/data.c -o "$W/probe")
echo "tree $(git -C "$T" rev-parse HEAD) [$DEF]"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
print('\n'.join(c[i]['path'] for w in want for i in sorted(c) if i.split('-')[0]==w))" "$E/../cdda-b2-study-2026-12-05" \
  1399 1400 1232 1233 1284 1285 206 207 425 1018 1019 1017 1173 1216 > "$W/paths"
xargs -d '\n' "$W/probe" < "$W/paths" | sed "s#^$B2_CORPUS/games/##"
