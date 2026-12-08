#!/bin/bash
# Fix A (docs/cdda-fix-a-spec.md section 3): every build and check in clean worktrees.
# B = the branch before commit 1 (73acbaba: build inputs equal H1's c542d3ee); U = after commit 3.
# Recipe: H1's ($FIVEB TOY_HEAP_ROUTINE=1, docs/evidence/cdda-h1/build.sh).
# 1 control: B at H1's label gives H1's delivered bytes. 2 one word: U at H1's label differs from
# the control only in place()'s literal. 3 the new reader at commit 1's label. 4 room and stack.
# 5 the other readers the same in B and U. 8 linked checks on the new reader.
# usage: build.sh CODE_COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/fixa/wt; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
C=$(git rev-parse $1); U=$(git rev-parse HEAD); B=$(git rev-parse 73acbaba)
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
H1="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1"
B12=${C:0:12}
echo "B $B; U $U; code commit $C; build $B12"
echo "build inputs changed from c542d3ee to B: $(git diff --name-only c542d3ee $B -- include src Makefile* tools/runtime_package.py | wc -l)"
echo "build inputs changed from B to U: $(git diff --name-only $B $U -- include src Makefile* | tr '\n' ' ')"
readers() { t=$1; cd $R/wt$t
  step $t-h1label $H1 BUILD_ID=c542d3eebd59 BUILD=build/h1label build/h1label/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  (sha256sum build/h1label/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers U
echo "delivered H1 c542d3eebd59: $(sha256sum $EV/cdda-h1/retail-native-cdda-c542d3eebd59.kui | cut -c1-64)"
cd $R/wtU
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
# Check 2: U at H1's label against B's control.
echo "== check 2: U at H1's label against the control"
for f in $(cd $R/wtB/build/h1label && ls *.bin); do
  if cmp -s $R/wtB/build/h1label/$f build/h1label/$f; then echo "same     $f"; else echo "DIFFERS  $f: $(cmp -l $R/wtB/build/h1label/$f build/h1label/$f | wc -l) bytes"; cmp -l $R/wtB/build/h1label/$f build/h1label/$f | head -4; fi; done
step objects-h1label python3 $EV/cdda-b2-round-1/objcmp.py $R/wtB/build/h1label build/h1label
tail -5 $L/objects-h1label.log
# Check 3: the new reader.
step U-new $H1 BUILD_ID=$B12 BUILD=build/new build/new/retail-toy-test-105.kui
sha256sum build/new/retail-toy-test-105.kui; stat -c '%s bytes' build/new/retail-toy-test-105.kui
python3 tools/runtime_package.py verify build/new/retail-toy-test-105.kui
# Check 4: room and stack.
for d in $R/wtB/build/h1label build/h1label build/new; do m=$d/native-worker.map
  echo "$d: text $(grep -E '^\.text +0x' $m | tr -s ' ' | cut -d' ' -f2-3) rodata $(grep -E '^\.rodata +0x' $m | tr -s ' ' | cut -d' ' -f2-3) data $(grep -E '^\.data +0x' $m | tr -s ' ' | cut -d' ' -f2) bss $(grep -E '^\.bss +0x' $m | tr -s ' ' | cut -d' ' -f2-3) stack $(grep -E '^\.stack +0x' $m | tr -s ' ' | cut -d' ' -f2-3)"; done
for d in $R/wtB/build/h1label build/new; do echo "$d stage end: $(sh-elf-nm $d/stage.elf | grep ' __retail_stage_bss_end$' | cut -c1-8)"; done
step stack-control python3 $EV/cdda-unreal-round-2/stack_depth.py $R/wtB/build/h1label
step stack-new python3 $EV/cdda-unreal-round-2/stack_depth.py build/new
# Check 8: linked, on the new reader.
step route-new make test-games-native-cdda-route CDDA_READER_MODULE=$R/wtU/build/new/retail-toy-test-105.kui
step vga-new python3 tools/check_native_test_vga.py build/new
step game-vga make test-game-vga
step putback-new python3 tests/test_stage_hook_putback.py --build build/new
step tv60-new python3 tests/test_stage_tv60.py --build build/new
step memfit-new python3 tests/test_stage_memory_fit.py --build build/new
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl build/new/retail-toy-test-105.kui"
step gui-lines python3 tools/check_gui_lines.py --installed-has 618a538c
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
