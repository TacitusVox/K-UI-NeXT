#!/bin/bash
# Option A2's K-UI and its checks in a fresh clean worktree of the code commit (wtD); the installed K-UI f7ed1419c4bc
# rebuilt in wtI for the object comparison.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
R=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/a2; L=$R/logs
EV=/home/user/K-UI-NeXT/docs/evidence
mkdir -p $L; cd /home/user/K-UI-NeXT
git worktree add --detach $R/wtD 0d54cb6e >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
git worktree add --detach $R/wtI f7ed1419 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtI/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
step gui-verify python3 tools/runtime_package.py verify runtime.kui
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
cd $R/wtI; rm -rf build runtime.kui
step installed-gui-build bash tools/build_distribution_gui.sh --candidate
step installed-gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id f7ed1419c4bc
cd $R/wtD
step objects python3 $EV/cdda-b2-round-1/objcmp.py $R/wtI/build/dc build/dc
sha256sum runtime.kui boot.kui $R/wtI/runtime.kui $EV/cdda-data-word-round-2/kui-runtime-f7ed1419c4bc.kui
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
