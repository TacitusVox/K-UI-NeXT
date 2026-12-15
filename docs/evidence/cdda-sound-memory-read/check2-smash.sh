#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 2's supplement (in the form of fix S5's check2-vc2.sh): the one unit that opens a
# changed file and failed alike in check2.sh for want of its generated header, retail_async.c in the Smash menu
# loader (smash_menu_handoff_symbols.h). The header is made by the loader's own makefile in the new tree (make -f
# Makefile.smash-menu-loader build/smash-menu-loader/smash_menu_handoff_symbols.h) and given to both trees alike
# (-idirafter). The unit is preprocessed without the switch in the new and the base tree as check2.sh does.
# usage: check2-smash.sh NEW_TREE BASE_TREE SCRATCH (SCRATCH: check2.sh's, with its lines and gen)
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); S=$(readlink -f ${3:?})
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
grep -E ' -c src/loader/retail_async\.c' $S/lines | grep -E 'build/smash-menu-loader/' > $S/lines-smash
echo "units: $(wc -l < $S/lines-smash)"
H=$NEW/build/smash-menu-loader
while IFS= read -r line; do
  echo "== retail_async.c, Smash menu loader (header $(sha256sum < $H/smash_menu_handoff_symbols.h | cut -c1-16))"
  cmd=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen -idirafter $H"
  (cd $NEW && set -o pipefail && eval "$cmd" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  echo "  exit new $rn base $rb; bytes $(wc -c < $S/new.i)"
  [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i && echo "  PASS equal" || { echo "  FAIL"; head -3 $S/new.err; }
done < $S/lines-smash
