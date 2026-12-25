#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, check 6 (docs/cdda-group-e-round-1-spec.md 0 and 5): other modules keep their bytes.
# Fix S5's check7.sh (docs/evidence/cdda-s5-cached-route-bind/check7.sh) between Main 187cea66 (the base) and the
# round's commit 2: the F-1 round's readers.sh (the CD music recipe 2169b7ca8619, which must also give its packaged
# bytes, the installed dual f8807cb16561, the Test 84 dual, the physical root; BEFORE = AFTER for each), the 24
# Windows CE recipes by S1's check7_ce.py (one recipe at a time), the retained CART lease title reader rebuilt at
# commit 2 by its own recipe (label be05b52800ec, which must give its packaged bytes), and the installed CD music
# reader S5 rebuilt at commit 2 by its own recipe (S5's build.sh new 713ffc33dbcf, which must give its packaged
# bytes). The reader-inputs fingerprint (tools/stage_distribution.py --print-reader-inputs) is printed at both ends.
# usage: SCRATCH=... check6.sh AFTER_WORKTREE   (a clean worktree at commit 2)
set -u
H=$(cd "$(dirname "$0")" && pwd); EV=$(readlink -f $H/..); W=$(readlink -f ${1:?}); S=${SCRATCH:?}
sed -e "s#^EV=/home/user/K-UI-NeXT/docs/evidence#EV=$EV#; s#^cd /home/user/K-UI-NeXT\$#cd $W#" \
    -e '/^mkdir -p \$R\/ce$/d; /^step ce-compare /d; /^tail -1 \$L\/ce-compare.log$/d' $EV/cdda-f1-round-1/readers.sh > $S/readers-ge1.sh
grep -c "/home/user/K-UI-NeXT/docs\|ce-compare" $S/readers-ge1.sh | sed 's/^/fixed paths or CE steps left in the copy: /'
SCRATCH=$S bash $S/readers-ge1.sh 187cea66 $(git -C $W rev-parse HEAD) ge1
R=$S/readers-ge1; mkdir -p $R/ce
(set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1; python3 $EV/cdda-s1-zero-tail-cache/check7_ce.py $R/wtB $R/wtA $R/ce); echo "ce rc=$?"
REPO=$W bash $EV/cdda-early-sdk-cart-lease/build.sh lease > $S/cart-lease-build.log 2>&1; echo "cart lease build at commit 2 (build.sh lease, label be05b52800ec): rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/cart-lease/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui)"
cmp $W/build/cart-lease/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui \
  && echo "CART lease title reader: rebuilt = be05b52800ec's packaged bytes"
REPO=$W bash $EV/cdda-s5-cached-route-bind/build.sh new 713ffc33dbcf > $S/s5-build.log 2>&1; echo "S5 build at commit 2 (build.sh new 713ffc33dbcf): rc=$?"
echo "rebuilt:  $(sha256sum < $W/build/s5-new/retail-toy-test-105.kui)"
echo "packaged: $(sha256sum < $EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui)"
cmp $W/build/s5-new/retail-toy-test-105.kui $EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui \
  && echo "CD music reader S5: rebuilt = 713ffc33dbcf's packaged bytes"
echo "reader inputs: base $(cd $R/wtB && python3 tools/stage_distribution.py --print-reader-inputs); commit 2 $(cd $W && python3 tools/stage_distribution.py --print-reader-inputs); recorded at commit 2 $(python3 -c 'import json,sys;print(json.load(open(sys.argv[1]))["reader_inputs_sha256"])' $W/config/distribution.json)"
echo "native candidate f8807cb16561: not rebuilt or touched beyond the installed dual's recipe above"
echo "worktree changes after: $(git -C $W status --porcelain --untracked-files=no | wc -l)"
