#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up, check 7 (docs/kui-launch-prep-speed-spec.md 9.7): every reader keeps its bytes.
# S5's check7.sh between the round's base 9a423df9 and the delivered commit: the F-1 round's readers.sh (the CD music
# reader recipe 2169b7ca8619, which must also give its packaged bytes, the installed dual f8807cb16561, the Test 84
# dual, the physical root); the 24 Windows CE recipes by S1's check7_ce.py; then, at the delivered commit, the
# installed CD music reader rebuilt by S5's recipe (build.sh new 713ffc33dbcf), which must give 713ffc33dbcf's
# packaged bytes, and the CART lease title reader by its recipe (label be05b52800ec), which must give be05b52800ec's.
# The readers are built without the K-UI switches (KUI_NATIVE_SCAN_INDEX, KUI_NATIVE_GMCACHE_LIST): no reader
# recipe sets them.
# usage: SCRATCH=... [REPO=<a checkout with the evidence>] readers.sh BEFORE AFTER
set -u
H=$(cd "$(dirname "$0")" && pwd); REPO=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}; EV=$REPO/docs/evidence
S=${SCRATCH:?}
sed -e "s#^EV=/home/user/K-UI-NeXT/docs/evidence#EV=$EV#; s#^cd /home/user/K-UI-NeXT\$#cd $REPO#" \
    -e '/^mkdir -p \$R\/ce$/d; /^step ce-compare /d; /^tail -1 \$L\/ce-compare.log$/d' $EV/cdda-f1-round-1/readers.sh > $S/readers-kspeed.sh
grep -c "/home/user/K-UI-NeXT/docs\|ce-compare" $S/readers-kspeed.sh | sed 's/^/fixed paths or CE steps left in the copy: /'
SCRATCH=$S bash $S/readers-kspeed.sh ${1:?} ${2:?} kspeed
R=$S/readers-kspeed; mkdir -p $R/ce
(set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1; python3 $EV/cdda-s1-zero-tail-cache/check7_ce.py $R/wtB $R/wtA $R/ce); echo "ce rc=$?"
A=$R/wtA
REPO=$A bash $EV/cdda-s5-cached-route-bind/build.sh new 713ffc33dbcf > $S/s5-reader-build.log 2>&1; echo "CD music reader at the delivered commit (S5 build.sh new 713ffc33dbcf): rc=$?"
echo "rebuilt:  $(sha256sum < $A/build/s5-new/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui)"
cmp $A/build/s5-new/retail-toy-test-105.kui $EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui \
  && echo "installed CD music reader: rebuilt = 713ffc33dbcf's packaged bytes"
REPO=$A bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $S/cart-lease-build.log 2>&1; echo "CART lease build at the delivered commit (build.sh lease, label be05b52800ec): rc=$?"
echo "rebuilt:  $(sha256sum < $A/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $A/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
echo "worktree changes after: $(git -C $A status --porcelain --untracked-files=no | wc -l)"
