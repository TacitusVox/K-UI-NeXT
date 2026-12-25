#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 7's first part (docs/cdda-sound-memory-read-spec.md 7: other modules keep their bytes).
# S5's check7.sh (round 2b's check5.sh: the F-1 round's readers.sh, then the 24 Windows CE recipes by S1's
# check7_ce.py, then the CART lease title reader) between the spec's base 2dd753c0 and commit 2. readers.sh is run as a
# copy whose fixed paths name this tree and whose two trees are local clones of it (git clone, not git worktree add, so
# no other repository's worktree list changes), without its own all-at-once Windows CE step. The second part (within
# the new reader: resident-legacy.bin, native-ra-aux.bin, the front page and the low hook) is room.sh.
# usage: SCRATCH=... check7.sh AFTER_TREE   (a clean tree at commit 2)
set -u
H=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $H/..); W=$(readlink -f ${1:?}); S=${SCRATCH:?}
sed -e "s#^EV=/home/user/K-UI-NeXT/docs/evidence#EV=$EV#; s#^cd /home/user/K-UI-NeXT\$#cd $W#" \
    -e 's#git worktree add --detach \$R/wt\$1 \$2 >/dev/null 2>&1#{ git clone -q --no-checkout '"$W"' $R/wt$1 \&\& git -C $R/wt$1 checkout -q --detach $2; }#' \
    -e '/^mkdir -p \$R\/ce$/d; /^step ce-compare /d; /^tail -1 \$L\/ce-compare.log$/d' $EV/cdda-f1-round-1/readers.sh > $S/readers-snd.sh
grep -c "/home/user/K-UI-NeXT/docs\|ce-compare\|worktree add" $S/readers-snd.sh | sed 's/^/fixed paths, worktree adds or CE steps left in the copy: /'
SCRATCH=$S bash $S/readers-snd.sh 2dd753c0 $(git -C $W rev-parse HEAD) snd
R=$S/readers-snd; mkdir -p $R/ce
(set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1; python3 $EV/cdda-s1-zero-tail-cache/check7_ce.py $R/wtB $R/wtA $R/ce); echo "ce rc=$?"
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $S/cart-lease-build.log 2>&1; echo "cart lease build at commit 2 (build.sh lease, label be05b52800ec): rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "native candidate f8807cb16561: not rebuilt or touched beyond the installed dual's recipe above"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
