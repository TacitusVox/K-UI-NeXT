#!/bin/bash
# Round 2: every build and check, in clean worktrees: A = the delivered commit, B = before the round, I = installed K-UI.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/b2r2; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT
for p in "A 2f309e8ffb1d" "B d136490b" "I f178e0bc09d5"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
SW="$(cat $EV/cdda-edc-study-2026-12-05/switches.txt)"
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 BUILD_ID=b3fd7835b486"
readers() { t=$1; cd $R/wt$t
  step $t-cdda $CDDA BUILD=build/cdda build/cdda/retail-toy-test-105.kui
  step $t-dual-installed make -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/cmp-installed build/cmp-installed/retail-native-dual.kui
  step $t-dual-t84 make -f Makefile.vmu-native-background-compact BUILD_ID=4abc63b0cc58 BUILD=build/cmp-t84 build/cmp-t84/retail-native-dual.kui
  step $t-physical bash -c 'source .deps/kos/environ.sh; make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'
  sha256sum build/cdda/retail-toy-test-105.kui build/cmp-installed/retail-native-dual.kui build/cmp-t84/retail-native-dual.kui $(find build -name retail-physical.kui) > $L/$t-readers.sha256
  sed "s/^/$t /" $L/$t-readers.sha256; }
readers B; readers A
cd $R/wtA; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step ce-compare bash -c "source .deps/kos/environ.sh; python3 $EV/cdda-b2-round-1/ce_compare.py $R/wtB $R/wtA $R/ce"
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
step gui-receipt cat build/kui-runtime.compile.json
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host make test-native-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-installed-reader make test-games-native-cdda-route CDDA_READER_MODULE=$EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl $EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui"
cd $R/wtI; step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id f178e0bc09d5
cd $R/wtA
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-b2-round-1/kui-runtime-f178e0bc09d5.kui
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
