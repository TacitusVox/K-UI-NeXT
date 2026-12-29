#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# ../cdda-unknown-sound-driver-study/ggx_record.sh on the repository's own files instead of the study's trial copies.
# Guilty Gear X's launch record by K-UI's own code, there with trial copies of the four files that the build changes, and the
# reader's bind on the game's own memory. usage: ggx_record.sh TREE PROGRAM OUT [RAM16M [INSTALL16M]]   (the two files are
# ram.bin and ram_install.bin of startup_model.sh)
# Then the reader's gate on the controller library's lock (lock_gate.c), without and with Cleopatra Fortune's switch.
# Last comes the repository's own test of B1's homes on this record: the reader's plan of what it must protect refuses a
# home that holds one of those places.
set -e
T=$(readlink -f "$1");P=$(readlink -f "$2");O=$(mkdir -p "$3" && readlink -f "$3");R="${4:+$(readlink -f "$4")} ${5:+$(readlink -f "$5")}";H=$(cd "$(dirname "$0")/../cdda-unknown-sound-driver-study" && pwd);cd "$T"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
# (Cleopatra Fortune's controller driver came after d6d839b8.)
if [ -e src/core/vmu_native_discovery_pd202.c ];then SRC="$SRC vmu_native_discovery_pd202";fi
if [ ! -s "$O/lines.txt" ];then ( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_layout vmu_native_heap vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$O/lines.txt" 2>/dev/null;fi
sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
mkdir -p "$O/trial/include"; cp src/core/vmu_native_layout.c "$O/trial/layout.c"; cp src/core/vmu_native_runtime.c "$O/trial/runtime.c"; cp src/core/vmu_native_resolution_cache.c "$O/trial/cache.c"; : > "$O/trial/row.h"
OBJ=""
for s in $SRC;do cc -std=c11 -O1 -w $(sw $s) -I include -c src/core/$s.c -o "$O/$s.o";OBJ="$OBJ $O/$s.o";done
cc -std=c11 -O1 -w $(sw vmu_native_layout) -I "$O/trial/include" -I include -I src/core -c "$O/trial/layout.c" -o "$O/layout.o"
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I "$O/trial/include" -I include -I src/core -c "$O/trial/runtime.c" -o "$O/runtime.o"
cc -std=c11 -O1 -w $(sw vmu_native_heap) -include "$O/trial/row.h" -I include -c src/core/vmu_native_heap.c -o "$O/heap.o"
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I "$O/trial/include" -I "$O/trial" -I include -I src/core "$H/ggx_record.c" \
  src/core/vmu_native_stage_placement.c src/core/native_sdk_sci_route.c "$O/layout.o" "$O/runtime.o" "$O/heap.o" $OBJ -o "$O/ggx_record"
"$O/ggx_record" "$P" $R
# (the record is K-UI's, built with K-UI's switches; the gate is the reader's, built with the reader's)
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I "$O/trial/include" -I "$O/trial" -I include -I src/core -c "$O/trial/cache.c" -o "$O/cache.o"
gate() { cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_VMU_NATIVE_READONLY_PROBE=1 \
  -DKUI_VMU_NATIVE_CACHED_CODE=1 -UKUI_NATIVE_PD202 $1 -I "$O/trial/include" -I "$O/trial" -I include -I src/core -I src "$H/lock_gate.c" \
  "$O/cache.o" "$O/layout.o" "$O/runtime.o" "$O/heap.o" $OBJ -o "$O/lock_gate"; "$O/lock_gate" "$P"; }
gate
if [ -e src/core/vmu_native_discovery_pd202.c ];then gate -DKUI_NATIVE_PD202=1 || true;fi
cc -std=c11 -O1 -w -DB1_BUILD=1 $(sw vmu_native_resolution_cache) -I "$O/trial/include" -I "$O/trial" -I include -I src/core \
  tests/test_vmu_native_b1_arena_route.c src/core/vmu_native_lifetime.c src/core/vmu_native_stage_placement.c \
  "$O/cache.o" "$O/layout.o" "$O/runtime.o" "$O/heap.o" $OBJ -o "$O/arena_route"
echo "the repository's test of B1's homes (tests/test_vmu_native_b1_arena_route.c) on this program:"
"$O/arena_route" build "$P" "$O/record.bin"
"$O/arena_route" replay "$P" "$O/record.bin"
