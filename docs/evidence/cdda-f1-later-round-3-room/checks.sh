#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, the room study: the host checks of round 1b's gui.sh that take the packaged K-UI or its
# build, run on one worktree after measure.sh. Each step's log goes to OUT/<name>.log.
#   gui-verify      runtime_package.py verify runtime.kui (and boot.kui)
#   stage-output    stage_distribution.py --output (the non-GUI software)
#   verify-gui      stage_distribution.py --verify-gui runtime.kui --stage (reads the packaged K-UI's bytes)
#   route-synthetic make test-games-native-cdda-route
#   route-packaged  make test-games-native-cdda-route with the CD music reader ccc4bb8af0f3 and the CART reader
#                   be05b52800ec (the evidence copies)
#   game-vga        make test-game-vga
# usage: checks.sh WORKTREE OUT
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
EV=/home/user/K-UI-NeXT/docs/evidence
GEN=$EV/cdda-f1-later-round-1b/retail-native-cdda-ccc4bb8af0f3.kui
CART=$EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui
cd "${1:?worktree}" || exit 1; L=$(readlink -f "${2:?out}"); mkdir -p "$L"
step() { name=$1; shift; "$@" > "$L/$name.log" 2>&1; rc=$?; [ $rc = 0 ] && echo "ok   $name" || echo "FAIL $name (exit $rc)"; }
echo "worktree $(pwd); HEAD $(git rev-parse --short=12 HEAD); runtime.kui $(sha256sum < runtime.kui | cut -c1-64)"
step gui-verify bash -c 'python3 tools/runtime_package.py verify runtime.kui && python3 tools/runtime_package.py verify boot.kui'
STAGE=$(mktemp -d "$L/stage.XXXXXX")
step stage-output python3 tools/stage_distribution.py --output "$STAGE"
step verify-gui python3 tools/stage_distribution.py --verify-gui runtime.kui --stage "$STAGE"
rm -rf "${L:?}/$(basename "${STAGE:?}")"
step route-synthetic make test-games-native-cdda-route
step route-packaged make test-games-native-cdda-route CDDA_READER_MODULE=$GEN CDDA_CART_MODULE=$CART
step game-vga make test-game-vga
