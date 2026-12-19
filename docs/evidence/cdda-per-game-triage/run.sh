#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Per-game triage, as run. K-UI's SDK check (real_route_prod.sh) over the 426 with the standard reader and each
# C-L kit's rows on its kit reader; the routed answer; each gate on its own; then the soundtrack table and the triage.
# usage: B2_CORPUS=<corpus> TREE=<worktree at a93e466e> ML=<K-UI make log> STD=<standard reader> KITS=<folder of the
#        eight kit readers> OUT=<folder> bash run.sh
set -e
: "${B2_CORPUS:?}" "${TREE:?}" "${ML:?}" "${STD:?}" "${KITS:?}" "${OUT:?}"
export REPO_TREE=$TREE KUI_MASK=0x37ff
EV=$TREE/docs/evidence; P=$EV/cdda-cl-batch2-failure/real_route_prod.sh; H=$(cd "$(dirname "$0")" && pwd)
IDS=$(python3 -I -c "
import json,sys
for g in json.load(open(sys.argv[1])): print(g['id'].split('-')[0])" "$EV/cd-audio-corpus-2026-11-20/games.json" | sort -u | tr '\n' ' ')
bash "$P" "$TREE" "$ML" "$STD" "$OUT/prod-std-426.jsonl" $IDS
for spec in "C 663" "D 473 1326" "F 1395 1396" "G 170" "H 1398" "I 131 1432 1433" "J 032 033 220" "L 987"; do
  set -- $spec; K=$1; shift; k=$(echo "$K" | tr A-Z a-z)
  bash "$P" "$TREE" "$ML" "$(ls "$KITS"/retail-native-cdda-$k-*.kui)" "$OUT/kit$K.jsonl" "$@"
done
cd "$OUT"
python3 -I "$EV/cdda-group-e-round-3/routed.py" prod-std-426.jsonl kit*.jsonl > routed426.jsonl
EX=$(grep -E ' src/apps/games_retail.c( |$)' "$ML" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v ZERO_TAIL_MARKS | tr '\n' ' ')
EXTRA_DEF="$EX" bash "$EV/cdda-group-e-round-3/build_gates.sh" "$TREE" "$OUT/ge_gates"
python3 -I "$EV/cdda-group-e-study/run_gates.py" "$OUT/ge_gates" 37ff 47000 gates426.jsonl
python3 -I "$H/table.py" "$TREE" gates426.jsonl routed426.jsonl > soundtrack.tsv
python3 -I "$H/triage.py" soundtrack.tsv > triage.tsv
