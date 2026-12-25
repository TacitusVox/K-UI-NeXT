#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Group E exit study: builds the harnesses from a K-UI tree with today's K-UI launch-check switches (the R3 merge's
# step 0 line, ../cdda-r3-merge/outputs/step0-merged.log). Three exit harnesses: `gx_exits` (the tree as it is),
# `gx_exits_noviva` (without R3's Viva start, KUI_NATIVE_VIVA_START and _ALLOWED), `gx_exits_proto` (the study's
# prototype rule, instrument.py --proto); and `gx_record` from the plain sources. Host only.
# usage: build.sh KUI_TREE OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=$(readlink -f "$1"); O=$(readlink -f "$2"); mkdir -p "$O"
DEF="$(sed -n 's/^switches: //p' "$H/../cdda-r3-merge/outputs/step0-merged.log")"
NOVIVA="${DEF/-DKUI_NATIVE_VIVA_START=1 -DKUI_NATIVE_VIVA_START_ALLOWED=1/}"
python3 -I "$H/instrument.py" "$TREE" "$O/inst"
python3 -I "$H/instrument.py" "$TREE" "$O/proto" --proto
OTHER="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/native_scan_index.c src/core/hash.c src/core/data.c"
cd "$TREE"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/gx_exits.c" $OTHER "$O/inst/src/core/vmu_native_exit.c" "$O/inst/src/core/vmu_native_patch.c" -o "$O/gx_exits"
cc -std=c11 -O1 -g -w $NOVIVA -I include -I src/core "$H/gx_exits.c" $OTHER "$O/inst/src/core/vmu_native_exit.c" "$O/inst/src/core/vmu_native_patch.c" -o "$O/gx_exits_noviva"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/gx_exits.c" $OTHER "$O/proto/src/core/vmu_native_exit.c" "$O/proto/src/core/vmu_native_patch.c" -o "$O/gx_exits_proto"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/gx_record.c" $OTHER src/core/vmu_native_exit.c src/core/vmu_native_patch.c -o "$O/gx_record"
echo "built from $TREE ($(git -C "$TREE" rev-parse HEAD), changes $(git -C "$TREE" status --porcelain --untracked-files=no | wc -l)); switches: $DEF"
