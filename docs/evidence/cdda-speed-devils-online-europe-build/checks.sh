#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Speed Devils Online (Europe) on a PC: K-UI's whole launch check with this disc's reader, the reader's own start
# checks on the record that check makes, and the game's own memory allocator beside the reader's block.
# usage: SDO=<folder with the disc's IP.BIN, 1ST_READ.BIN and SDO.BIN> checks.sh READER.kui WORK   (WORK: a new scratch folder)
set -e
E=$(cd "$(dirname "$0")" && pwd);T=$(cd "$E/../../.." && pwd);M=$(readlink -f "$1");mkdir -p "$2";W=$(readlink -f "$2")
F=$(readlink -f "${SDO:?}");D=$T/docs/evidence;R=$E/results;mkdir -p "$R";cd "$T"
CORE="vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 vmu_native_discovery_pd202 hash data native_scan_index"
( source .deps/kos/environ.sh >/dev/null 2>&1
  make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o $(for s in $CORE;do echo build/dc/src/core/$s.o;done) ) 2>/dev/null > "$W/kui.log"
# 1. K-UI's launch check, first and repeat launch
sed "s|^SRC=\"\$SRC |&src/core/vmu_native_discovery_pd202.c |" "$D/cdda-a1-direct-start/route_paths.sh" > "$W/route_paths.sh"
printf 'SDO-LAUNCHER\t%s\nSDO-GAME\t%s\n' "$F/1ST_READ.BIN" "$F/SDO.BIN" > "$W/paths.tsv"
REPO_TREE=$T KUI_MASK=0x37ff bash "$W/route_paths.sh" "$T" "$W/kui.log" "$M" "$R/route.jsonl" "$W/paths.tsv"
# 2. the reader's own start checks on that record
X=$(grep -E " -c src/apps/games_retail\.c " "$W/kui.log" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v -e ZERO_TAIL_MARKS -e CDDA_MANIFEST | tr '\n' ' ')
cc -std=c11 -O1 -w $X -I include "$D/cdda-speed-devils-online-study/trial_record.c" $(for s in $CORE;do echo src/core/$s.c;done) -o "$W/record"
Y=$(for d in EXIT_RULE_FORMS HEAP_V201 EARLY_SDK PD107 PD107_RAM_END HEAP_RESTART DRIVER_RESTART ZERO_TAIL HEAP_RESTART_CALL EARLY_P2_FORM2 EARLY_P2_FORM3 LATE_ROUTE DISC_CHECK_PASS EXIT_J R3_ROWS;do echo -DKUI_NATIVE_$d=1;done)
cc -std=c11 -O1 -w -fno-pie -no-pie $Y -I include -I . "$D/cdda-f1-later-round-1-spec/stage_check.c" \
  $(for s in $CORE vmu_native_stage_placement;do [ $s = native_scan_index ] || echo src/core/$s.c;done) -o "$W/stage_check"
{ "$W/record" "$F/SDO.BIN" 37ff "$W/rec"
  for end in 8CED6388 8CEE0000;do "$W/stage_check" "$F/SDO.BIN" "$W/rec" 8C00F300 $end;done; } > "$R/stage-check.txt"
# 3. the game's allocator, the block as the disc has it and as the reader makes it
python3 -I "$E/allocator_run.py" "$F/SDO.BIN" > "$R/allocator-run.txt"
# 4. the reader's memory-fit code on the disc's own files
cc -std=c11 -O1 -w -DKUI_NATIVE_SDO_FIT=1 -I include "$E/fit_real.c" src/core/hash.c src/core/data.c -o "$W/fit"
"$W/fit" "$F/IP.BIN" "$F/SDO.BIN" > "$R/memory-row.txt"
echo done
