#!/bin/bash
# The RAM-map reader with the LOW row (docs/cdda-speed-devils-ram-map.md, The build):
# every build and check in clean worktrees. U = the code commit, B = the commit before it.
# In both: the installed standalone's recipe at its label e5af01888606, the CD music reader
# 8e900dc4b1a8, the installed New f8807cb16561, Test 84's 4abc63b0cc58, the Standard physical
# reader and the 24 Windows CE recipes; each must be the same in B and U. The RAM-map recipe
# without LOW is tried in both. U's LOW build is made at its own label.
# usage: build.sh CODE_COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/rml; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
U=$(git rev-parse $1); B=$(git rev-parse $1^)
for p in "U $U" "B $B"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1"
readers() { t=$1; cd $R/wt$t
  step $t-standalone make -f Makefile.native-standalone-general BUILD_ID=e5af01888606 BUILD=build/cmp-standalone build/cmp-standalone/retail-native-standalone.kui
  step $t-cdda $CDDA BUILD_ID=8e900dc4b1a8 BUILD=build/cmp-cdda build/cmp-cdda/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  step $t-ram-map-base make -f Makefile.native-standalone-ram-map BUILD_ID=e5af01888606 BUILD=build/cmp-ram-map build/cmp-ram-map/retail-native-standalone.kui
  grep -h "overlaps\|bss_end = " $L/$t-ram-map-base.log build/cmp-ram-map/resident-sci.map 2>/dev/null | sed "s/^/$t ram-map-base: /" | tr -s ' ' | head -3
  (sha256sum build/cmp-standalone/retail-native-standalone.kui build/cmp-standalone/resident-sci.bin build/cmp-standalone/stage.bin \
     build/cmp-cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui \
     $(find build -name retail-physical.kui)) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B
readers U
echo "delivered CD music reader 8e900dc4b1a8: $(sha256sum $EV/cdda-d1-s/retail-native-cdda-8e900dc4b1a8.kui | cut -c1-64)"
echo "installed standalone resident-sci.bin (docs/evidence/startup-fixes-round-1/package-INVENTORY.json): 240fdcbdab1edcad9e17bf0e525399d9d910629d25e6032ca3e24078e204d7ab"
cd $R/wtU; B12=${U:0:12}
echo "commit $U; build $B12; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step U-low make -f Makefile.native-standalone-ram-map-low BUILD_ID=$B12 BUILD=build/low build/low/retail-native-standalone.kui
sha256sum build/low/retail-native-standalone.kui build/low/resident-sci.bin build/low/stage.bin
python3 tools/runtime_package.py verify build/low/retail-native-standalone.kui
for d in build/cmp-standalone build/low; do echo "$d: $(grep -E '__retail_resident_binary_end = |__retail_resident_bss_end = |__retail_hook_stack_bottom = ' $d/resident-sci.map | tr -s ' ' | cut -d' ' -f2,3 | tr '\n' ' ')"; done
step host-test make -f Makefile.native-standalone-ram-map-low BUILD_ID=$B12 BUILD=build/low ram-map-host-tests
tail -2 $L/host-test.log
step decoder-test python3 tests/test_decode_native_ram_map.py -v
step vga-low python3 $EV/cdda-speed-devils-ram-map/vga_standalone.py build/low
step vga-standalone python3 $EV/cdda-speed-devils-ram-map/vga_standalone.py build/cmp-standalone
step game-vga make test-game-vga
mkdir -p $R/ce
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtU $R/ce"
tail -2 $L/ce-compare.log
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
