#!/bin/bash
# Round D-1: the delivered commit's K-UI and its checks, in a fresh clean worktree (wtD); the installed K-UI
# f6210a1bc96f rebuilt in wtI for the object comparison. usage: gui.sh DELIVERED_COMMIT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; R=$S/d1b; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
READER=$EV/cdda-unreal-round-3/retail-native-cdda-1d6ac3d0ead4.kui
cd /home/user/K-UI-NeXT
for p in "D $1" "I f6210a1bc96f711f424ff6ce961b8b9d166ffc2b"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
step gui-receipt cat build/kui-runtime.compile.json
step layout-strings bash -c "grep -c -a -e \"layout rule D2 1\" -e \"Native reader: layout rule\" runtime.kui"
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host sh tests/run_native_exit_rules.sh $R/host-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-installed-reader make test-games-native-cdda-route CDDA_READER_MODULE=$READER
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl $READER"
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id f6210a1bc96f
cd $R/wtD
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-d1-round/kui-runtime-f6210a1bc96f.kui
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
