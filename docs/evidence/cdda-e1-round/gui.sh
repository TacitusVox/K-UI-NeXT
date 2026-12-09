#!/bin/bash
# Rule E1 (docs/cdda-e1-allocator-spec.md sections 5 and 6): the delivered commit's K-UI and its checks, in a
# fresh clean worktree (wtD); the installed K-UI 945f4e0a836c rebuilt in wtI for the object comparison.
# From round D-1's gui.sh. usage: gui.sh DELIVERED_COMMIT NEW_READER.kui
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/e1/gui; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence
READER=$(readlink -f $2)
cd /home/user/K-UI-NeXT
for p in "D $1" "I 945f4e0a836c90bb0c64961689c1048ca247b2b4"; do set -- $p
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
step rule-strings bash -c "grep -c -a -e 'allocator syMalloc 2.01 1' -e 'Native reader: allocator syMalloc 2.01' runtime.kui"
cat $L/rule-strings.log
# KUI_NATIVE_TAIL_HEAP_PROOF in K-UI's decoder (spec 3.1): vmu_native_heap.h makes it 1 where
# KUI_GUI_DIGEST_REUSE is set; the decoder's object must be built with it.
step decoder-flags bash -c "grep -E 'vmu_native_resolution_cache\.(c|o)' $L/gui-build.log | grep -c -- '-DKUI_GUI_DIGEST_REUSE=1'"
cat $L/decoder-flags.log
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host sh tests/run_native_exit_rules.sh $R/host-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-new-reader make test-games-native-cdda-route CDDA_READER_MODULE=$READER
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 945f4e0a836c
cd $R/wtD
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
tail -25 $L/objects.log
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-e1-round/kui-runtime-945f4e0a836c.kui
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
