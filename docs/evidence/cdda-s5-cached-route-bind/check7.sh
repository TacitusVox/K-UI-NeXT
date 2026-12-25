#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5, check 7 (docs/cdda-s5-cached-route-bind-spec.md 7): other modules keep their bytes. The F-1 round's
# readers.sh (docs/evidence/cdda-f1-round-1/readers.sh) between f6c87a08 (S1 accepted, the spec's base) and commit 2:
# the installed CD music reader recipe (2169b7ca8619, which must also give its packaged bytes), the installed dual
# f8807cb16561, the Test 84 dual, the physical root; then the 24 Windows CE recipes by S1's check7_ce.py (ce_compare.py
# one recipe at a time); then the retained CART lease title reader rebuilt at commit 2 by its own recipe (label
# be05b52800ec), which must give be05b52800ec's packaged bytes. readers.sh is run as a copy whose two fixed paths (the
# repository and its evidence folder) name this worktree, and without its own all-at-once Windows CE step.
# usage: SCRATCH=... check7.sh AFTER_WORKTREE   (the clean worktree at commit 2)
set -u
H=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $H/..); W=$(readlink -f ${1:?}); S=${SCRATCH:?}
sed -e "s#^EV=/home/user/K-UI-NeXT/docs/evidence#EV=$EV#; s#^cd /home/user/K-UI-NeXT\$#cd $W#" \
    -e '/^mkdir -p \$R\/ce$/d; /^step ce-compare /d; /^tail -1 \$L\/ce-compare.log$/d' $EV/cdda-f1-round-1/readers.sh > $S/readers-s5.sh
grep -c "/home/user/K-UI-NeXT/docs\|ce-compare" $S/readers-s5.sh | sed 's/^/fixed paths or CE steps left in the copy: /'
SCRATCH=$S bash $S/readers-s5.sh f6c87a08 $(git -C $W rev-parse HEAD) s5
R=$S/readers-s5; mkdir -p $R/ce
(set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1; python3 $EV/cdda-s1-zero-tail-cache/check7_ce.py $R/wtB $R/wtA $R/ce); echo "ce rc=$?"
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $S/cart-lease-build.log 2>&1; echo "cart lease build at commit 2 (build.sh lease, label be05b52800ec): rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "native candidate f8807cb16561: not rebuilt or touched beyond the installed dual's recipe above"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
