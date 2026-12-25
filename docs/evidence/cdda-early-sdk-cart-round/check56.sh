#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Early SDK CART fix (docs/cdda-early-sdk-cart-spec.md 4.2), checks 5 and 6, linked. Run in a clean worktree (REPO) at
# the reader-inputs commit or later; BUILD is the new reader's build folder (build.sh new: build/cart-new).
# 5: make test-game-vga; the VGA catalog and handoff in the new module (tools/check_native_test_vga.py).
# 6: runtime_package verify on the new module; K-UI daa1ec0316e1's admission: --verify-gui of its packaged bytes
#    against the staged non-GUI software, and the CD music route admission of the exact new module by K-UI's
#    production code (make test-games-native-cdda-route CDDA_READER_MODULE=...); check_gui_lines --installed-has c0f17b54.
# usage: REPO=... check56.sh BUILD OUT
R=${REPO:?clean worktree}; B=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O
EV=/home/user/K-UI-NeXT/docs/evidence; GUI=$EV/cdda-early-sdk-round-1/kui-runtime-daa1ec0316e1.kui
cd "$R" || exit 1; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
run() { echo "\$ $*"; "$@" 2>&1; echo rc=$?; }
echo "worktree $(git rev-parse HEAD), changes: $(git status --porcelain --untracked-files=no | wc -l); reader $(sha256sum < $B/retail-toy-test-105.kui | cut -c1-64)"
{ run make test-game-vga; run python3 tools/check_native_test_vga.py $B; } > $O/check5-vga.txt
{ run python3 tools/runtime_package.py verify $B/retail-toy-test-105.kui
  echo "K-UI $(sha256sum < $GUI | cut -c1-64) (daa1ec0316e1, round 1's evidence copy)"
  run python3 tools/runtime_package.py verify $GUI
  S=$(mktemp -d); run python3 tools/stage_distribution.py --output $S
  run python3 tools/stage_distribution.py --verify-gui $GUI --stage $S; rm -rf "${S:?}"
  run make test-games-native-cdda-route CDDA_READER_MODULE=$B/retail-toy-test-105.kui
  run python3 tools/check_gui_lines.py --installed-has c0f17b54; } > $O/check6-admission.txt
grep -h '^rc=\|^\$' $O/check5-vga.txt $O/check6-admission.txt
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
