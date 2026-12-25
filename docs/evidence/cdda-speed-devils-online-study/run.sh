#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Speed Devils Online study (24 December 2026), host only: K-UI's launch check and the reader's own start checks on
# the US disc's two programs, today and with the proposed layout rule in a scratch copy of the source. It changes no
# file of the checkout, and prints no program bytes. Part 6 is the second reader's (25 December 2026).
# usage: B2_CORPUS=<start-up bundle> LAUNCHER_FILES=<folder with sdo/, lt/, lt3/> KUI_LOG=<K-UI's make log, or the
#        make -n output of README.md> bash run.sh SCRATCH
# SCRATCH is a new folder for each run. The script deletes nothing: its copy of the source (about 40 MB) stays there.
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../.." && pwd); EV=$T/docs/evidence; mkdir -p "$1"; O=$(readlink -f "$1")
G=$(readlink -f "${B2_CORPUS:?}")/games; LF=$(readlink -f "${LAUNCHER_FILES:?}"); ML=$(readlink -f "${KUI_LOG:?}")
READER=$EV/cdda-run-fix/retail-native-cdda-1897440c59f4.kui; R=$H/outputs; mkdir -p "$R"
GAME=$LF/sdo/SDO.BIN; LAUNCHER=$LF/sdo/1ST_READ.BIN
# In the source since 25 December 2026. Two scripts of earlier rounds do not know this file, so their copies get it here.
NEW=vmu_native_discovery_pd202; GATES=$EV/cdda-group-e-round-3/build_gates.sh; ROUTE=$EV/cdda-a1-direct-start/route_paths.sh
if [ -f "$T/src/core/$NEW.c" ]; then
  sed -e "s|^SRC=\"|&src/core/$NEW.c |" -e "s|^H=[^;]*;|H=$EV/cdda-group-e-study;|" "$GATES" > "$O/build_gates.sh"
  sed "s|^SRC=\"\$SRC |&src/core/$NEW.c |" "$ROUTE" > "$O/route_paths.sh"
  GATES=$O/build_gates.sh; ROUTE=$O/route_paths.sh
else NEW=; fi
clean() { sed -e "s#$LF#<launcher files>#g" -e "s#$G#<bundle>#g" -e "s#$O#<scratch>#g" -e "s#$T#<checkout>#g"; }
# 1. the files' facts, the routines, the rule's reach, the memory pool
python3 -I "$H/facts.py" "$LF" "$G" > "$R/facts.txt"
python3 -I "$H/match.py" "$LF" "$G" > "$R/match.txt"
( find "$G" -maxdepth 2 -type f -iname '*.BIN' ! -iname 'IP.BIN' -print0
  find "$LF" -type f -iname '*.BIN' ! -iname 'IP.BIN' -print0 ) | sort -z | xargs -0 python3 -I "$H/rulescan.py" > "$R/rulescan.txt"
python3 -I "$H/census.py" "$GAME" "$G/1221-T17713D-50-SPEED-DEVILS-ONLINE/startup-info.json" "$G/1220-T17702N-SPEED-DEVILS" > "$R/pool-census.txt"
# the accepted sweeps for the reader's low area and for big stack frames, on this one program
cat > "$O/games.json" <<'J'
[{"id":"sdo","title":"SDO.BIN","product":"T17718N","region":"U","version":"V1.002","boot":"SDO.BIN","program_bytes":1523980,"program_sha256":"af48ce1ff6d7c982c5d628bf7e9a81a4ac25e8e4a87001f58102fe8aa7c808d5"}]
J
python3 -I "$EV/low-area-sweep-2026-12-09/scan.py" "$O/games.json" "$LF" "$R/low-area.json" > /dev/null
python3 -I "$EV/cdda-viva-stack-study-2026-12-19/corpus_frames.py" "$LF" "$O/games.json" "$R/stack-frames.txt" > /dev/null
# 2. a copy of the source with the rule
mkdir "$O/trial"; cp -a "$T/src" "$T/include" "$T/tests" "$O/trial/"
( cd "$O/trial" && patch -s -p1 < "$H/trial-rule.diff" )
# 3. each gate on its own, then K-UI's whole launch check with the accepted reader's file, first and repeat launch
X=$(grep -E ' src/apps/games_retail.c( |$)' "$ML" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v -e ZERO_TAIL_MARKS -e CDDA_MANIFEST | tr '\n' ' ')
printf 'SDO-LAUNCHER\t%s\nSDO-GAME\t%s\n' "$LAUNCHER" "$GAME" > "$O/paths.tsv"
for t in today trial; do
  tree=$T; [ $t = trial ] && tree=$O/trial
  EXTRA_DEF="$X" bash "$GATES" "$tree" "$O/gates-$t" > /dev/null
  for f in "$LAUNCHER" "$GAME"; do "$O/gates-$t" "$f" 37ff 47000; done > "$R/gates-$t.jsonl"
  REPO_TREE=$T KUI_MASK=0x37ff bash "$ROUTE" "$tree" "$ML" "$READER" "$R/route-$t.jsonl" "$O/paths.tsv"
done
# 4. the record through the reader's own start checks (the F-1 rounds' stage_check.c, today's reader sources)
SRC="vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
KS=$(for s in $SRC $NEW; do echo src/core/$s.c; done)
( cd "$O/trial" && cc -std=c11 -O1 -g -w $X -I include "$H/trial_record.c" $KS -o "$O/trial_record" )
RDEF=$(for d in EXIT_RULE_FORMS HEAP_V201 EARLY_SDK PD107 PD107_RAM_END HEAP_RESTART DRIVER_RESTART ZERO_TAIL HEAP_RESTART_CALL EARLY_P2_FORM2 EARLY_P2_FORM3 LATE_ROUTE DISC_CHECK_PASS EXIT_J R3_ROWS; do echo -DKUI_NATIVE_$d=1; done)
RS=$(for s in $SRC vmu_native_stage_placement; do [ $s = native_scan_index ] || echo src/core/$s.c; done)
( cd "$T" && cc -std=c11 -O1 -g -w -fno-pie -no-pie $RDEF -I include -I . "$EV/cdda-f1-later-round-1-spec/stage_check.c" $RS -o "$O/stage_check" )
for f in "$(ls "$G"/859-*/1ST_READ.BIN)" "$(ls "$G"/629-*/1ST_READ.BIN)" "$LF/lt/SPACERACE.BIN" "$LAUNCHER" "$GAME"; do
  echo "== $f"; "$O/trial_record" "$f" 37ff "$O/rec"
  for end in 8CED6388 8CEE0000; do "$O/stage_check" "$f" "$O/rec" 8C00F300 $end; done
done | clean > "$R/stage-check.txt"
# 5. what today's reader is built with (a dry run of its recipe: nothing is compiled)
( cd "$T" && PYTHONDONTWRITEBYTECODE=1 make -n -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 \
  TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 \
  TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
  BUILD_ID=1897440c59f4 BUILD="$O/rd" KUI_SCI3=1 KUI_CDDA_RUN=1 "$O/rd/retail-toy-test-105.kui" ) > "$O/reader-n.log" 2> "$O/reader-n.err"
{ echo "switch: how many times the reader's recipe names it"
  for s in KUI_RETAIL_NATIVE_DRIVE_STATE KUI_NATIVE_DRIVER_RESTART KUI_TOY_ROUTE_REBIND KUI_NATIVE_HEAP_V201 KUI_NATIVE_LATE_ROUTE \
    KUI_STAGE_TMU2_RESET KUI_TOY_CDDA_WAIT_ALL KUI_NATIVE_GAME_STACK KUI_TOY_CDDA_RUN KUI_NATIVE_SESSION_CONTROLS KUI_RETAIL_TOY_PILOT; do
    echo "  $s=1: $(tr ' ' '\n' < "$O/reader-n.log" | grep -c -x -e "-D$s=1" || true)"; done; } > "$R/reader-switches.txt"
# 6. (second reader) what the program asks its memory pool for at boot: its own start-up in the emulator of the pd 1.07
#    rounds, with the reader's block taken at the pool's start as the reader takes it. The log watches the two routines
#    behind the allocator's jump table, so it shows every request, the C library's too
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$EV/cdda-f1-study-2026-12-11/emu.c" "$O/emu.c" > /dev/null
cc -O2 -w "$O/emu.c" -o "$O/emu"
EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000 EMU_SEED=0 \
  EMU_LEASE=8c0bbd38,8c010150,8c01021c,caee20,47000 EMU_ALLOCLOG=8c010164,8c010230 \
  "$O/emu" "$LF/sdo/IP.BIN" "$GAME" 100000000 8c010080 80000000 > "$O/emu.out" 2> "$O/emu.err"
python3 -I "$H/startup_blocks.py" "$O/emu.out" "$O/emu.err" > "$R/startup-blocks.txt"
#    the game's own allocator with those requests, and a read into memory that the pool did not give
python3 -I "$H/allocator_run.py" "$GAME" > "$R/allocator-run.txt"
RG=$(grep ' src/core/retail_gd.c' "$O/reader-n.log" | grep -e -DKUI_TOY_SUITE_MODE=66 | head -1 | tr ' ' '\n' | grep -E '^-DKUI_[A-Z0-9_]+=[0-9]+u?$' | grep -v ON_CONSOLE | tr '\n' ' ')
( cd "$T" && cc -std=c11 -O1 -w $RG -I include "$H/refused_read.c" src/core/retail_gd.c src/core/retail_image.c -o "$O/refused_read" )
"$O/refused_read" > "$R/refused-read.txt"
echo done
