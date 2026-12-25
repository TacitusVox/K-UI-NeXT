#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds this study's host harnesses from a checkout's own sources, each core file with the KUI_ switches that K-UI's own
# make line gives it. usage: build.sh TREE OUT PATHS.tsv
set -e
T=$(readlink -f "$1");O=$(mkdir -p "$2" && readlink -f "$2");H=$(cd "$(dirname "$0")" && pwd);cd "$T"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$O/lines.txt" 2>/dev/null
sw() { grep -E " -c src/core/$1\.c " "$O/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
for s in $SRC;do [ -n "$(sw $s)" ] || [ $s = hash ] || [ $s = data ] || echo "note: no KUI_ switches for $s" >&2
  cc -std=c11 -O1 -w $(sw $s) -I include -c src/core/$s.c -o "$O/$s.o";done
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -c src/core/vmu_native_resolution_cache.c -o "$O/vmu_native_resolution_cache.o"
OBJ=$(for s in $SRC vmu_native_resolution_cache;do echo "$O/$s.o";done);NOLAY=$(echo "$OBJ" | grep -v vmu_native_layout)
python3 -I "$H/layout_trace.py" src/core/vmu_native_layout.c > "$O/layout_traced.c"
cc -std=c11 -O1 -w $(sw vmu_native_layout) -I include -I "$O" -I src/core "$H/layout_steps.c" $NOLAY -o "$O/layout_steps"
# admit: K-UI's own launch proof; admit_trial: the same with the study's trial layout rules and exit rows
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/admit.c" $(echo "$OBJ" | grep -v resolution_cache) -o "$O/admit"
python3 -I "$H/layout_rules.py" src/core/vmu_native_layout.c "$O/layout_trial.c"
cc -std=c11 -O1 -w $(sw vmu_native_layout) -I include -I src/core -c "$O/layout_trial.c" -o "$O/layout_trial.o"
python3 -I "$H/exit_rules.py" src/core/vmu_native_exit.c "$O/exit_trial.c"
cc -std=c11 -O1 -w $(sw vmu_native_exit) -I include -I src/core -c "$O/exit_trial.c" -o "$O/exit_trial.o"
TRIAL="$O/layout_trial.o $O/exit_trial.o $(echo "$NOLAY" | grep -v -e resolution_cache -e native_exit)"
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/admit.c" $TRIAL -o "$O/admit_trial"
# records: the whole launch record with the trial rules and a placeholder arena row
python3 -I "$H/rows.py" "$3" > "$O/rows.h"
cc -std=c11 -O1 -w $(sw vmu_native_heap) -include "$O/rows.h" -I include -c src/core/vmu_native_heap.c -o "$O/heap_rows.o"
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/records.c" src/core/vmu_native_stage_placement.c "$O/heap_rows.o" $(echo "$TRIAL" | grep -v native_heap) -o "$O/records"
# replay: the same source with K-UI's own layout and exit code, for records' WIRE_IN mode
cc -std=c11 -O1 -w $(sw vmu_native_resolution_cache) -I include -I src/core "$H/records.c" src/core/vmu_native_stage_placement.c "$O/heap_rows.o" $(echo "$OBJ" | grep -v -e resolution_cache -e native_heap) -o "$O/replay"
# exit_steps: which step of the exit proof refuses
python3 -I "$H/exit_trace.py" src/core/vmu_native_exit.c "$O/exit_traced.c"
cc -std=c11 -O1 -w $(sw vmu_native_exit) -I include -I "$O" -I src/core "$H/exit_steps.c" $(echo "$OBJ" | grep -v vmu_native_exit) -o "$O/exit_steps"
