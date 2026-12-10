#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Round 3, groups B and D (docs/cdda-groups-b-d-after-e1-study.md, "The spec"): the readers and their checks,
# in clean worktrees. From E1's docs/evidence/cdda-e1-round/build.sh.
# B = the spec commit before the round (c09ef9b1: its build inputs give the card's CD music reader
#     116aa23527c4, the low-keep build, 43bc1b89...).
# U = the branch head (the round's code commits; nothing after the last code commit changes a build input).
# Control: the low-keep recipe at 116aa23527c4's label, in B and in U. In B it must give the delivered bytes.
# New: the same recipe in U at the last code commit's label CODE.
# The other readers must be the same bytes in B and U; the six start-up-fix readers are rebuilt by their own
# tool at U and must equal the delivered 116aa23527c4 six.
# The owner's programs are read in place and never copied.
# usage: build.sh CODE CORPUS_GAMES UTDC.BIN
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/bdr/wt; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
C=$(git rev-parse $1); U=$(git rev-parse HEAD); B=$(git rev-parse c09ef9b1); G=$2; UTDC=$3
PAL=$G/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN
SDU=$G/1220-T17702N-SPEED-DEVILS/1ST_READ.BIN; SDE=$G/1218-T17702D-50-SPEED-DEVILS/1ST_READ.BIN
SDJ=$G/1219-T17702M-SPEED-DEVILS/1ST_READ.BIN; HEI=$G/550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN
SPO=$G/1217-T41704N-SPECOPS-OMEGA-SQUAD/1ST_READ.BIN; DOR=$G/094-T41802M-BOKU-DORAEMON/1ST_READ.BIN
RBT=$G/1096-6107747-RAYBLADE-TRIAL1/1ST_READ.BIN; RB=$G/1097-T42201M-RAYBLADE/1ST_READ.BIN
SEN=$G/1102-T38805M-SENGOKUTURB-FID/1ST_READ.BIN; PAC=$G/765-T1404N-MS-PAC-MAN-MAZE-MADNESS/1ST_READ.BIN
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
LK="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1"
C12=${C:0:12}
echo "B $B; U $U; code commit $C; build $C12"
echo "build inputs changed from B to U: $(git diff --name-only $B $U -- include src Makefile* | tr '\n' ' ')"
echo "build inputs changed from CODE to U: $(git diff --name-only $C $U -- include src Makefile* | wc -l)"
readers() { t=$1; cd $R/wt$t
  step $t-control $LK BUILD_ID=116aa23527c4 BUILD=build/control build/control/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/control/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers U
echo "delivered low-keep 116aa23527c4: 43bc1b89ed6928e90322ba5993daa675ae27e0a0ab12638e80a7ca0d7a363031"
cd $R/wtU
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step objects-control python3 $EV/cdda-b2-round-1/objcmp.py $R/wtB/build/control build/control
tail -3 $L/objects-control.log
# The six start-up-fix readers, rebuilt by their tool from U; they must equal the delivered 116aa23527c4 six.
rm -rf $R/six
step six bash -c "source .deps/kos/environ.sh; python3 tools/build_startup_fixes.py $R/six --revision $U"
for f in $(ls $R/six/release/*.kui 2>/dev/null); do echo "six $(sha256sum $f | sed "s|$R/||")"; done
# The new reader.
step U-new $LK BUILD_ID=$C12 BUILD=build/new build/new/retail-toy-test-105.kui
sha256sum build/new/retail-toy-test-105.kui; stat -c '%s bytes' build/new/retail-toy-test-105.kui
python3 tools/runtime_package.py verify build/new/retail-toy-test-105.kui
step objects-new python3 $EV/cdda-b2-round-1/objcmp.py build/control build/new
tail -14 $L/objects-new.log
# Room and stack (E1's stop rule: the linked worker's .data must stay at AC10CA60).
for d in build/control build/new; do m=$d/native-worker.map
  echo "$d: text $(grep -E '^\.text +0x' $m | tr -s ' ' | cut -d' ' -f2-3) rodata $(grep -E '^\.rodata +0x' $m | tr -s ' ' | cut -d' ' -f2-3) data $(grep -E '^\.data +0x' $m | tr -s ' ' | cut -d' ' -f2) bss $(grep -E '^\.bss +0x' $m | tr -s ' ' | cut -d' ' -f2-3) stack $(grep -E '^\.stack +0x' $m | tr -s ' ' | cut -d' ' -f2-3)"; done
for d in build/control build/new; do echo "$d stage end: $(sh-elf-nm $d/stage.elf | grep ' __retail_stage_bss_end$' | cut -c1-8)"; done
step stack-control python3 $EV/cdda-unreal-round-2/stack_depth.py build/control
step stack-new python3 $EV/cdda-unreal-round-2/stack_depth.py build/new
for f in stack-control stack-new; do echo "$f: $(tail -2 $L/$f.log | tr "\n" " ")"; done
# The heap rows of the earlier rounds, on the new reader and the control. The 2.01 hook's negative control is
# the new recipe without TOY_HEAP_V201 (tests/test_native_heap_restart.py, KUI_V201_CONTROL_BUILD).
step U-nov201 ${LK/TOY_HEAP_V201=1 /} BUILD_ID=$C12 BUILD=build/nov201 build/nov201/retail-toy-test-105.kui
step restart-test-new env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$UTDC KUI_V201_STARTUP=$PAC KUI_V201_CONTROL_BUILD=build/nov201 KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_restart.py -v
step restart-test-control env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$UTDC KUI_V201_STARTUP=$PAC KUI_V201_CONTROL_BUILD=build/nov201 KUI_HEAP_RESTART_BUILD=build/control python3 tests/test_native_heap_restart.py -v
step start-test-new env KUI_DORAEMON_STARTUP=$DOR KUI_RAYBLADE_TRIAL_STARTUP=$RBT KUI_RAYBLADE_STARTUP=$RB KUI_SENGOKU_STARTUP=$SEN KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_start.py -v
step routine-test-new env KUI_HEISEI_STARTUP=$HEI KUI_SPECOPS_US_STARTUP=$SPO KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_routine.py -v
step driver-restart env KUI_SD_US_STARTUP=$SDU KUI_SD_E_STARTUP=$SDE KUI_SD_J_STARTUP=$SDJ make -f Makefile.vmu-native-toy-suite BUILD=$R/host-s native-driver-restart-host-tests
for t in restart-test-new restart-test-control start-test-new routine-test-new; do
  echo "$t: $(grep -E '^(Ran|OK|FAILED)' $L/$t.log | tr '\n' ' ') skipped $(grep -c 'skipped' $L/$t.log)"; done
# The standing host tests.
step heap-tests make -f Makefile.vmu-heap-test BUILD=$R/host-heap test
step placement make -f Makefile.vmu-native-compat BUILD=$R/host-compat native-placement-host-tests
step prearm make -f Makefile.vmu-native-compat BUILD=$R/host-compat native-crt-prearm-host-tests
step exit-rules sh tests/run_native_exit_rules.sh $R/host-exit-rules
grep -h "checks passed\|passed" $L/exit-rules.log | tail -3
step launch-check make test-games-native-cache
step hints make test-games-native-cache-hint
# The standing checks on the new reader.
step route-new make test-games-native-cdda-route CDDA_READER_MODULE=$R/wtU/build/new/retail-toy-test-105.kui
step vga-new python3 tools/check_native_test_vga.py build/new
step game-vga make test-game-vga
step putback-new python3 tests/test_stage_hook_putback.py --build build/new
step tv60-new python3 tests/test_stage_tv60.py --build build/new
step memfit-new python3 tests/test_stage_memory_fit.py --build build/new
step lowkeep-new python3 tests/test_stage_low_keep.py --build build/new
step startup-admission python3 tests/test_startup_fixes_admission.py $R/six --gui $U
cat $L/startup-admission.log
for f in vga-new putback-new tv60-new memfit-new lowkeep-new; do echo "$f: $(tail -1 $L/$f.log)"; done
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_HEAP_V201_ALLOWED=1 -DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1 -I include $EV/cdda-bd-round/xrl.c -o $R/xrl && $R/xrl build/new/retail-toy-test-105.kui"
cat $L/xrl.log
step xrl-control bash -c "$R/xrl --control $R/wtB/build/control/retail-toy-test-105.kui"
cat $L/xrl-control.log
step stage-distribution python3 tests/test_stage_distribution.py
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
