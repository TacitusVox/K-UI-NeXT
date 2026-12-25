#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec: stage_check.c compiled in R_TREE with the CD music reader's stage switches for
# these files (pd 1.07 round 3's recipe: TOY_EXIT_RULE_FORMS, TOY_HEAP_V201, TOY_EARLY_SDK, TOY_PD107,
# TOY_PD107_RAM_END and the restarts), plus KUI_NATIVE_ZERO_TAIL when ZT=1 (the prototype's recipe flag).
# usage: [ZT=1] build_stage_check.sh R_TREE OUT_BINARY
set -e
E=$(cd "$(dirname "$0")" && pwd); RT=$(readlink -f "$1"); OUT=$(readlink -f "$2")
RDEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_HEAP_RESTART=1 -DKUI_NATIVE_DRIVER_RESTART=1"
[ "${ZT:-0}" = 1 ] && RDEF="$RDEF -DKUI_NATIVE_ZERO_TAIL=1"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_stage_placement.c"
W=$(mktemp -d "$RT/tests/.stage-check-XXXXXX"); trap 'rm -rf "$W"' EXIT
cp "$E/stage_check.c" "$W/stage_check.c"
cd "$RT"
cc -std=c11 -O1 -g -w -fno-pie -no-pie $RDEF -I include -I . "$W/stage_check.c" $SRC src/core/hash.c src/core/data.c -o "$OUT"
echo "R tree $(git rev-parse --short=12 HEAD 2>/dev/null) [$RDEF]" >&2
