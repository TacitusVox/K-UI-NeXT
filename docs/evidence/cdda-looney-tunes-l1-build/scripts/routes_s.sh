#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes L1 build, check H12 (docs/cdda-looney-tunes-l1-spec.md 4): the production route
# (real_route_prod.sh, real_route_limit.sh) with the new K-UI's make log and the packaged readers,
# each output compared with the V′ build's run (ltv-build sdk-v, K-UI 6cb08771, whose route objects
# equal cc6766dd's). Then route_paths.sh for Looney Tunes' three files with the standard reader and S.
#   TREE  a clean checkout of commit 3   NEWLOG its K-UI make log   REF  the V′ build's sdk-v folder
#   COMB  the combined round's scratch (kits/, ids.txt)   MBUILD design M's scratch (out/)
#   VPRIME V′'s packaged file   SFILE S's packaged file   LT the launcher-files folder with lt/ and lt3/
#   OUT the output folder   B2_CORPUS the 20 November corpus (read in place)
T=${TREE:?}; NL=${NEWLOG:?}; R=${REF:?}; C=${COMB:?}; M=${MBUILD:?}; VP=${VPRIME:?}; SF=${SFILE:?}; LT=${LT:?}; O=${OUT:?}
EV=$T/docs/evidence; H=$EV/cdda-viva-stack-spec-2026-12-19/build-checks; mkdir -p $O/kits
export B2_CORPUS=${B2_CORPUS:?} REPO_TREE=$T KUI_MASK=0x37ff
P=$EV/cdda-cl-batch2-failure/real_route_prod.sh; L=$EV/cdda-sg2-round-1/real_route_limit.sh
STD=$C/kits/std-78b9fec622e6.kui; MM=$M/out/retail-native-cdda-m-914a28b493c2.kui; IDS=$(cat $C/ids.txt)
same() { cmp -s "$1" "$2" && echo "$3 identical" || { echo "$3: rows that differ"; python3 -I "$H/rowdiff.py" "$2" "$1"; }; }
bash $P $T $NL $STD $O/std-426.jsonl $IDS; same $O/std-426.jsonl $R/std-426.jsonl "std 426, no limit"
bash $P $T $NL $VP $O/vprime-426-new.jsonl $IDS; same $O/vprime-426-new.jsonl $R/vprime-426-new.jsonl "V′ 426, no limit"
for lim in 7704576 4730880; do
  BOOT_LIMIT=$lim bash $L $T $NL $STD $O/std-$lim.jsonl $IDS; same $O/std-$lim.jsonl $R/std-$lim.jsonl "std 426 at $lim"
  BOOT_LIMIT=$lim bash $L $T $NL $MM $O/m-$lim.jsonl $IDS; same $O/m-$lim.jsonl $R/m-$lim.jsonl "M 426 at $lim"
  BOOT_LIMIT=$lim bash $L $T $NL $VP $O/vprime-$lim-new.jsonl $IDS; same $O/vprime-$lim-new.jsonl $R/vprime-$lim-new.jsonl "V′ 426 at $lim"
done
for spec in "C 663 cdda-cl-batch2-port/retail-native-cdda-c-03257f9f6577.kui" \
  "D 473,1326 cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui" "F 1395,1396 cdda-cl-batch1-port/retail-native-cdda-f-0ccfad3329b7.kui" \
  "G 170 cdda-cl-batch1-port/retail-native-cdda-g-b3ece7eaa825.kui" "H 1398 cdda-cl-batch1-port/retail-native-cdda-h-b945d92b2d6a.kui" \
  "I 131,1432,1433 cdda-cl-batch1-port/retail-native-cdda-i-3a739b73687d.kui" "J 032,033,220 cdda-cl-batch2-port/retail-native-cdda-j-f9f17ea86b5e.kui" \
  "L 987 cdda-combined-19dec/retail-native-cdda-l-c40c5bbee67a.kui"; do
  set -- $spec
  bash $P $T $NL "$EV/$3" "$O/kits/kit$1.jsonl" ${2//,/ }; same "$O/kits/kit$1.jsonl" "$R/kits/kit$1.jsonl" "kit $1"
done
# Looney Tunes: the launcher, the movie program and the game program, by path.
printf 'LT-LAUNCHER\t%s\nLT-FMV\t%s\nLT-SPACERACE\t%s\n' $LT/lt/1ST_READ.BIN $LT/lt3/FMV.BIN $LT/lt/SPACERACE.BIN > $O/lt-paths.tsv
for r in "std $STD" "S $SF"; do set -- $r
  bash $EV/cdda-a1-direct-start/route_paths.sh $T $NL $2 $O/lt-$1.jsonl $O/lt-paths.tsv
done
same $O/lt-std.jsonl $EV/cdda-looney-tunes-round-a-2026-12-19/outputs/lt-both.jsonl "Looney Tunes' three files, std, against round A's lt-both"
cmp -s $O/lt-std.jsonl $O/lt-S.jsonl && echo "Looney Tunes' three files: std and S rows identical" || { echo "Looney Tunes: std against S"; python3 -I "$H/rowdiff.py" $O/lt-std.jsonl $O/lt-S.jsonl; }
echo ALLDONE
