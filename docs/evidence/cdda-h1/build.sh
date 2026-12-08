#!/bin/bash
# Fix H1 (docs/cdda-d1-spec-s-h1.md 3.7-3.8, docs/cdda-h2-spec.md section 1): every build and
# check in clean worktrees. B = the commit before the round (92c62182: 5b's sources); U = the
# branch head (the tests commit; its build inputs equal the code commit CODE's).
# In B, 5b's recipe at 5b's label must give 5b's delivered bytes (the control). In U the same
# recipe without TOY_HEAP_ROUTINE ("row") differs only by the dropped row; with it, the new
# reader at CODE's label. The other readers must be the same in B and U.
# usage: build.sh CODE UT_PAL UT_US_UTDC SD_US SD_E SD_J HEISEI SPECOPS
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/h1/wt; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
C=$(git rev-parse $1); U=$(git rev-parse HEAD); B=$(git rev-parse 92c62182)
PAL=$2; US=$3; SDU=$4; SDE=$5; SDJ=$6; HEI=$7; SPO=$8
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
FIVEB="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1"
cd $R/wtU; B12=${C:0:12}
echo "head $U; code commit $C; build $B12; inputs changed between them: $(git diff --name-only $C $U -- include src Makefile.vmu-native-toy-suite Makefile.vmu-native-compat | wc -l)"
readers() { t=$1; cd $R/wt$t
  step $t-control $FIVEB BUILD_ID=5aeb3aa09710 BUILD=build/control build/control/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/control/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers U
echo "delivered 5b 5aeb3aa09710: $(sha256sum $EV/cdda-speed-devils-5b/retail-native-cdda-5aeb3aa09710.kui | cut -c1-64)"
cd $R/wtU
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step U-new $FIVEB TOY_HEAP_ROUTINE=1 BUILD_ID=$B12 BUILD=build/new build/new/retail-toy-test-105.kui
sha256sum build/new/retail-toy-test-105.kui; stat -c '%s bytes' build/new/retail-toy-test-105.kui
python3 tools/runtime_package.py verify build/new/retail-toy-test-105.kui
for d in $R/wtB/build/control build/control build/new; do m=$d/native-worker.map
  echo "$d: text $(grep -E '^\.text +0x' $m | tr -s ' ' | cut -d' ' -f2-3) rodata $(grep -E '^\.rodata +0x' $m | tr -s ' ' | cut -d' ' -f2-3) data $(grep -E '^\.data +0x' $m | tr -s ' ' | cut -d' ' -f2) bss $(grep -E '^\.bss +0x' $m | tr -s ' ' | cut -d' ' -f2-3) stack $(grep -E '^\.stack +0x' $m | tr -s ' ' | cut -d' ' -f2-3)"; done
for d in $R/wtB/build/control build/new; do echo "$d stage end: $(sh-elf-nm $d/stage.elf | grep ' __retail_stage_bss_end$' | cut -c1-8)"; done
# The new tests (H1) and the existing ones.
step routine-test env KUI_HEISEI_STARTUP=$HEI KUI_SPECOPS_US_STARTUP=$SPO KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_routine.py -v
step restart-test-new env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$US KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_restart.py -v
step restart-test-control env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$US KUI_HEAP_RESTART_BUILD=build/control python3 tests/test_native_heap_restart.py -v
step driver-restart env KUI_SD_US_STARTUP=$SDU KUI_SD_E_STARTUP=$SDE KUI_SD_J_STARTUP=$SDJ make -f Makefile.vmu-native-toy-suite BUILD=build/host-s native-driver-restart-host-tests
step memfit-host python3 tests/test_game_memory_fit.py $(dirname $SDU)/1ST_READ.BIN $(dirname $SDU)/IP.BIN $(dirname $SDE)/1ST_READ.BIN $(dirname $SDE)/IP.BIN $(dirname $SDJ)/1ST_READ.BIN $(dirname $SDJ)/IP.BIN
step memfit-new python3 tests/test_stage_memory_fit.py --build build/new
step free-differential make -f Makefile.vmu-native-compat native-heap-restart-free-host-tests BUILD=build/host
step lifetime-prepared make -f Makefile.vmu-native-compat native-lifetime-prepared-host-tests BUILD=build/host
TV60="${CDDA% TOY_TOP_STACK=1 TOY_HEAP_RESTART=1}"
step U-tv60 $TV60 BUILD_ID=b3fd7835b486 BUILD=build/tv60 build/tv60/retail-toy-test-105.kui
step top-test python3 tests/test_native_top_stack.py --build build/new --control build/tv60
step putback-new python3 tests/test_stage_hook_putback.py --build build/new
step putback-control python3 tests/test_stage_hook_putback.py --build build/control
step tv60-new python3 tests/test_stage_tv60.py --build build/new
step vga-new python3 tools/check_native_test_vga.py build/new
step game-vga make test-game-vga
step route-new make test-games-native-cdda-route CDDA_READER_MODULE=$R/wtU/build/new/retail-toy-test-105.kui
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl build/new/retail-toy-test-105.kui"
step objects-row python3 $EV/cdda-b2-round-1/objcmp.py $R/wtB/build/control build/control
step objects-new python3 $EV/cdda-b2-round-1/objcmp.py build/control build/new
step stack-control python3 $EV/cdda-unreal-round-2/stack_depth.py $R/wtB/build/control
step stack-new python3 $EV/cdda-unreal-round-2/stack_depth.py build/new
step gui-lines python3 tools/check_gui_lines.py --installed-has 618a538c
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
