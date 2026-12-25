#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CART lease: the K-UI of the delivered commit and checks 4 to 8 (docs/cdda-early-sdk-cart-lease-delivery.md),
# in a fresh clean worktree (wtD). From the early-SDK round 1 gui.sh, with this round's checks only.
# usage: SCRATCH=<dir> gui.sh COMMIT TITLE_READER.kui GENERAL_READER.kui
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
S=${SCRATCH:?set SCRATCH to a scratch directory}; R=$S/gui; L=$R/logs; mkdir -p $L
CART=$(readlink -f $2); GEN=$(readlink -f $3)
cd /home/user/K-UI-NeXT
[ -d $R/wtD ] || git worktree add --detach $R/wtD $1 >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $R/wtD/.deps
step() { name=$1; shift; "$@" > $L/$name.log 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
cd $R/wtD; C=$(git rev-parse HEAD); B=${C:0:12}
echo "commit $C; build $B; worktree changes: $(git status --porcelain --untracked-files=no | wc -l)"
echo "title reader $(sha256sum < $CART | cut -c1-64); CD music reader $(sha256sum < $GEN | cut -c1-64)"
# 8: every line's code commits are in this K-UI.
step check-gui-lines python3 tools/check_gui_lines.py
step reader-inputs bash -c 'test "$(python3 tools/stage_distribution.py --print-reader-inputs)" = "$(python3 -c "import json;print(json.load(open(\"config/distribution.json\"))[\"reader_inputs_sha256\"])")"'
step gui-build bash tools/build_distribution_gui.sh --candidate
step gui-package python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id $B
cp runtime.kui boot.kui
# 6: runtime_package verify on the K-UI and the title module; --verify-gui of the K-UI.
step gui-verify python3 tools/runtime_package.py verify runtime.kui
step cart-verify python3 tools/runtime_package.py verify $CART
step gui-receipt cat build/kui-runtime.compile.json
step title-strings bash -c "grep -c -a -e 'retail-native-cdda-cart.kui' -e 'CART lease route 1' -e 'CART lease reader' runtime.kui"
STAGE=$(mktemp -d $L/stage.XXXXXX)
step stage-output python3 tools/stage_distribution.py --output $STAGE
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage $STAGE
# 4: the new reader's host test; K-UI's route test with the synthetic modules (the new cases and the existing ones).
step cart-lease-host make test-native-cart-lease
step route-synthetic make test-games-native-cdda-route
# 7: K-UI's production admission of the packaged bytes: the title module on the title route, 2e92c839c1aa on the
# CD music route (and every other case of the route test with those two modules).
step route-packaged make test-games-native-cdda-route CDDA_READER_MODULE=$GEN CDDA_CART_MODULE=$CART
# 5: make test-game-vga.
step game-vga make test-game-vga
sha256sum runtime.kui boot.kui
cmp runtime.kui boot.kui && echo "boot.kui = runtime.kui"
ls -l runtime.kui
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
echo done
