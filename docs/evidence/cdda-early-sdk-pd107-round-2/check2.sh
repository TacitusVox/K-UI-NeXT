#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 2, checks 2, 2b and 2c (docs/cdda-early-sdk-pd107-spec.md 5). Host only, original-backed, read in place.
# 2:  sci_table.c over the 426 in three builds: BASE (a clean worktree at 8f3c7cac, the CART fix) with the loop switch;
#     this tree with the loop switch; this tree with the loop and unrolled switches. Then the CART round's
#     static_all.py with nesting_roles.c built from this tree, both switches on.
# 2b: on each of the ten, the nesting arm's stores (nest107.json: the handler, the stack top) applied, unrolled on.
#     Incoming has no stack top in nest107.json: its event-4 word gets 0 (early_family() does not read that word).
# 2c: the preprocessed native_sdk_sci_family.c and native_sdk_sci_route.c without the unrolled switch, this tree
#     against BASE, with and without the loop switch.
# usage: B2_CORPUS=... check2.sh BASE OUT   (run from the repository root; OUT a scratch folder outside it)
set -eu
BASE=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O/bin
R=$(pwd); E=$R/docs/evidence/cdda-early-sdk-pd107-round-2; C=$R/docs/evidence/cdda-early-sdk-cart-2026-12-12
N=$R/docs/evidence/cdda-early-sdk-pd107-nesting-2026-12-12/outputs/nest107.json; G=$B2_CORPUS/games
D="-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_SCI_EARLY_LOOP=1"; U=-DKUI_NATIVE_SCI_EARLY_UNROLLED=1
T="src/core/hash.c src/core/data.c"
(cd $BASE && cc -std=c11 -O2 -w $D "-DROUTE_C=\"$BASE/src/core/native_sdk_sci_route.c\"" -I include -I src/core $E/sci_table.c $T -o $O/bin/base)
cc -std=c11 -O2 -w $D "-DROUTE_C=\"$R/src/core/native_sdk_sci_route.c\"" -I include -I src/core $E/sci_table.c $T -o $O/bin/loop
cc -std=c11 -O2 -w $D $U "-DROUTE_C=\"$R/src/core/native_sdk_sci_route.c\"" -I include -I src/core $E/sci_table.c $T -o $O/bin/unrolled
cc -std=c11 -O2 -w $D $U -I include -I src/core $C/nesting_roles.c src/core/hash.c src/core/data.c -o $O/bin/nesting_roles
python3 -I -c "
import sys;sys.path.insert(0,'$R/docs/evidence/cdda-b2-study-2026-12-05');import corpus
c=corpus.load();print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c)))" > $O/paths.tsv
test "$(wc -l < $O/paths.tsv)" = 426
for b in base loop unrolled; do
  while IFS=$'\t' read -r id path; do printf '%s\t' "$id"; $O/bin/$b "$path"; done < $O/paths.tsv > $O/sci-$b.tsv
done
python3 -I - $O $N <<'PY' > $O/nest.tsv
import json, sys
O, N = sys.argv[1:3]
paths = dict(l.rstrip('\n').split('\t') for l in open(O + '/paths.tsv'))
for gid, v in json.load(open(N)).items():
    cell = [s for s in v['mode_routine_shape'] if s['stores_nesting_to_install_mode_cell']]
    assert len(cell) == (0 if gid.startswith('583-') else 1)
    # Incoming has no mode routine and no stack top (its image is a test only, spec check 2b): 0 there.
    top = cell[0]['stores'].split(', ')[1].split(' <- ')[1] if cell else '00000000'
    print('\t'.join((gid, paths[gid], v['nesting_handler'], top)))
PY
while IFS=$'\t' read -r id path nest top; do printf '%s\t%s\t%s\t' "$id" "$nest" "$top"; $O/bin/unrolled "$path" "$nest" "$top"; done \
  < $O/nest.tsv > $O/nest-run.tsv
python3 -I $C/static_all.py $G $O/bin/nesting_roles > $O/static-all-unrolled.txt
for s in native_sdk_sci_family.c native_sdk_sci_route.c; do
  for l in "" -DKUI_NATIVE_SCI_EARLY_LOOP=1; do
    a=$(cd $BASE && cc -E -P -DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1 $l -I include -I src/core src/core/$s | sha256sum | cut -c1-64)
    b=$(cc -E -P -DKUI_NATIVE_SDK_SCI_STRUCTURAL=1 -DKUI_NATIVE_EARLY_SDK=1 $l -I include -I src/core src/core/$s | sha256sum | cut -c1-64)
    echo "2c: $s ${l:-(loop off)}: base $a, this tree $b: $([ $a = $b ] && echo equal || echo DIFFERS)"
  done
done > $O/check2c.txt
python3 -I $E/check2_compare.py $O $R/docs/evidence/cdda-early-sdk-pd107-2026-12-12/outputs/sci107.json \
  $R/docs/evidence/cdda-early-sdk-cart-round/outputs/check2-static-all-new.txt
