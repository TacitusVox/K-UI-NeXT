#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1, check 1 (docs/cdda-disc-check-a1-spec.md 6, the deciding check): switch off. In a clean worktree at each of
# commits 1 and 2, round 3's recipe without TOY_DISC_CHECK_PASS, label 40a75f064390 (this folder's build.sh off),
# must give round 3's reader 9d66064f...316a byte for byte.
# usage: check1.sh WORKTREE_AT_COMMIT...
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
H=$(cd "$(dirname "$0")" && pwd); REF=$H/../cdda-f1-later-round-3/retail-native-cdda-40a75f064390.kui
for w in "$@"; do W=$(readlink -f $w)
  echo "== clean worktree at $(git -C $W rev-parse HEAD) (worktree changes: $(git -C $W status --porcelain --untracked-files=no | wc -l))"
  REPO=$W bash $H/build.sh off > $W/a1-off-build.log 2>&1 || echo "build failed"
  echo "$(sha256sum < $W/build/a1-off/retail-toy-test-105.kui | cut -c1-64)  build/a1-off/retail-toy-test-105.kui (build.sh off)"
  echo "recorded: 9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a"
  cmp $W/build/a1-off/retail-toy-test-105.kui $REF && echo "PASS switch off = round 3's reader 40a75f064390" || echo "FAIL differs"
done
