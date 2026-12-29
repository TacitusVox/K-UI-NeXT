#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Every host check behind docs/cdda-shutokou-trial-study.md. It works on its own copies: the tree is not changed, and
# nothing is built for delivery. The step link makes a trial link of the planned reader, label 000000000000.
# usage: B2_CORPUS=... SCRATCH=... [TREE=...] run.sh [STEP...]
#   STEP       facts second-read precedents link heap readertests pad serial replay make stage tests kui routes all426
#              (default: all, about 15 minutes)
#   B2_CORPUS  the unpacked 20 November bundle (it holds games/)
#   SCRATCH    a folder for the copies and build output (about 100 MB; this script empties the folders it makes there)
#   TREE       the source tree (default: the repository this folder lies in), with .deps
# heap, readertests, stage, routes and all426 use the trial link and make it if it is not there.
# Each step writes SCRATCH/out/STEP.txt; outputs/ holds the page's.
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=${TREE:-$(git -C "$H" rev-parse --show-toplevel)}
: "${B2_CORPUS:?}" "${SCRATCH:?}"; export B2_CORPUS PYTHONDONTWRITEBYTECODE=1
mkdir -p "$SCRATCH/out"; SCRATCH=$(cd "$SCRATCH" && pwd); O=$SCRATCH/out
[ $# -gt 0 ] || set -- facts second-read precedents link heap readertests pad serial replay make stage tests kui routes all426
EV=$TREE/docs/evidence; TRIAL=$(echo "$B2_CORPUS"/games/1146-*/1ST_READ.BIN)
source "$TREE/.deps/kos/environ.sh" >/dev/null 2>&1 || true
export PATH=$TREE/.deps/sh-elf/bin:$PATH

copy() { # NAME DIFF...: a copy of the tree with the diffs applied. The reader's copy has real files, because the
  # tests look for the tree from their own place; K-UI's copy has links but for the files that the diffs change.
  local d=$SCRATCH/$1 how=-rs; [ "$1" = reader ] && how=-r; shift; [ -e "$d/.done" ] && return; rm -rf "${d:?}"; mkdir -p "$d"
  for e in $(ls -A "$TREE"); do case $e in .git|build|include|src|tests|tools) ;; *) ln -s "$TREE/$e" "$d/$e";; esac; done
  cp $how "$TREE/include" "$TREE/src" "$TREE/tests" "$TREE/tools" "$d/"
  for p in "$@"; do
    for f in $(sed -n 's#^+++ b/##p' "$H/$p"); do cp --remove-destination "$TREE/$f" "$d/$f"; done
    patch -s --no-backup-if-mismatch -d "$d" -p1 < "$H/$p"
  done; touch "$d/.done"; }
reader_make() { # ROOT BUILD [make's words...]: the everyday recipe
  local r=$1 b=$2; shift 2
  (cd "$r" && make -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
    TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
    TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
    TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
    TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
    BUILD_ID=000000000000 BUILD="$b" KUI_SCI3=1 KUI_CDDA_RUN=1 "$@" "$b/retail-toy-test-105.kui"); }
reader_make_n() { # ROOT OUT [SWITCH...]: what the recipe would run, one command on a line, BUILD at SCRATCH/build
  local r=$1 o=$2; shift 2
  reader_make "$r" "$SCRATCH/build" -n "$@" 2>&1 | sed -e ':a' -e '/\\$/N' -e 's/\\\n/ /' -e 'ta' > "$o" || true; }
LINK=$SCRATCH/link; NEW=$LINK/retail-toy-test-105.kui
link() { # the planned reader: the everyday recipe with TOY_HEAP_DIRECT=1 and TOY_TWIN_START=1, on the patched copy. The
  # recipe's last step asks git for a commit, so the copy gets an empty repository of its own.
  copy reader reader-commit.diff pad-harness.diff; [ -s "$NEW" ] && return; mkdir -p "$LINK"
  [ -d "$SCRATCH/reader/.git" ] || { git -C "$SCRATCH/reader" init -q; git -C "$SCRATCH/reader" -c user.name=scratch \
    -c user.email=scratch@localhost -c commit.gpgsign=false -c core.hooksPath=/dev/null commit -q --allow-empty -m scratch; }
  reader_make "$SCRATCH/reader" "$LINK" -j2 TOY_HEAP_DIRECT=1 TOY_TWIN_START=1 > "$O/link.log" 2>&1 < /dev/null; }
kui_make_n() { # ROOT OUT [SWITCH]
  (cd "$1" && make -n -B -f Makefile.dc BUILD_ID=0 $3 build/dc/src/apps/games_retail.o \
    $(ls src/core/*.c | sed 's#^#build/dc/#; s#c$#o#')) > "$2" 2>/dev/null; }

for step in "$@"; do echo "== $step"; case $step in
facts) python3 -I "$H/facts.py" "$B2_CORPUS" > "$O/facts.txt";;
second-read) python3 -I "$H/second_read.py" "$B2_CORPUS" "$TREE" > "$O/second-read.txt";;
precedents) python3 "$H/precedents.py" "$TREE" > "$O/precedents.txt";;
link) # one trial link, to measure the room and to run the restart on the reader's own worker
  link; python3 "$H/room.py" "$LINK" "$EV/cdda-run-fix/retail-native-cdda-1897440c59f4.kui" > "$O/link.txt";;
heap) # the planned row and proof in the stage's own source, and the linked DIRECT32 handler of the trial link
  link
  { for twin in 1 0; do echo "-- the switch $twin"; PROOF=$SCRATCH/reader TREE=$TREE TRIAL=$TRIAL TWIN=$twin KUI_HEAP_RESTART_BUILD=$LINK \
      python3 "$H/twin_restart.py" $([ $twin = 1 ] || echo Twin.test_row) 2>&1 | grep -v "^ \|^Traceback\|^Ran\|^---\|^===\|^$" || true; done; } > "$O/heap.txt";;
readertests) # the tree's own five heap tests, as the planned commit changes them, on the trial link, with the owner's programs
  link; sh "$SCRATCH/reader/docs/evidence/cdda-f1-later-round-2b/heap_tests.sh" "$LINK" "$O/readertests.log" || true
  { grep -E "^== |^Ran |^OK|^FAILED|^(FAIL|ERROR):|^exit" "$O/readertests.log" | sed "s# in [0-9.]*s\$##"
    echo "why tests were skipped:"; grep -o "skipped '.*'" "$O/readertests.log" | sort | uniq -c; } > "$O/readertests.txt";;
pad) # the trial's own controller driver through both start-up copies, with the production worker C
  copy reader reader-commit.diff pad-harness.diff; mkdir -p "$SCRATCH/pad"
  PROOF=$SCRATCH/reader OUT=$SCRATCH/pad bash "$H/build_link.sh"
  PROOF=$SCRATCH/reader OUT=$SCRATCH/pad TREE=$TREE TRIAL=$TRIAL python3 "$H/twin_pad.py" > "$O/pad.txt";;
serial) # the reader's two entries in the game's interrupt table across the restart, by the reader's own admission code
  copy reader reader-commit.diff pad-harness.diff; mkdir -p "$SCRATCH/pad"
  [ -s "$SCRATCH/pad/link-on.so" ] || PROOF=$SCRATCH/reader OUT=$SCRATCH/pad bash "$H/build_link.sh"
  PROOF=$SCRATCH/reader OUT=$SCRATCH/pad TREE=$TREE TRIAL=$TRIAL python3 "$H/twin_serial.py" > "$O/serial.txt";;
replay) # K-UI's record, built with its planned switches, through the record code of the reader's stage
  copy reader reader-commit.diff pad-harness.diff; copy kui kui-commit.diff
  kui_make_n "$SCRATCH/kui" "$O/kui.make-n"; reader_make_n "$SCRATCH/reader" "$O/reader-twin.make-n" TOY_HEAP_DIRECT=1 TOY_TWIN_START=1
  python3 "$H/replay.py" "$SCRATCH/kui" "$O/kui.make-n" "$SCRATCH/reader" "$O/reader-twin.make-n" "$TRIAL" "$SCRATCH/replay" 0x480007ff > "$O/replay.txt";;
make) # what the new switch changes in the commands of the recipe, for an empty build folder
  copy reader reader-commit.diff pad-harness.diff; rm -rf "${SCRATCH:?}/build"
  reader_make_n "$TREE" "$O/a"; reader_make_n "$SCRATCH/reader" "$O/b"; reader_make_n "$TREE" "$O/c" TOY_HEAP_DIRECT=1
  reader_make_n "$SCRATCH/reader" "$O/d" TOY_HEAP_DIRECT=1; reader_make_n "$SCRATCH/reader" "$O/e" TOY_HEAP_DIRECT=1 TOY_TWIN_START=1
  reader_make_n "$SCRATCH/reader" "$O/f" TOY_TWIN_START=1; reader_make_n "$SCRATCH/reader" "$O/g" TOY_HEAP_DIRECT=1 TOY_TWIN_START=2
  { cmp "$O/a" "$O/b" && echo "switch off, everyday recipe: the same $(wc -l < "$O/a") commands as the tree's"
    cmp "$O/c" "$O/d" && echo "switch off, with TOY_HEAP_DIRECT=1: the same $(wc -l < "$O/c") commands as the tree's"
    diff "$O/d" "$O/e" | grep '^> sh-elf-gcc' | grep -o -- "-o [^ ]*" | sed "s#-o $SCRATCH/build/##" > "$O/h"
    echo "switch on: $(wc -l < "$O/h") compile lines change: $(grep -c ^stage/ "$O/h") of the stage's C files and the stage's assembly ($(grep -v ^stage/ "$O/h" | paste -sd ' ')); words added:"
    diff <(tr ' ' '\n' < "$O/d") <(tr ' ' '\n' < "$O/e") | grep '^[<>]' | grep -v "$SCRATCH" | sort | uniq -c
    echo "alone:"; tail -1 "$O/f"; echo "with 2:"; tail -1 "$O/g"; } > "$O/make.txt"; rm -f "$O"/[a-h];;
stage) # the one stage object that holds the rows and their proof, compiled five ways
  link; mkdir -p "$SCRATCH/build" "$SCRATCH/obj"
  for f in "$LINK"/*.h "$LINK"/*.bin "$LINK"/*.reloc; do ln -sf "$f" "$SCRATCH/build/"; done
  object() { # NAME ROOT [SWITCH...]
    local n=$1 r=$2; shift 2; reader_make_n "$r" "$O/x" "$@"
    (cd "$r" && bash -c "$(grep -- '-c src/loader/vmu_native_heap_probe_stage.c' "$O/x" | sed "s# -MMD -MP##; s# -fstack-usage##; s#-o [^ ]*#-o $SCRATCH/obj/$n.o#")"); rm -f "$O/x"; }
  object tree "$TREE"; object new "$SCRATCH/reader"; object tree-direct "$TREE" TOY_HEAP_DIRECT=1
  object new-direct "$SCRATCH/reader" TOY_HEAP_DIRECT=1; object new-twin "$SCRATCH/reader" TOY_HEAP_DIRECT=1 TOY_TWIN_START=1
  { for p in "tree new" "tree-direct new-direct" "new-direct new-twin" "new new-direct"; do set -- $p
      python3 "$H/same_sections.py" "$SCRATCH/obj/$1.o" "$SCRATCH/obj/$2.o"; done
    for n in new new-direct new-twin; do echo "$n: text $(sh-elf-size "$SCRATCH/obj/$n.o" | awk 'NR==2{print $1}')"; done; } > "$O/stage.txt";;
tests) # K-UI's own two host tests that know the switched-off row, on the planned sources, the second with the owner's program
  copy kui kui-commit.diff; t=$SCRATCH/tests; mkdir -p "$t"; cp --remove-destination "$TREE/tests/test_games_native_witness.py" "$SCRATCH/kui/tests/"
  { cd "$SCRATCH/kui"; python3 tests/test_games_native_witness.py | cut -d: -f1
    make -n test-native-twin-start | grep -v "^mkdir" | sed "s#build/#$t/#g; s#\./$t#$t#g" > "$t/commands"
    KUI_TEST_TWIN_1146=$TRIAL bash -e "$t/commands"; cd - > /dev/null; } > "$O/tests.txt";;
kui) # the four K-UI objects that know the switch, by the console's compiler: today's, and the planned source with the switch off and on
  copy plain; copy kui kui-commit.diff; k="core/vmu_native_heap core/vmu_native_layout core/vmu_native_resolution_cache apps/games_retail"
  gui() { # NAME ROOT [SWITCH]
    rm -rf "$SCRATCH/obj/$1" "${2:?}/build"; mkdir -p "$SCRATCH/obj/$1"
    (cd "$2" && make -s -f Makefile.dc BUILD_ID=000000000000 $3 $(for f in $k; do echo "build/dc/src/$f.o"; done) > "$O/$1.log" 2>&1 && for f in $k; do cp "build/dc/src/$f.o" "$SCRATCH/obj/$1/"; done); rm -rf "${2:?}/build"; }
  gui kui-tree "$SCRATCH/plain"; gui kui-off "$SCRATCH/kui" GUI_TWIN_START=0; gui kui-on "$SCRATCH/kui"
  { for p in "kui-tree kui-off" "kui-tree kui-on"; do set -- $p; echo "$1 against $2"; for f in $k; do
      python3 "$H/same_sections.py" "$SCRATCH/obj/$1/${f##*/}.o" "$SCRATCH/obj/$2/${f##*/}.o" | sed 's/^[^:]*: /  '"${f##*/}"': /'; done; done
    for n in kui-tree kui-off kui-on; do echo "$n: the four objects together, bytes of code and constants: $(sh-elf-size "$SCRATCH/obj/$n"/*.o | awk 'NR>1{t+=$1+$2} END{print t}')"; done; } > "$O/kui.txt";;
routes|all426) # K-UI's own launch answer: today's tree and the planned one, with the everyday reader, the trial link of
  # the new one, and the combined reader (CD music Off)
  link
  copy kui kui-commit.diff; [ -s "$O/kui.make-n" ] || kui_make_n "$SCRATCH/kui" "$O/kui.make-n"; [ -s "$O/tree.make-n" ] || kui_make_n "$TREE" "$O/tree.make-n"
  kui_make_n "$SCRATCH/kui" "$O/kui-off.make-n" GUI_TWIN_START=0
  E=$EV/cdda-run-fix/retail-native-cdda-1897440c59f4.kui; D=$TREE/resources/distribution/apps/games/retail-native-dual.kui
  RS=$EV/cdda-cleopatra-build/routes.sh; [ -e "$RS" ] || RS=$EV/cdda-b1-build/routes.sh # with Cleopatra's core file, where the tree has it
  route() { : > "$4"; bash "$RS" "$1" "$2" "$3" "$4" "${@:5}"; }
  if [ "$step" = routes ]; then
    for t in "tree $TREE tree" "planned $SCRATCH/kui kui" "planned-switch-off $SCRATCH/kui kui-off"; do set -- $t
      for m in "everyday $E" "new $NEW" "combined $D"; do route "$2" "$O/$3.make-n" "${m#* }" "$O/$1-${m% *}.jsonl" 1146 1147 243; done; done
    { for m in everyday new combined; do python3 "$H/routes_cmp.py" --show "$O/tree-$m.jsonl" "$O/planned-$m.jsonl"; python3 "$H/routes_cmp.py" "$O/tree-$m.jsonl" "$O/planned-switch-off-$m.jsonl"; done; } | sed "s#$O/##g" > "$O/routes.txt"
  else
    route "$TREE" "$O/tree.make-n" "$E" "$O/all-tree-everyday.jsonl"; route "$SCRATCH/kui" "$O/kui.make-n" "$E" "$O/all-planned-everyday.jsonl"
    route "$TREE" "$O/tree.make-n" "$NEW" "$O/all-tree-new.jsonl"; route "$SCRATCH/kui" "$O/kui.make-n" "$NEW" "$O/all-planned-new.jsonl"
    { python3 "$H/routes_cmp.py" "$O/all-tree-everyday.jsonl" "$O/all-planned-everyday.jsonl" "$O/all-tree-new.jsonl" "$O/all-planned-new.jsonl"
      python3 "$H/routes_cmp.py" --answer "$O/all-tree-everyday.jsonl" "$O/all-tree-new.jsonl"; } | sed "s#$O/##g" > "$O/all426.txt"
  fi;;
*) echo "unknown step $step"; exit 2;; esac; done
