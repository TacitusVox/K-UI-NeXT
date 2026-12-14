#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec 3.3: ztform.c built in PROTO_TREE (the prototype, KUI_NATIVE_ZERO_TAIL) and run on
# each named program with its prefix (the pool's begin less the load: the four rows, and for comparison Dave Mirra
# and V8 Second Battle, which are not in round 1).
# usage: B2_CORPUS=... ztform.sh PROTO_TREE ID:PREFIX...
set -e
E=$(cd "$(dirname "$0")" && pwd); PT=$(readlink -f "$1"); shift
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
(cd "$PT" && cc -std=c11 -O1 -w -DKUI_NATIVE_ZERO_TAIL=1 -I include "$E/ztform.c" src/core/vmu_native_program.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c src/core/data.c -o "$W/ztform")
echo "tree $(git -C "$PT" rev-parse HEAD)"
for a in "$@"; do
    id=${a%%:*}; p=${a##*:}
    path=$(python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();print(*[c[i]['path'] for i in sorted(c) if i.split('-')[0]==sys.argv[2]])" "$E/../cdda-b2-study-2026-12-05" "$id")
    echo "$(basename "$(dirname "$path")")"
    "$W/ztform" "$path" "$p" || true
done
