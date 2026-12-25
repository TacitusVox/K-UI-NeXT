#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Viva stack build, the production route (docs/cdda-viva-stack-spec.md 5): real_route_prod.sh and
# real_route_limit.sh with the new K-UI's make log against the base K-UI's (Looney Tunes round A's,
# GUI_VIVA_STACK absent), each with the packaged reader files.
#   TREE      a clean checkout of the new K-UI's commit     NEWLOG   its make log
#   BASETREE  a clean checkout of the base K-UI's commit    BASELOG  its make log
#   P1        Looney Tunes round A's outputs (sdk-p1: std-426-on, std/m at the limits, kits/on-kit*)
#   COMB      the combined round's scratch (kits/, ids.txt) MBUILD   design M's scratch (out/ M's file)
#   VPRIME    V′'s packaged file                            OUT      the output folder
#   B2_CORPUS the 20 November corpus. Game files are read in place; only ids and hashes are kept.
T=${TREE:?}; BT=${BASETREE:?}; NL=${NEWLOG:?}; BL=${BASELOG:?}; P1=${P1:?}; C=${COMB:?}; M=${MBUILD:?}; VP=${VPRIME:?}; O=${OUT:?}
EV=$T/docs/evidence; H=$(cd "$(dirname "$0")" && pwd); mkdir -p $O/kits
export B2_CORPUS=${B2_CORPUS:?} REPO_TREE=$T KUI_MASK=0x37ff
P=$EV/cdda-cl-batch2-failure/real_route_prod.sh; L=$EV/cdda-sg2-round-1/real_route_limit.sh
STD=$C/kits/std-78b9fec622e6.kui; MM=$M/out/retail-native-cdda-m-914a28b493c2.kui
V=$EV/cdda-combined-19dec/retail-native-cdda-v-eefb4ae97ab7.kui; IDS=$(cat $C/ids.txt)
same() { cmp -s "$1" "$2" && echo "$3 identical" || { echo "$3: rows that differ"; python3 -I "$H/rowdiff.py" "$2" "$1"; }; }
bash $P $T $NL $STD $O/std-426.jsonl $IDS; same $O/std-426.jsonl $P1/std-426-on.jsonl "std 426, no limit"
for lim in 7704576 4730880; do
  BOOT_LIMIT=$lim bash $L $T $NL $STD $O/std-$lim.jsonl $IDS; same $O/std-$lim.jsonl $P1/std-$lim-on.jsonl "std 426 at $lim"
  BOOT_LIMIT=$lim bash $L $T $NL $MM $O/m-$lim.jsonl $IDS; same $O/m-$lim.jsonl $P1/m-$lim-on.jsonl "M 426 at $lim"
done
for spec in "C 663 cdda-cl-batch2-port/retail-native-cdda-c-03257f9f6577.kui" \
  "D 473,1326 cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui" "F 1395,1396 cdda-cl-batch1-port/retail-native-cdda-f-0ccfad3329b7.kui" \
  "G 170 cdda-cl-batch1-port/retail-native-cdda-g-b3ece7eaa825.kui" "H 1398 cdda-cl-batch1-port/retail-native-cdda-h-b945d92b2d6a.kui" \
  "I 131,1432,1433 cdda-cl-batch1-port/retail-native-cdda-i-3a739b73687d.kui" "J 032,033,220 cdda-cl-batch2-port/retail-native-cdda-j-f9f17ea86b5e.kui" \
  "L 987 cdda-combined-19dec/retail-native-cdda-l-c40c5bbee67a.kui"; do
  set -- $spec
  bash $P $T $NL "$EV/$3" "$O/kits/kit$1.jsonl" ${2//,/ }; same "$O/kits/kit$1.jsonl" "$P1/kits/on-kit$1.jsonl" "kit $1"
done
# Every program, with no limit and at both limits: V′ with the base K-UI and with the new one (the
# same reader, so only K-UI moves), and V with the base K-UI (the installed pair).
bash $P $BT $BL $V $O/v-426-base.jsonl $IDS
bash $P $BT $BL $VP $O/vprime-426-base.jsonl $IDS
bash $P $T $NL $VP $O/vprime-426-new.jsonl $IDS
for lim in 7704576 4730880; do
  BOOT_LIMIT=$lim bash $L $BT $BL $V $O/v-$lim-base.jsonl $IDS
  BOOT_LIMIT=$lim bash $L $BT $BL $VP $O/vprime-$lim-base.jsonl $IDS
  BOOT_LIMIT=$lim bash $L $T $NL $VP $O/vprime-$lim-new.jsonl $IDS
done
python3 -I "$H/route_compare.py" $O > $O/v-compare.txt; cat $O/v-compare.txt
echo ALLDONE
