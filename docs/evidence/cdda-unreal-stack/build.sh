#!/bin/bash
# UT stack fix (docs/cdda-unreal-stack.md): every build and check in clean worktrees.
# U = the code commit, B = the commit before it (3811ff0d). The CD music recipe without the switch is
# built at b3fd7835b486's label in both; U's copy is the control for the new test. usage: build.sh CODE_COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/ut/fix2; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
for p in "U $1" "B 3811ff0d"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1"
readers() { t=$1; cd $R/wt$t
  step $t-cdda $CDDA BUILD_ID=b3fd7835b486 BUILD=build/cdda build/cdda/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B; rm -rf $R/wtB/build
readers U
echo "delivered CD music reader: $(sha256sum $EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui | cut -c1-64)"
cd $R/wtU; C=$(git rev-parse HEAD); B12=${C:0:12}
echo "commit $C; build $B12; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step U-top $CDDA TOY_TOP_STACK=1 BUILD_ID=$B12 BUILD=build/top build/top/retail-toy-test-105.kui
sha256sum build/top/retail-toy-test-105.kui
step top-test python3 tests/test_native_top_stack.py --build build/top --control build/cdda
step putback-top python3 tests/test_stage_hook_putback.py --build build/top
step putback-control python3 tests/test_stage_hook_putback.py --build build/cdda
step tv60-top python3 tests/test_stage_tv60.py --build build/top
step vga-top python3 tools/check_native_test_vga.py build/top
step game-vga make test-game-vga
step route-top make test-games-native-cdda-route CDDA_READER_MODULE=$R/wtU/build/top/retail-toy-test-105.kui
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl build/top/retail-toy-test-105.kui"
step objects python3 $EV/cdda-b2-round-1/objcmp.py build/cdda build/top
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
