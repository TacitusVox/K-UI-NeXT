#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Round 3, groups B and D (docs/cdda-groups-b-d-after-e1-study.md, "The spec"): the round's K-UI and its checks
# in a fresh clean worktree (wtD); the installed K-UI 2ef39f4e2f3c rebuilt in wtI for the object comparison
# (it must give its delivered bytes, 2537a045...). From E1's docs/evidence/cdda-e1-round/gui.sh.
# usage: gui.sh COMMIT NEW_READER.kui
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/bdr/gui; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
READER=$(readlink -f $2)
cd /home/user/K-UI-NeXT
for p in "D $1" "I 2ef39f4e2f3c15a50a6e04d36e649d839ee41f9b"; do set -- $p
  [ -d $R/wt$1 ] || git worktree add --detach $R/wt$1 $2 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wt$1/.deps; done
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step check-gui-lines python3 tools/check_gui_lines.py
tail -3 $L/check-gui-lines.log
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
cat $L/gui-verify.log
step rule-strings bash -c "grep -c -a -e 'layout rule D3 1' -e 'layout rule D4 1' -e 'Native reader: layout rule %s' runtime.kui"
cat $L/rule-strings.log
step decoder-flags bash -c "grep -E 'games_retail\.(c|o)' $L/gui-build.log | grep -c -- '-DKUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED=1'"
cat $L/decoder-flags.log
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host sh tests/run_native_exit_rules.sh $R/host-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-new-reader make test-games-native-cdda-route CDDA_READER_MODULE=$READER
tail -4 $L/route-new-reader.log
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 2ef39f4e2f3c
cd $R/wtD
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
tail -25 $L/objects.log
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui
echo "delivered 2ef39f4e2f3c runtime.kui: 2537a045c3979cc793d5faa780b05f35461276b5d421c7e59c09f2345426c0f6"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
