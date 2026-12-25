#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# count_exits from a source tree with K-UI's own switches per file (LINES: build.sh's lines.txt). EXTRA: the prototype's switch.
# usage: build_count.sh TREE_WITH_THE_FOUR_FILES REPO LINES OUT EXTRA
set -e
T=$1;R=$2;L=$3;O=$4;X=$5;H=$(cd "$(dirname "$0")" && pwd);mkdir -p "$O"
sw() { grep -E " -c src/core/$1\.c " "$L" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
objs=""
for s in vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit \
    vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index;do
  f=$R/src/core/$s.c;[ -f "$T/src/core/$s.c" ] && f=$T/src/core/$s.c
  cc -std=c11 -O2 -w $(sw $s) $X -I "$T/include" -I "$R/include" -I "$R/src/core" -c "$f" -o "$O/$s.o";objs="$objs $O/$s.o"
done
cc -std=c11 -O2 -w $(sw vmu_native_resolution_cache) $X -I "$T/include" -I "$R/include" -I "$R/src/core" \
  "$H/count_exits.c" "$R/src/core/vmu_native_stage_placement.c" $objs -o "$O/count_exits"
