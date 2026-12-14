#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b, check 7 (docs/cdda-f1-later-round-1b-spec.md 5): other modules keep their bytes. pd 1.07
# round 3's check8.sh with this round's base, as round 2's check5.sh: the F-1 round's readers.sh between 31305dc9 (round 2,
# the base) and this round's reader-inputs commit (the installed CD music reader 2169b7ca8619, the installed
# dual, the Test 84 dual, the physical root, the 24 Windows CE recipes), and the retained CART lease title reader
# rebuilt at the reader-inputs commit by its own recipe (label be05b52800ec), which must give be05b52800ec's packaged
# bytes.
# usage: SCRATCH=... check7.sh AFTER_WORKTREE   (the clean worktree at the reader-inputs commit)
set -u
EV=/home/user/K-UI-NeXT/docs/evidence; W=$(readlink -f ${1:?})
SCRATCH=$SCRATCH bash $EV/cdda-f1-round-1/readers.sh 31305dc9 $(git -C $W rev-parse HEAD) form2
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $SCRATCH/cart-lease-build.log 2>&1; echo "cart lease build rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
