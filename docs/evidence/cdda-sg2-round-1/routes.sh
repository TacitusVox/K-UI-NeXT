#!/bin/bash
# Star Gladiator 2 round 1, the production route over the 426 (docs/cdda-sg2-plasma-study.md 7.5).
M=${MBUILD:?the scratch folder}; S=${COMBSCRATCH:?the combined round's scratch folder (the folder holding comb/)}
export B2_CORPUS=${B2_CORPUS:?} REPO_TREE=$M/wt KUI_MASK=0x37ff
P=$M/wt/docs/evidence/cdda-cl-batch2-failure/real_route_prod.sh; L=$M/wt/docs/evidence/cdda-sg2-round-1/real_route_limit.sh
STD=$S/comb/kits/std-78b9fec622e6.kui; MM=$M/out/retail-native-cdda-m-914a28b493c2.kui
NEW=$M/kwt; NEWLOG=$M/kui-on/make.log; BASE=$S/comb/kwt; BASELOG=$S/comb/kui/make.log
IDS=$(cat $S/comb/ids.txt); mkdir -p $M/sdk
bash $P $NEW $NEWLOG $STD $M/sdk/std-426-new.jsonl $IDS || echo FAIL unlimited
for lim in 7704576 4730880; do
  for k in base:$BASE:$BASELOG new:$NEW:$NEWLOG; do
    t=${k%%:*}; r=${k#*:}; tree=${r%%:*}; log=${r#*:}
    BOOT_LIMIT=$lim bash $L $tree $log $STD $M/sdk/std-$lim-$t.jsonl $IDS || echo FAIL std $lim $t
    BOOT_LIMIT=$lim bash $L $tree $log $MM $M/sdk/m-$lim-$t.jsonl $IDS || echo FAIL m $lim $t
  done
done
echo DONE
