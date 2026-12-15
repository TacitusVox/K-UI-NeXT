#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 5: other modules keep their bytes. A1's check5.sh with this round's commits: the
# F-1 round's readers.sh between the merge 92923eef (A1 with remote Main 12bda8fa) and commit 3 fdec3387 (the
# installed CD music reader 2169b7ca8619, the installed dual, the Test 84 dual, the physical root, the 24 Windows CE
# recipes), and the retained CART lease title reader rebuilt at commit 3 by its own recipe (label be05b52800ec),
# which must give be05b52800ec's packaged bytes.
# usage: SCRATCH=... check5.sh AFTER_WORKTREE   (a clean worktree at commit 3)
set -u
H=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $H/..); W=$(readlink -f ${1:?})
SCRATCH=$SCRATCH bash $EV/cdda-f1-round-1/readers.sh 92923eef $(git -C $W rev-parse HEAD) r2b
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $SCRATCH/cart-lease-build.log 2>&1; echo "cart lease build rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
