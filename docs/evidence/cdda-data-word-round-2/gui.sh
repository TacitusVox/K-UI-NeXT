#!/bin/bash
# The delivered commit's K-UI and its checks, in a fresh clean worktree (wtD); the installed K-UI rebuilt in wtI.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
R=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/b2r2; L=$R/logs
EV=/home/user/K-UI-NeXT/docs/evidence
cd /home/user/K-UI-NeXT; git worktree add --detach $R/wtD f7ed1419 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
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
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host make test-native-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-installed-reader make test-games-native-cdda-route CDDA_READER_MODULE=$EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui
step xrl bash -c "cc -std=c11 -O2 -Wall -DKUI_NATIVE_DATA_WORD_PROOF=1 -I include $EV/cdda-data-word-round-2/xrl.c -o $R/xrl && $R/xrl $EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui"
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id f178e0bc09d5
cd $R/wtD
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-b2-round-1/kui-runtime-f178e0bc09d5.kui
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
