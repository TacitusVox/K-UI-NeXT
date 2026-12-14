#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, check 1 (docs/cdda-f1-later-round-3-spec.md 0, 5): round 1b's accepted pair rebuilt by
# its recipes in a clean worktree at 8eec1e9b: the reader by round 1b's build.sh new ccc4bb8af0f3, K-UI by
# docs/gui-lines.md's recipe with --build-id 8eec1e9b3db7.
# usage: check1.sh BASE_WORKTREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$(readlink -f ${1:?}); HERE=$(cd "$(dirname "$0")" && pwd)
cd $B; echo "# check 1: the base rebuilt in a clean worktree at $(git rev-parse HEAD) (worktree changes: $(git status --porcelain --untracked-files=no | wc -l))"
REPO=$B bash $HERE/../cdda-f1-later-round-1b/build.sh new ccc4bb8af0f3 > $B/reader-build.log 2>&1 || echo "reader build failed"
echo "reader (round 1b's build.sh new ccc4bb8af0f3):"
sha256sum build/f2-new/retail-toy-test-105.kui
echo "recorded: 815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267"
cmp build/f2-new/retail-toy-test-105.kui $HERE/../cdda-f1-later-round-1b/retail-native-cdda-ccc4bb8af0f3.kui && echo "PASS reader = delivered ccc4bb8af0f3" || echo "FAIL reader differs"
bash tools/build_distribution_gui.sh --candidate > $B/gui-build.log 2>&1 || echo "gui build failed"
python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 8eec1e9b3db7 > $B/gui-package.log 2>&1 || echo "gui package failed"
echo "K-UI (build_distribution_gui.sh --candidate; runtime_package.py --build-id 8eec1e9b3db7):"
sha256sum < runtime.kui
echo "recorded: 52ca41c5724d2ac09ba7fe2143361cd1b00cccafab85b3183350460c1c79038d"
cmp runtime.kui $HERE/../cdda-f1-later-round-1b/kui-runtime-8eec1e9b3db7.kui && echo "PASS K-UI = delivered 8eec1e9b3db7" || echo "FAIL K-UI differs"
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
