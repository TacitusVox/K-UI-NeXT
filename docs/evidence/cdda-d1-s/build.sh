#!/bin/bash
# Fix S (docs/cdda-d1-spec-s-h1.md 2.8): every build and check in clean worktrees.
# U = the code commit, B = the commit before it. In both, the CD music recipe without
# TOY_DRIVER_RESTART is built at 1d6ac3d0ead4's label: both must equal the delivered bytes.
# U's new module (with TOY_DRIVER_RESTART=1) is built at its own label.
# usage: build.sh CODE_COMMIT UT_PAL_1ST_READ UT_US_UTDC SD_US SD_E SD_J
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/s/wt; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
U=$(git rev-parse $1); B=$(git rev-parse $1^); PAL=$2; US=$3; SDU=$4; SDE=$5; SDJ=$6
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
readers() { t=$1; cd $R/wt$t
  step $t-control $CDDA BUILD_ID=1d6ac3d0ead4 BUILD=build/control build/control/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/control/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
cd $R/wtB && find build -mindepth 1 -maxdepth 1 ! -name control -exec rm -rf {} +
readers U
echo "delivered CD music reader 1d6ac3d0ead4: $(sha256sum $EV/cdda-unreal-round-3/retail-native-cdda-1d6ac3d0ead4.kui | cut -c1-64)"
cd $R/wtU; B12=${U:0:12}
echo "commit $U; build $B12; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step U-new $CDDA TOY_DRIVER_RESTART=1 BUILD_ID=$B12 BUILD=build/new build/new/retail-toy-test-105.kui
sha256sum build/new/retail-toy-test-105.kui
for d in build/control build/new; do echo "$d: $(grep -B1 '__vmu_native_worker_bss_end = \.' $d/native-worker.map | head -1 | tr -s ' ') text $(sed -n '/^\.text  /p' $d/native-worker.map | tr -s ' ' | cut -d' ' -f2-3) data $(sed -n '/^\.data /p' $d/native-worker.map | tr -s ' ' | cut -d' ' -f2)"; done
step restart-test env KUI_UT_PAL_STARTUP=$PAL KUI_UT_US_STARTUP=$US KUI_HEAP_RESTART_BUILD=build/new python3 tests/test_native_heap_restart.py -v
step free-differential make -f Makefile.vmu-native-compat native-heap-restart-free-host-tests BUILD=build/host
step lifetime-prepared make -f Makefile.vmu-native-compat native-lifetime-prepared-host-tests BUILD=build/host
# test_native_top_stack.py wants the recipe without TOY_TOP_STACK as its control: b3fd7835b486's.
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
step objects python3 $EV/cdda-b2-round-1/objcmp.py build/control build/new
step stack-control python3 $EV/cdda-unreal-round-2/stack_depth.py build/control
step stack-new python3 $EV/cdda-unreal-round-2/stack_depth.py build/new
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
# The tests commit (after U): the host and linked models, from the branch head.
cd /home/user/K-UI-NeXT
step driver-restart env KUI_SD_US_STARTUP=$SDU KUI_SD_E_STARTUP=$SDE KUI_SD_J_STARTUP=$SDJ make -f Makefile.vmu-native-toy-suite BUILD=$R/host-s native-driver-restart-host-tests
echo done
