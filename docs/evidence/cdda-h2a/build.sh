#!/bin/bash
# Fix H2-A (docs/cdda-h2-spec.md 5.8): every build and check in clean worktrees.
# B = the commit before the round (1d05fa50: build inputs equal fix A's 1d54e560); U = the branch
# head (tests and reader-inputs commits on top; its build inputs equal the code commit CODE's).
# Recipe: fix A's ($H1 = H1's recipe, docs/evidence/cdda-fix-a/build.sh), then TOY_HEAP_START=1.
# Control: B at fix A's label gives fix A's delivered bytes; U at that label without the switch
# gives the same bytes (the switch off changes nothing). New: U with the switch at CODE's label.
# The other readers must be the same in B and U.
# usage: build.sh CODE UT_PAL UT_US_UTDC SD_US SD_E SD_J HEISEI SPECOPS DORAEMON RAYBLADE_TRIAL RAYBLADE SENGOKU
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/h2a/wt; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
C=$(git rev-parse $1); U=$(git rev-parse HEAD); B=$(git rev-parse 1d05fa50)
PAL=$2; US=$3; SDU=$4; SDE=$5; SDJ=$6; HEI=$7; SPO=$8; DOR=$9; RBT=${10}; RB=${11}; SEN=${12}
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
H1="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1"
B12=${C:0:12}
echo "B $B; U $U; code commit $C; build $B12"
echo "build inputs changed from 1d54e560 to B: $(git diff --name-only 1d54e560 $B -- include src Makefile* tools/runtime_package.py | wc -l)"
echo "build inputs changed from B to U: $(git diff --name-only $B $U -- include src Makefile* | tr '\n' ' ')"
echo "build inputs changed from CODE to U: $(git diff --name-only $C $U -- include src | wc -l) (Makefile: the host test target only)"
readers() { t=$1; cd $R/wt$t
  step $t-control $H1 BUILD_ID=1d54e56020a9 BUILD=build/control build/control/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/control/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers U
echo "delivered fix A 1d54e56020a9: $(sha256sum $EV/cdda-fix-a/retail-native-cdda-1d54e56020a9.kui | cut -c1-64)"
cd $R/wtU
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step objects-control python3 $EV/cdda-b2-round-1/objcmp.py $R/wtB/build/control build/control
tail -3 $L/objects-control.log
# The new reader.
step U-new $H1 TOY_HEAP_START=1 BUILD_ID=$B12 BUILD=build/new build/new/retail-toy-test-105.kui
sha256sum build/new/retail-toy-test-105.kui; stat -c '%s bytes' build/new/retail-toy-test-105.kui
python3 tools/runtime_package.py verify build/new/retail-toy-test-105.kui
grep -o 'TOY_HEAP_START=1' build/new/toy-suite-config
# Room and stack.
for d in build/control build/new; do m=$d/native-worker.map
  echo "$d: text $(grep -E '^\.text +0x' $m | tr -s ' ' | cut -d' ' -f2-3) rodata $(grep -E '^\.rodata +0x' $m | tr -s ' ' | cut -d' ' -f2-3) data $(grep -E '^\.data +0x' $m | tr -s ' ' | cut -d' ' -f2) bss $(grep -E '^\.bss +0x' $m | tr -s ' ' | cut -d' ' -f2-3) stack $(grep -E '^\.stack +0x' $m | tr -s ' ' | cut -d' ' -f2-3)"; done
for d in build/control build/new; do echo "$d stage end: $(sh-elf-nm $d/stage.elf | grep ' __retail_stage_bss_end$' | cut -c1-8)"; done
step stack-control python3 $EV/cdda-unreal-round-2/stack_depth.py build/control
step stack-new python3 $EV/cdda-unreal-round-2/stack_depth.py build/new
# Checks 1-3 (new), 4 (witness, in the driver restart host target), 5 (UT, H1, S as they stand).
step start-test env KUI_DORAEMON_STARTUP=$DOR KUI_RAYBLADE_TRIAL_STARTUP=$RBT KUI_RAYBLADE_STARTUP=$RB KUI_SENGOKU_STARTUP=$SEN KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_start.py -v
step routine-test env KUI_HEISEI_STARTUP=$HEI KUI_SPECOPS_US_STARTUP=$SPO KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_routine.py -v
step restart-test-new env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$US KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_restart.py -v
step routine-test-control env KUI_HEISEI_STARTUP=$HEI KUI_SPECOPS_US_STARTUP=$SPO KUI_HEAP_RESTART_BUILD=build/control python3 tests/test_native_heap_routine.py -v
step restart-test-control env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$US KUI_HEAP_RESTART_BUILD=build/control python3 tests/test_native_heap_restart.py -v
step driver-restart env KUI_SD_US_STARTUP=$SDU KUI_SD_E_STARTUP=$SDE KUI_SD_J_STARTUP=$SDJ make -f Makefile.vmu-native-toy-suite BUILD=$R/host-s native-driver-restart-host-tests
grep -h "start row\|UT row" $L/driver-restart.log
for t in start-test routine-test restart-test-new routine-test-control restart-test-control driver-restart; do echo "$t: $(grep -E '^(Ran|OK|FAILED)' $L/$t.log | tr '\n' ' ')"; done
# The standing checks on the new reader.
step route-new make test-games-native-cdda-route CDDA_READER_MODULE=$R/wtU/build/new/retail-toy-test-105.kui
step vga-new python3 tools/check_native_test_vga.py build/new
step game-vga make test-game-vga
step putback-new python3 tests/test_stage_hook_putback.py --build build/new
step tv60-new python3 tests/test_stage_tv60.py --build build/new
step memfit-new python3 tests/test_stage_memory_fit.py --build build/new
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl build/new/retail-toy-test-105.kui"
step stage-distribution python3 tests/test_stage_distribution.py
step gui-lines python3 tools/check_gui_lines.py --installed-has 618a538c
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
