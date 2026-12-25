#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds b1_records from the checkout's own sources, each core file with the switches K-UI's own make line gives it.
# usage: build.sh TREE OUT ROWS_HEADER
set -e
T=$(readlink -f "$1");O=$(mkdir -p "$2" && readlink -f "$2");W=$(readlink -f "$3");H=$(cd "$(dirname "$0")" && pwd);cd "$T"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$O/lines.txt" 2>/dev/null
sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
objs=""
for s in $SRC;do
  x="";[ $s = vmu_native_heap ] && x="-include $W"
  cc -std=c11 -O1 -w $(sw $s) $x -I include -c src/core/$s.c -o "$O/$s.o" & objs="$objs $O/$s.o"
done;wait
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/b1_records.c" src/core/vmu_native_stage_placement.c $objs -o "$O/b1_records"
