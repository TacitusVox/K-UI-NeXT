#!/bin/bash
# K-UI's SDK check (real_route_prod.sh) at head 3b9385f0, the delivery K-UI 3b9385f0698b's make log; real programs read in place.
# SPDX-License-Identifier: GPL-3.0-only
C=${COMB:?set COMB to a scratch folder holding kwt (the K-UI tree), kui/make.log, kits/ and ids.txt}
export B2_CORPUS=${B2_CORPUS:?} REPO_TREE=$C/kwt KUI_MASK=0x37ff
P=$C/kwt/docs/evidence/cdda-cl-batch2-failure/real_route_prod.sh
bash $P $C/kwt $C/kui/make.log $C/kits/std-78b9fec622e6.kui $C/sdk/std-426.jsonl $(cat $C/ids.txt) || echo FAIL std
for spec in "C 663" "D 473 1326" "F 1395 1396" "G 170" "H 1398" "I 131 1432 1433" "J 032 033 220" "L 987" "V 457"; do
  set -- $spec; X=$1; shift; k=$(echo $X | tr A-Z a-z)
  bash $P $C/kwt $C/kui/make.log $(ls $C/kits/retail-native-cdda-$k-*.kui) $C/sdk/kit$X.jsonl "$@" || echo FAIL $X
done
echo DONE
