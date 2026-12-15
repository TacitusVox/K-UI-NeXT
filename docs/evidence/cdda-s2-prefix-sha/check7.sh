#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 7 (docs/cdda-s2-prefix-sha-spec.md 7): readers keep their bytes. Fix A1's check5.sh with this round's
# commits: the F-1 round's readers.sh between 04cab01c (the spec's base) and commit 2 (the installed CD music reader
# 2169b7ca8619, the installed dual, the Test 84 dual, the physical root, the 24 Windows CE recipes); the CD music
# reader rebuilt at commit 2 by A1's recipe (build.sh new 75805fbde542), which must give 75805fbde542's bytes; the
# retained CART lease title reader rebuilt at commit 2 by its own recipe (label be05b52800ec), which must give
# be05b52800ec's packaged bytes.
# usage: SCRATCH=... check7.sh AFTER_WORKTREE   (a clean worktree at commit 2)
set -u
H=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $H/..); W=$(readlink -f ${1:?})
SCRATCH=$SCRATCH bash $EV/cdda-f1-round-1/readers.sh 04cab01c $(git -C $W rev-parse HEAD) s2
REPO=$W bash $EV/cdda-disc-check-a1/build.sh new 75805fbde542 > $SCRATCH/a1-reader-build.log 2>&1; echo "CD music reader build rc=$?"
F=$W/build/a1-new/retail-toy-test-105.kui
echo "rebuilt:  $(sha256sum < $F)"
echo "packaged: $(sha256sum < $EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui)"
cmp $F $EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui && echo "CD music reader: rebuilt = 75805fbde542's packaged bytes"
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $SCRATCH/cart-lease-build.log 2>&1; echo "cart lease build rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
