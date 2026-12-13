#!/bin/bash
# Early SDK round 1: the K-UI of the delivered commit and its check-8 parts, in a fresh clean worktree (wtD).
# From the E1 round's gui.sh, without the installed K-UI's object comparison (not in this round's spec).
# usage: SCRATCH=<dir> gui.sh COMMIT NEW_READER.kui BASE_TREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
EV=/home/user/K-UI-NeXT/docs/evidence/cdda-early-sdk-round-1
READER=$(readlink -f $2); BASE=$(readlink -f $3)
cd /home/user/K-UI-NeXT
[ -d $R/wtD ] || git worktree add --detach $R/wtD $1 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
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
# The new key text and log line (spec 3.4) are in the image.
step rule-strings bash -c "grep -c -a -e 'controller pd 1.09 1' -e 'Native reader: controller pd 1.09' runtime.kui"
cat $L/rule-strings.log
# The switches' reach (spec 3.4): DISCOVERY on the four objects only, DIGEST_REUSE on pd109.o, ALLOWED on
# games_retail.o only; EARLY_SDK on every object.
# (Run of 13 December: this step's first form counted KOS library compiles and missed pd109.c in its pattern;
# outputs/check8-switch-reach.txt is the corrected count over the same gui-build.log, made by this form.)
step switch-reach bash -c "k=\$(grep -E -- ' -DKUI_BUILD_ID=' $L/gui-build.log | grep -E -- ' -c ')
  echo K-UI compiles: \$(echo \"\$k\" | wc -l), with EARLY_SDK=1: \$(echo \"\$k\" | grep -c -- '-DKUI_NATIVE_EARLY_SDK=1')
  echo discovery: \$(echo \"\$k\" | grep -- '-DKUI_NATIVE_EARLY_SDK_DISCOVERY=1' | grep -oE '[A-Za-z0-9_/.-]+[.]c( |\$)' | tr '\n' ' ')
  echo allowed: \$(echo \"\$k\" | grep -- '-DKUI_NATIVE_EARLY_SDK_ALLOWED=1' | grep -oE '[A-Za-z0-9_/.-]+[.]c( |\$)' | tr '\n' ' ')
  echo digest-reuse on pd109: \$(echo \"\$k\" | grep 'vmu_native_discovery_pd109[.]c' | grep -c -- '-DKUI_GUI_DIGEST_REUSE=1')"
cat $L/switch-reach.log
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
step exit-rules-host sh tests/run_native_exit_rules.sh $R/host-exit-rules
step route-synthetic make test-games-native-cdda-route
step route-new-reader make test-games-native-cdda-route CDDA_READER_MODULE=$READER
step native-route python3 tests/test_games_native_route.py
step witness python3 tests/test_games_native_witness.py
tail -4 $L/witness.log
step witness-base bash -c "cd $BASE && python3 tests/test_games_native_witness.py"
tail -4 $L/witness-base.log
step witness-pins python3 -I $EV/witness_pins.py $BASE .
sha256sum runtime.kui boot.kui
cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
