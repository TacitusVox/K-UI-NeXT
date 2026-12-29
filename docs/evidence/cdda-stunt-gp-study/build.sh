#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds record_proof from a checkout's own sources, each core file with the KUI_ switches K-UI's own make line gives it
# (as ../cdda-b2-seven-games-study/build.sh). With the program it also builds stage_proof, around the record that record_proof
# makes of it. usage: build.sh TREE OUT [PROGRAM]
set -e
T=$(readlink -f "$1");O=$(mkdir -p "$2" && readlink -f "$2");H=$(cd "$(dirname "$0")" && pwd);cd "$T"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
[ -f src/core/vmu_native_discovery_pd202.c ] && SRC="$SRC vmu_native_discovery_pd202" # in the tree since 691b5806
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$O/lines.txt" 2>/dev/null
sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
OBJ=""
for s in $SRC;do cc -std=c11 -O1 -w $(sw $s) -I include -c src/core/$s.c -o "$O/$s.o";OBJ="$OBJ $O/$s.o";done
# the reader's own run-time checks, plain C with no switch of their own in the standard recipe
for s in vmu_native_live vmu_native_runtime vmu_native_stage_placement;do cc -std=c11 -O1 -w -I include -c src/core/$s.c -o "$O/$s.o";OBJ="$OBJ $O/$s.o";done
cc -std=c11 -O1 -Wall -Wextra -Wno-unused-function -Wno-format-truncation $(sw vmu_native_resolution_cache) -I include -I src/core "$H/record_proof.c" $OBJ -o "$O/record_proof"
# stage_proof: the reader's stage and worker sources, which K-UI does not build, with the allocator's switches
for s in vmu_native_heap_budget vmu_native_lifetime;do cc -std=c11 -O1 -w $(sw vmu_native_heap) -I include -c src/core/$s.c -o "$O/$s.o";OBJ="$OBJ $O/$s.o";done
PROBE="-DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_VMU_NATIVE_READONLY_PROBE=1 -DKUI_VMU_NATIVE_CACHED_CODE=1"
cc -std=c11 -O1 -w $PROBE $(sw vmu_native_layout) -I include -I src/loader -c src/loader/vmu_native_sdk_coherence.c -o "$O/coherence.o"
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -c src/core/vmu_native_resolution_cache.c -o "$O/cache.o"
if [ -n "${3:-}" ];then { echo "/* SPDX-License-Identifier: GPL-3.0-only */";"$O/record_proof" --row "$3"; } > "$O/large-row.inc"
  cc -std=c11 -O1 -Wall -Wextra -Wno-unused-function $PROBE $(sw vmu_native_resolution_cache) -I include -I src/loader -I "$O" "$H/stage_proof.c" "$O/cache.o" "$O/coherence.o" $OBJ -o "$O/stage_proof"
fi
