#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 round 1, docs/cdda-f1-pool-table.md 7.6 check 8 (and F-2 round 1, docs/cdda-f2-handover-spec.md 5.6,
# the same comparison): other readers keep their bytes. Each reader is rebuilt in clean worktrees of BEFORE
# and AFTER by round 3's recipes (docs/evidence/cdda-bd-round/build.sh):
#   the CD music reader 2169b7ca8619 (the low-keep recipe at its label: must give a53928f7...8b35b8da in both),
#   the installed dual f8807cb16561, the Test 84 dual, the physical root, and the 24 Windows CE recipes
#   (docs/evidence/cdda-b2-round-1/ce_compare.py). BEFORE and AFTER must give the same bytes for each.
# usage: SCRATCH=... readers.sh BEFORE AFTER NAME
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/readers-$3; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/.claude/worktrees/dfdiag/docs/evidence
cd /home/user/K-UI-NeXT/.claude/worktrees/dfdiag
B=$(git rev-parse $1); A=$(git rev-parse $2)
for p in "B $B" "A $A"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
LK="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1"
echo "BEFORE $B; AFTER $A"
echo "build inputs changed: $(git diff --name-only $B $A -- include src Makefile* | tr '\n' ' ')"
readers() { t=$1; cd $R/wt$t
  step $t-cdda $LK BUILD_ID=2169b7ca8619 BUILD=build/cdda build/cdda/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers A
echo "delivered CD music reader 2169b7ca8619: a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da"
echo "packaged:  $(sha256sum < $EV/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui)"
cmp $R/wtB/build/cdda/retail-toy-test-105.kui $EV/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui && echo "BEFORE CD music reader = packaged bytes"
cmp $R/wtA/build/cdda/retail-toy-test-105.kui $EV/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui && echo "AFTER CD music reader = packaged bytes"
cut -d' ' -f1 $L/B-readers.sha256 > $L/B.h; cut -d' ' -f1 $L/A-readers.sha256 > $L/A.h
cmp $L/B.h $L/A.h && echo "readers: BEFORE = AFTER for all four"
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtA $R/ce"
tail -1 $L/ce-compare.log
echo "worktree changes after: B $(git -C $R/wtB status --porcelain --untracked-files=no | wc -l) A $(git -C $R/wtA status --porcelain --untracked-files=no | wc -l)"
echo done
