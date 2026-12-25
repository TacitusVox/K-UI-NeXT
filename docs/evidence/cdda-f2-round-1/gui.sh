#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 round 1 and F-2 round 1 together (docs/cdda-f1-pool-table.md 7.6 checks 5 and 9;
# docs/cdda-f2-handover-spec.md 5.6 checks 3 and 7): the one K-UI and its checks in a fresh clean worktree
# (wtD); the installed K-UI 1ea24df141e9 rebuilt in wtI from its commit (it must give its delivered bytes,
# docs/evidence/cdda-bd-round/kui-runtime-1ea24df141e9.kui). From round 3's docs/evidence/cdda-bd-round/gui.sh.
# usage: SCRATCH=... gui.sh COMMIT READER.kui
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
READER=$(readlink -f $2)
cd /home/user/K-UI-NeXT
for p in "D $1" "I 1ea24df141e9f7fa6c33e6e7444d567a5be1fcca"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step check-gui-lines python3 tools/check_gui_lines.py
tail -4 $L/check-gui-lines.log
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
cat $L/gui-verify.log
step switch-flags bash -c "grep -E 'games_retail\.(c|o)' $L/gui-build.log | grep -- '-DKUI_NATIVE_START_ROWS=1' | grep -c -- '-DKUI_NATIVE_DIRECT_START=1'"
cat $L/switch-flags.log
step new-strings bash -c "grep -c -a -e 'Native reader: reviewed start-up pool' -e 'start-up pool row 1' -e 'starting %s' runtime.kui"
cat $L/new-strings.log
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
tail -3 $L/verify-gui.log
step exit-rules-make make test-native-exit-rules
tail -1 $L/exit-rules-make.log
step launch-check make test-games-native-cache
tail -1 $L/launch-check.log
step direct-table make test-native-direct-start
tail -1 $L/direct-table.log
step route-reader make test-games-native-cdda-route CDDA_READER_MODULE=$READER
tail -1 $L/route-reader.log
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 1ea24df141e9
cd $R/wtD
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-bd-round/kui-runtime-1ea24df141e9.kui
cmp $R/wtI/runtime.kui $EV/cdda-bd-round/kui-runtime-1ea24df141e9.kui && echo "1ea24df141e9 rebuilt from its commit = delivered bytes"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
