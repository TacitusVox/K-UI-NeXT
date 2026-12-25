#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes round A, checks 4, 5, 8 and 9 with design M present: the production route
# (../cdda-cl-batch2-failure/real_route_prod.sh) with each K-UI variant's make log and the packaged readers.
#   B         the folder holding kui-{on,hook,crt,off}/make.log; outputs go to B/sdk-p1
#   WT        the K-UI tree of those builds          COMB    the combined round's scratch (kits/, ids.txt)
#   MBUILD    design M's scratch (out/ M's file, sdk/ its route files)
#   B2_CORPUS the 20 November corpus                 LT      the Looney Tunes folders lt/ and lt3/
# Private game files are read in place; nothing here is kept but rows of ids and hashes.
B=${B:?}; WT=${WT:?}; C=${COMB:?}; M=${MBUILD:?}; LT=${LT:?}
EV=$WT/docs/evidence; O=$B/sdk-p1; mkdir -p $O
export B2_CORPUS=${B2_CORPUS:?} REPO_TREE=$WT KUI_MASK=0x37ff
P=$EV/cdda-cl-batch2-failure/real_route_prod.sh; L=$EV/cdda-sg2-round-1/real_route_limit.sh; RP=$EV/cdda-a1-direct-start/route_paths.sh
STD=$C/kits/std-78b9fec622e6.kui; MM=$M/out/retail-native-cdda-m-914a28b493c2.kui; IDS=$(cat $C/ids.txt)
printf 'LT-LAUNCHER\t%s\nLT-FMV\t%s\nLT-SPACERACE\t%s\n' $LT/lt/1ST_READ.BIN $LT/lt3/FMV.BIN $LT/lt/SPACERACE.BIN > $O/paths.tsv
for v in on hook crt off; do
  bash $P $WT $B/kui-$v/make.log $STD $O/std-426-$v.jsonl $IDS || echo FAIL 426 $v
  cmp -s $O/std-426-$v.jsonl $EV/cdda-combined-19dec/outputs/sdk/std-426.jsonl && echo "426 $v identical" || echo "426 $v DIFFERS"
  bash $RP $WT $B/kui-$v/make.log $STD $O/lt-$v.jsonl $O/paths.tsv || echo FAIL lt $v
done
for lim in 7704576 4730880; do
  BOOT_LIMIT=$lim bash $L $WT $B/kui-on/make.log $STD $O/std-$lim-on.jsonl $IDS || echo FAIL std $lim
  cmp -s $O/std-$lim-on.jsonl $M/sdk/std-$lim-new.jsonl && echo "std $lim identical to M's" || echo "std $lim DIFFERS from M's"
  BOOT_LIMIT=$lim bash $L $WT $B/kui-on/make.log $MM $O/m-$lim-on.jsonl $IDS || echo FAIL m $lim
  cmp -s $O/m-$lim-on.jsonl $M/sdk/m-$lim-new.jsonl && echo "M $lim identical to M's" || echo "M $lim DIFFERS from M's"
done
mkdir -p $O/kits
for spec in "C 663 cdda-cl-batch2-port/retail-native-cdda-c-03257f9f6577.kui" \
  "D 473,1326 cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui" "F 1395,1396 cdda-cl-batch1-port/retail-native-cdda-f-0ccfad3329b7.kui" \
  "G 170 cdda-cl-batch1-port/retail-native-cdda-g-b3ece7eaa825.kui" "H 1398 cdda-cl-batch1-port/retail-native-cdda-h-b945d92b2d6a.kui" \
  "I 131,1432,1433 cdda-cl-batch1-port/retail-native-cdda-i-3a739b73687d.kui" "J 032,033,220 cdda-cl-batch2-port/retail-native-cdda-j-f9f17ea86b5e.kui" \
  "L 987 cdda-combined-19dec/retail-native-cdda-l-c40c5bbee67a.kui" "V 457 cdda-combined-19dec/retail-native-cdda-v-eefb4ae97ab7.kui"; do
  set -- $spec
  bash $P $WT $B/kui-on/make.log "$EV/$3" "$O/kits/on-kit$1.jsonl" ${2//,/ } || echo FAIL kit $1
  cmp -s "$O/kits/on-kit$1.jsonl" "$EV/cdda-combined-19dec/outputs/sdk/kit$1.jsonl" && echo "kit $1 identical" || echo "kit $1 DIFFERS"
done
echo ALLDONE
