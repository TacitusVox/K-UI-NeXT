#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 1 (docs/cdda-f1-later-round-2b-spec.md 0 item 9, 5): the base pair from the merge
# of remote Main 12bda8fa, in a clean worktree at the merge commit: A1's reader by this round's build.sh off (A1's
# recipe, label 75805fbde542), which must give A1's bytes; and the merge's own K-UI (Main changes K-UI's code, so it
# cannot be 24e67e824a4c's bytes) by tools/build_distribution_gui.sh --candidate, packaged with the merge's build id,
# with its layout: the code's end and .init's address (spec 0 item 7: .init at 8C220000, one 8 KiB step).
# usage: check1.sh BASE_WORKTREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$(readlink -f ${1:?}); HERE=$(cd "$(dirname "$0")" && pwd)
cd $B; C=$(git rev-parse HEAD); echo "# check 1: the base rebuilt in a clean worktree at $C (worktree changes: $(git status --porcelain --untracked-files=no | wc -l))"
REPO=$B bash $HERE/build.sh off > $B/reader-build.log 2>&1 || echo "reader build failed"
echo "reader (build.sh off: A1's recipe, label 75805fbde542):"
sha256sum build/r2b-off/retail-toy-test-105.kui
echo "recorded (A1): b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd"
cmp build/r2b-off/retail-toy-test-105.kui $HERE/../cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui && echo "PASS reader = delivered 75805fbde542" || echo "FAIL reader differs"
bash tools/build_distribution_gui.sh --candidate > $B/gui-build.log 2>&1 || echo "gui build failed"
python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id ${C:0:12} > $B/gui-package.log 2>&1 || echo "gui package failed"
echo "the merge's own K-UI (build_distribution_gui.sh --candidate; runtime_package.py --build-id ${C:0:12}):"
sha256sum < runtime.kui; ls -l runtime.kui | awk '{print "runtime.kui bytes:",$5}'
echo "24e67e824a4c (round 3, for comparison): $(sha256sum < $HERE/../cdda-f1-later-round-3/kui-runtime-24e67e824a4c.kui | cut -c1-64), $(stat -c %s $HERE/../cdda-f1-later-round-3/kui-runtime-24e67e824a4c.kui) bytes"
echo "layout (sh-elf-readelf -lW build/kui-runtime.elf):"
sh-elf-readelf -lW build/kui-runtime.elf | sed -n '/Program Headers/,$p'
echo ".text end and .init:"
sh-elf-readelf -SW build/kui-runtime.elf | grep -E ' \.(text|init) '
echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)"
