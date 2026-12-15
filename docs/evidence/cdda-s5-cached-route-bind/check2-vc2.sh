#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5, check 2's supplement (fix S1's check2-vc2.sh unchanged in what it runs): the two retail_stage.S units (the Smash swirl and VC2 children) that open the changed
# native_proof_cache_scope.inc and failed alike in check2.sh for want of their generated vc2_ce_vmu_symbols.h. The
# header is made by each child's own makefile in the new tree (make -f Makefile.smash-{swirl,vc2}-child
# build/smash-*-child/helper/vc2_ce_vmu_symbols.h) and given to both trees alike (-idirafter). Each unit is
# preprocessed without the switch in the new and the base tree as check2.sh does.
# usage: check2-vc2.sh NEW_TREE BASE_TREE SCRATCH (SCRATCH: check2.sh's, with its lines and gen)
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); S=$(readlink -f ${3:?})
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
grep -E ' -c src/loader/retail_stage\.S' $S/lines | grep -E 'smash-(swirl|vc2)-child' > $S/lines-vc2
echo "units: $(wc -l < $S/lines-vc2)"
while IFS= read -r line; do
  child=$(echo "$line" | grep -oE 'build/smash-(swirl|vc2)-child' | head -1); H=$NEW/$child/helper
  echo "== $child (header $(sha256sum < $H/vc2_ce_vmu_symbols.h | cut -c1-16))"
  cmd=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen -idirafter $H"
  mark=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen -idirafter $H"
  (cd $NEW && set -o pipefail && eval "$cmd" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  o=$(cd $NEW && eval "$mark" 2>/dev/null | grep -cE '^# [0-9]+ "[^"]*native_proof_cache_scope\.inc"')
  echo "  exit new $rn base $rb; bytes $(wc -c < $S/new.i); lines from native_proof_cache_scope.inc markers: $o"
  [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i && echo "  PASS equal" || { echo "  FAIL"; head -3 $S/new.err; }
done < $S/lines-vc2
