#!/bin/bash
# Round D-1 (docs/cdda-groups-c-d-study.md, "Round D-1: the written spec"), host check 5: every reader built from
# the round's source is byte-identical to its accepted build. In clean worktrees: B = before the round, C = the
# round's code (rule D1's commit). The CD music reader's recipe at its delivered label 1d6ac3d0ead4, the installed
# New f8807cb16561, Test 84's 4abc63b0cc58, the Standard physical reader, and the 24 Windows CE recipes.
# usage: readers.sh BEFORE_COMMIT CODE_COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/d1b; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
B=$(git rev-parse $1); C=$(git rev-parse $2)
for p in "B $B" "C $C"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
readers() { t=$1; cd $R/wt$t
  echo "$t $(git rev-parse HEAD); worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
  step $t-cdda $CDDA BUILD_ID=1d6ac3d0ead4 BUILD=build/cdda build/cdda/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers C
echo "delivered CD music reader 1d6ac3d0ead4: $(sha256sum $EV/cdda-unreal-round-3/retail-native-cdda-1d6ac3d0ead4.kui | cut -c1-64)"
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtC $R/ce"
tail -3 $L/ce-compare.log
cd $R/wtC; echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
