#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Group E round 1, step 0 (docs/cdda-group-e-round-1-spec.md 5), as run on 15 December 2026.
# BASE: K-UI 24e67e824a4c's tree (git archive 24e67e82, with .commit). READER_TREE: the CD music reader's source
# 75805fbd (git archive 75805fbd include src tests Makefile). Three prototype trees are made beside BASE as
# symbolic-link copies of include/, src/ and tests/, with the five edited files copied in real, then
# make_round1_proto.py: "both" (commits 1 and 2), "rule" (commit 1 only), "rows" (commit 2 only).
# Then: the launch check (round 1b's route_run.sh, SDP=1, A1's check 4 switches) over the 426 with the A1 reader for
# each tree; cmp_rows.py against A1's check 4; ge_gates on "both"; the stage check (round 1b step 0's stage_f2b.sh,
# A1's check 6 switches) at 8CED8188 against A1's check 7.
# usage: B2_CORPUS=... step0.sh BASE READER_TREE ROWS14.jsonl OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence
B=$(readlink -f "$1"); RT=$(readlink -f "$2"); ROWS=$(readlink -f "$3"); O=$(readlink -f "$4"); P=$(dirname "$B")
M=$EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
RX="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
FILES="include/kui/vmu_native_layout.h src/core/vmu_native_layout.c src/apps/games_native_repeat.inc src/apps/games_native_cache.inc src/core/vmu_native_heap.c"
for v in both rule rows; do
  T=$P/proto-$v; rm -rf "$T"; mkdir -p "$T"
  for d in include src tests; do cp -as "$B/$d" "$T/$d"; done; cp "$B/.commit" "$T/.commit"
  for f in $FILES; do rm "$T/$f"; cp "$B/$f" "$T/$f"; done
  python3 -I "$H/make_round1_proto.py" "$T" "$ROWS" $v
  SDP=1 EXTRA_DEF="$R2 $F2 $LR" bash "$EV/cdda-f1-later-round-1b-spec/route_run.sh" "$T" "$M" "$O/step0-route-$v.jsonl" \
    > "$O/step0-route-$v.log" 2>&1
  python3 -I "$EV/cdda-f1-later-round-1b-spec/cmp_rows.py" "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" \
    "$O/step0-route-$v.jsonl" > "$O/step0-compare-$v.txt"
done
( cd "$P"; for f in $FILES; do diff -u "${B##*/}/$f" "proto-both/$f" || true; done ) > "$O/round1-proto.diff"
bash "$H/build_gates.sh" "$P/proto-both" "$P/ge_gates_r1"
python3 -I "$H/run_gates.py" "$P/ge_gates_r1" 3ff 47000 "$O/step0-gates426.jsonl"
python3 -I "$H/groups_today.py" "$O/step0-gates426.jsonl" "$O/step0-route-both.jsonl" > "$O/groups-step0.txt"
NAMED=425:8c00f3ec,1284:8c00f3e0,1285:8c00f3e0,206:8c00f330,207:8c00f330,962:8c00f3bc,963:8c00f3bc,964:8c00f3bc
SDP=1 K_DEF="$R2 $F2 $LR" R_BASE_EXTRA="$RX" R_EXTRA="$RX" NAMED=$NAMED \
  bash "$EV/cdda-f1-later-round-1b-step0/stage_f2b.sh" "$P/proto-both" "$RT" "$RT" "$M" 8CED8188 "$O/step0-stage-8CED8188" \
  > "$O/step0-stage-8CED8188.txt" 2>&1
python3 -I "$H/stage_compare.py" "$EV/cdda-disc-check-a1/outputs/check7-stage-8CED8188.jsonl" \
  "$O/step0-stage-8CED8188.jsonl" > "$O/step0-stage-compare.txt"
