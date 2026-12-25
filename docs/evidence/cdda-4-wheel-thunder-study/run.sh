#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music study of cause 2 (4 Wheel Thunder): every host run behind the page. TREE is a checkout with its toolchain (.deps);
# it is only read. WORK is a scratch folder outside the repository, up to about 75 MB: it holds memory images of the games between
# the model and bind steps; bind deletes them. The answers go to WORK/out.
# usage: B2_CORPUS=... run.sh TREE WORK [STEP...]     the steps, in this order: lines scan steps launch model cable bind route short
# BUILT=TREE2, a tree that holds the page's three commits, takes the place of the trials: steps lines launch model bind route (host check 2)
set -e
T=$(readlink -f "$1");mkdir -p "$2/out";W=$(readlink -f "$2");shift 2;[ $# -gt 0 ] || set -- lines scan steps launch model cable bind route short
E=$(cd "$(dirname "$0")" && pwd);D=$T/docs/evidence;G=${B2_CORPUS:?}/games;export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$W/tmp;mkdir -p "$TMPDIR"
PAL=$G/007-T-9706D-50-4WHEELTHUNDER;USA=$G/008-T-9708N-4WHEELTHUNDER;READER=$D/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
[ ! -f "$T/src/core/vmu_native_discovery_pd202.c" ] || SRC="$SRC vmu_native_discovery_pd202"   # in the source since 25 December 2026
sw() { grep -E " -c src/core/$2\.c " "$1" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
rsw() { grep -B1 -E " -c src/core/$1\.c " "$W/reader.log" | tail -2 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v -e KUI_BUILD_ID -e '/' | tr '\n' ' '; }
objects() { mkdir -p "$3";for s in $SRC;do cc -std=c11 -O1 -w $(sw "$1" $s) -I "$2/include" -c "$2/src/core/$s.c" -o "$3/$s.o";done; }
list() { for s in $SRC;do echo "$1/$s.o";done; }
whole() { printf '007\t%s\n008\t%s\n' "$PAL/4WT.BIN" "$USA/4WT.BIN" | "$@"; }
cut_() {   # the two programs without their last 32,768 bytes, through pipes: no copy on disk
  local d;d=$(mktemp -d);: > "$d/list"
  for i in "007 $PAL" "008 $USA";do set_=${i%% *};mkfifo "$d/$set_";(head -c -32768 "${i#* }/4WT.BIN" > "$d/$set_" 2>/dev/null) & printf '%s-cut\t%s\n' "$set_" "$d/$set_" >> "$d/list";done
  "$@" < "$d/list" || true;rm -rf "${d:?}"; }

kui_lines() { ( cd "$1";source .deps/kos/environ.sh >/dev/null 2>&1;nice make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o $(for s in $SRC vmu_native_resolution_cache native_direct_start;do echo build/dc/src/core/$s.o;done) ) 2>/dev/null; }
lines() {  # the compile lines of today's K-UI and of the everyday CD music reader, and the two trial trees
  cd "$T";kui_lines "$T" > "$W/kui.log"
  if [ -n "$BUILT" ];then kui_lines "$BUILT" > "$W/trial.log";else sed 's/ -DKUI_NATIVE_VPOINT=1/& -DKUI_NATIVE_POOL_BUFFERS=1/' "$W/kui.log" > "$W/trial.log";fi
  ( export PATH=$T/.deps/sh-elf/bin:$PATH;nice make -n -B -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) BUILD_ID=1897440c59f4 BUILD="$W/reader" KUI_SCI3=1 KUI_CDDA_RUN=1 "$W/reader/retail-toy-test-105.kui" ) > "$W/reader.log" 2>/dev/null
  rm -rf "${W:?}/rows" "${W:?}/short";mkdir -p "$W/rows" "$W/short/build"
  if [ -n "$BUILT" ];then for d in src include tests;do cp -rs "$(readlink -f "$BUILT")/$d" "$W/rows/$d";done;return;fi
  for d in src include tests;do cp -rs "$T/$d" "$W/rows/$d";cp -rs "$T/$d" "$W/short/$d";done
  for x in "$T"/* "$T"/.deps;do n=$(basename "$x");[ -e "$W/short/$n" ] || ln -s "$x" "$W/short/$n";done
  python3 "$E/trial_rows.py" "$T" "$W/rows";python3 "$E/trial_short.py" "$T" "$W/short"
}
scan() {  # the files, their ends, and the program facts
  python3 -I "$E/scan.py" "$PAL/4WT.BIN" "$USA/4WT.BIN" > "$W/out/scan.txt";python3 -I "$E/facts.py" "$PAL/4WT.BIN" "$USA/4WT.BIN" > "$W/out/facts.txt"; }
steps() {  # today's K-UI code, step by step (../cdda-b2-seven-games-study), on the whole files and without the last 32,768 bytes
  local H=$D/cdda-b2-seven-games-study O=$W/steps N;cd "$T";objects "$W/kui.log" "$T" "$O";N=$(list "$O")
  cc -std=c11 -O1 -w $(sw "$W/kui.log" vmu_native_resolution_cache) -I include -c src/core/vmu_native_resolution_cache.c -o "$O/rc.o"
  python3 -I "$H/layout_trace.py" src/core/vmu_native_layout.c > "$O/layout_traced.c";python3 -I "$H/exit_trace.py" src/core/vmu_native_exit.c "$O/exit_traced.c"
  cc -std=c11 -O1 -w $(sw "$W/kui.log" vmu_native_layout) -I include -I "$O" -I src/core "$H/layout_steps.c" "$O/rc.o" $(echo "$N" | grep -v vmu_native_layout) -o "$O/layout_steps"
  cc -std=c11 -O1 -w $(sw "$W/kui.log" vmu_native_resolution_cache) -I include -I src/core "$H/admit.c" $N -o "$O/admit"
  cc -std=c11 -O1 -w $(sw "$W/kui.log" vmu_native_exit) -I include -I "$O" -I src/core "$H/exit_steps.c" "$O/rc.o" $(echo "$N" | grep -v vmu_native_exit) -o "$O/exit_steps"
  { for k in "admit 37ff" layout_steps "exit_steps 37ff";do echo "== $k, the whole files";whole "$O/"$k || true;echo "== $k, without the last 32,768 bytes";cut_ "$O/"$k;done; } > "$W/out/steps.txt" 2>&1
}
launch() { # the whole launch record: made by the trial, replayed by today's K-UI code and by the everyday reader's own switches
  local O=$W/launch C="cc -std=c11 -O1 -w";cd "$T";objects "$W/trial.log" "$W/rows" "$O/m";objects "$W/kui.log" "$T" "$O/k";mkdir -p "$O/r" "$W/wires"
  for s in $SRC vmu_native_stage_placement vmu_native_heap_budget;do F=$(rsw $s);[ -n "$F" ] || F=$(rsw vmu_native_resolution_cache);$C $F -DKUI_ON_CONSOLE_HOST=1 -I include -c src/core/$s.c -o "$O/r/$s.o";done
  local X="$O/r/vmu_native_stage_placement.o $O/r/vmu_native_heap_budget.o"
  $C -DSTUDY_MAKE $(sw "$W/trial.log" vmu_native_resolution_cache) -I "$W/rows/include" -I "$W/rows/src/core" "$E/launch.c" $(list "$O/m") -o "$O/make"
  $C $(sw "$W/kui.log" vmu_native_resolution_cache) -I include -I src/core "$E/launch.c" $(list "$O/k") $X -o "$O/kui"
  $C $(rsw vmu_native_resolution_cache) -I include -I src/core "$E/launch.c" $(list "$O/r") $X -o "$O/reader"
  # a witness: the same trial with one wrong cell address in the European row
  rm -rf "${W:?}/wrong";mkdir -p "$W/wrong" "$W/wrong-wires";for d in src include;do cp -rs "$W/rows/$d" "$W/wrong/$d";done
  rm "$W/wrong/include/kui/native_pool_buffers.h";sed 's/0x8c186108u/0x8c18610cu/' "$W/rows/include/kui/native_pool_buffers.h" > "$W/wrong/include/kui/native_pool_buffers.h"
  objects "$W/trial.log" "$W/wrong" "$O/w"
  $C -DSTUDY_MAKE $(sw "$W/trial.log" vmu_native_resolution_cache) -I "$W/wrong/include" -I "$W/wrong/src/core" "$E/launch.c" $(list "$O/w") -o "$O/wrong"
  # option B's full form (page, section 6): the same rows with the larger pool and the moved buffers
  rm -rf "${W:?}/fit";mkdir -p "$W/fit" "$W/fit-wires";for d in src include;do cp -rs "$W/rows/$d" "$W/fit/$d";done
  rm "$W/fit/include/kui/native_pool_buffers.h" "$W/fit/src/core/vmu_native_heap.c"
  sed 's/0x8ce486a0u/0x8ce606a0u/;s/0x8ce3c680u/0x8ce54680u/' "$W/rows/include/kui/native_pool_buffers.h" > "$W/fit/include/kui/native_pool_buffers.h"
  sed 's/0x8c3a6100u,0x00c41860u/0x8c386100u,0x00c79860u/;s/0x8c3a6040u,0x00c41920u/0x8c386040u,0x00c79920u/' "$W/rows/src/core/vmu_native_heap.c" > "$W/fit/src/core/vmu_native_heap.c"
  objects "$W/trial.log" "$W/fit" "$O/f"
  $C -DSTUDY_MAKE $(sw "$W/trial.log" vmu_native_resolution_cache) -I "$W/fit/include" -I "$W/fit/src/core" "$E/launch.c" $(list "$O/f") -o "$O/fit"
  { echo "== the trial rows, on the whole files";whole "$O/make" make "$W/wires" 37ff || true
    echo "== the trial rows, on the short start's programs";cut_ "$O/make" make "$W/wires" 37ff
    echo "== the same, with one wrong cell address in the European row";cut_ "$O/wrong" make "$W/wrong-wires" 37ff
    echo "== the same records, today's K-UI code";cut_ "$O/kui" check "$W/wires" 8ced7e48 8c00f23c
    echo "== the same records, the everyday reader's switches";cut_ "$O/reader" check "$W/wires" 8ced7e48 8c00f23c
    echo "== option B's full form: the rows with the larger pool and the moved buffers";cut_ "$O/fit" make "$W/fit-wires" 37ff
    echo "== the same, the everyday reader's switches";cut_ "$O/reader" check "$W/fit-wires" 8ced7e48 8c00f23c; } > "$W/out/launch.txt"
}
run_model() { # NAME e|u SEED STEPS BREAK [VAR=value...]
  local n=$1 g=$PAL L=8c015d86,8c0b8252,8c0b8320,bfa820,47000 A=8c0b8252,8c0b8320;[ "$2" = e ] || { g=$USA;L=8c015d86,8c0b8192,8c0b8260,bfa8e0,47000;A=8c0b8192,8c0b8260; }
  local seed=$3 max=$4 at=$5;shift 5
  env EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000 EMU_SEED=$seed EMU_LEASE=$L EMU_ALLOCLOG=$A "$@" \
    nice "$W/model/emu" "$g/IP.BIN" "$g/4WT.BIN" $max $at 0 > "$W/model/out" 2> "$W/model/err" || true
  python3 -I "$E/model_lines.py" "$n" "$W/model/err" "$W/model/out" >> "$W/out/${OUT:-model.txt}"; }
model() {  # the games' own start-up code with the reader's memory taken, up to the controller set-up and on into the disc library's wait
  mkdir -p "$W/model";cd "$W/model";: > "$W/out/model.txt"
  python3 -I "$D/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$D/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" "$D/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" "$D/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$D/cdda-f1-study-2026-12-11/emu.c" emu.c
  python3 -I "$E/emu_cut.py" emu.c emu_cut.c;cc -std=c11 -O2 -w -D_GNU_SOURCE emu_cut.c -o emu -lm
  for s in 0 1 2 3;do
    run_model "PAL, the heap start, seed $s" e $s 6000000 8c0b8170 EMU_CUT=32768;run_model "US, the heap start, seed $s" u $s 6000000 8c0b80b0 EMU_CUT=32768;done
  for s in 0 1 2 3;do
    run_model "PAL, whole file, seed $s" e $s 130000000 8c01b1b4 EMU_TB=1;run_model "US, whole file, seed $s" u $s 130000000 8c01b19c EMU_TB=1;done
  for s in 0 1 2 3;do n=200000000;[ $s = 0 ] && n=400000000
    run_model "PAL, last 32 KiB not loaded, seed $s, $n steps in all" e $s $n 8c01b1b4 EMU_CUT=32768 EMU_RWATCH=8c3860e0,8c3a6100
    run_model "US, last 32 KiB not loaded, seed $s, $n steps in all" u $s $n 8c01b19c EMU_CUT=32768 EMU_RWATCH=8c386020,8c3a6040;done
  run_model "PAL, the reader's memory, 400000000 steps in all" e 0 400000000 8c01b1b4 EMU_CUT=32768 EMU_RWATCH=8c3a6120,8c3ed120
  run_model "US, the reader's memory, 400000000 steps in all" u 0 400000000 8c01b19c EMU_CUT=32768 EMU_RWATCH=8c3a6060,8c3ed060
  run_model "PAL, above the pool, 200000000 steps in all" e 0 200000000 8c01b1b4 EMU_CUT=32768 EMU_RWATCH=8cfe7960,8d000000
  run_model "US, above the pool, 200000000 steps in all" u 0 200000000 8c01b19c EMU_CUT=32768 EMU_RWATCH=8cfe7960,8d000000
  # option B: the pool from 32 bytes after the program; first with its end unchanged, then up to 8CFFF960
  local P=8c01aa50=00000020,8c01aa54= U=8c01aa38=00000020,8c01aa3c= p=8c015d86,8c0b8252,8c0b8320 q=8c015d86,8c0b8192,8c0b8260
  run_model "option B, PAL, 131,072 bytes back" e 0 130000000 8c01b1b4 EMU_CUT=32768 EMU_POKE=${P}8cfe7940 EMU_LEASE=$p,c1a820,47000
  run_model "option B, US, 131,072 bytes back" u 0 130000000 8c01b19c EMU_CUT=32768 EMU_POKE=${U}8cfe7940 EMU_LEASE=$q,c1a8e0,47000
  run_model "option B, PAL, 229,376 bytes back" e 0 130000000 8c01b1b4 EMU_CUT=32768 EMU_POKE=${P}8cfff940 EMU_LEASE=$p,c32820,47000
  run_model "option B, US, 229,376 bytes back" u 0 130000000 8c01b19c EMU_CUT=32768 EMU_POKE=${U}8cfff940 EMU_LEASE=$q,c328e0,47000
  run_model "PAL, memory kept at the controller call's return" e 0 130000000 8c01b1b8 EMU_CUT=32768 EMU_DUMP="$W/model/e.ram"
  run_model "US, memory kept at the controller call's return" u 0 130000000 8c01b1a0 EMU_CUT=32768 EMU_DUMP="$W/model/u.ram"
}
cable() {  # second reader: the game's own question about the video cable, with each of the library's three answers; needs the model step's emu
  : > "$W/out/cable.txt"
  for x in 0 1 2;do
    OUT=cable.txt run_model "PAL, video answer $x" e 0 130000000 8c01b1b4 EMU_CUT=32768 EMU_SKIP=8c0b92f6=$x
    OUT=cable.txt run_model "US, video answer $x" u 0 130000000 8c01b19c EMU_CUT=32768 EMU_SKIP=8c0b9236=$x;done
}
bind() {   # the reader's own live check of the controller set-up, on that memory
  cd "$T";cc -std=c11 -O1 -w $(rsw vmu_native_resolution_cache) -I include -I src/core "$E/bind.c" $(list "$W/launch/r") -o "$W/launch/bind"
  { for v in "" "8CE486C0 8CE3C6A0" "8CE486A0 8CE3C6A0" "0 0";do echo "== the cells: ${v:-as the game filled them}"
      printf 'PAL ';"$W/launch/bind" "$PAL/4WT.BIN" 3629280 "$W/wires/007-cut.wire" "$W/model/e.ram" $v || true
      printf 'US  ';"$W/launch/bind" "$USA/4WT.BIN" 3629088 "$W/wires/008-cut.wire" "$W/model/u.ram" $v || true;done; } > "$W/out/bind.txt"
  rm -f "$W/model/e.ram" "$W/model/u.ram"
}
say() { python3 -I -c '
import json, sys
for l in open(sys.argv[1]):
    j = json.loads(l); f, r = j["first"], j["repeat"]
    print("  %-45s %d bytes: first %s (%d proof), repeat %s (%d proofs)%s | %s" % (j["id"], j["bytes"], f["result"], f["builds"], r["result"],
          r["builds"], ", record " + f["record"][:16] if f.get("record") else "", "; ".join(f.get("lines", []))))' "$1"; }
route() {  # K-UI's own launch check (../cdda-cl-batch2-failure/real_route_prod.sh) for the everyday reader
  local I="032 033 206 207 457 715 962 963 964 987 1395 1396 1233 1204 1205" R="bash $E/route_cut.sh";export REPO_TREE=$T;cd "$W"
  for f in whole short trial near-today near-trial;do : > "$W/$f.jsonl";done
  nice $R "$T" kui.log "$READER" whole.jsonl 007 008;CUT=32768 nice $R "$T" kui.log "$READER" short.jsonl 007 008
  CUT=32768 nice $R rows trial.log "$READER" trial.jsonl 007 008
  nice $R "$T" kui.log "$READER" near-today.jsonl $I;nice $R rows trial.log "$READER" near-trial.jsonl $I
  { echo "== today's K-UI, the whole files";say whole.jsonl;echo "== today's K-UI, the short start's programs";say short.jsonl
    echo "== with the trial rows, the short start's programs";say trial.jsonl;echo "== 15 programs beside the new rows, with the trial rows"
    say near-trial.jsonl;cmp -s near-today.jsonl near-trial.jsonl && echo "every field of all 15 as today" || echo "DIFFERENT"; } > "$W/out/route.txt"
}
short() { cd "$W";nice python3 "$E/short_route.py" "$T" "$W/short" > "$W/out/short-route.txt"; }
for s in "$@";do echo "$s $(date -u +%H:%M:%S)";$s;done
