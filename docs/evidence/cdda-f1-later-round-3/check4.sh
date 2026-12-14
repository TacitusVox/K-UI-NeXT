#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 3, check 4 (docs/cdda-f1-later-round-3-spec.md 5 and section 0): K-UI's launch check over the
# 426 with the actual reader files (round 1b's route_run.sh, SDP=1, rounds 2's and 1b's K-UI switches in every run,
# this round's in the new tree's; read in place). Trees: BASE (git archive 8eec1e9b, round 1b's K-UI) and NEW (git
# archive of the reader-inputs commit). Modules: the actual readers ccc4bb8af0f3 (815e1f0d..., 0xFD8003FF) and the new
# one (0xFF8003FF).
#   A base K-UI, ccc4bb8af0f3          (round 1b's answer: READY 191)
#   E new K-UI, new reader             (expected: 1284, 1285, 206, 207 UNSUPPORTED -> READY; 425 with the new line; 195)
#   F base K-UI, new reader            (expected: no row differs from A, the word aside)
#   G new K-UI, ccc4bb8af0f3           (expected: the four refused with the new line; 425 UNSUPPORTED; 190)
#   W new K-UI with the withdraw value 0, new reader (expected: as G). The value is given as -D...=0: the harness's
#     fixture (tests/test_games_native_cache.c) starts it at 1 when none is given, as for rounds 2's and 1b's values.
# and E against step 0's run of the build's sources with a host copy carrying 0xFF8003FF.
# usage: B2_CORPUS=... check4.sh BASE_TREE NEW_TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
BT=$(readlink -f "$1"); NT=$(readlink -f "$2"); NEW=$(readlink -f "$3"); O=$(readlink -f "$4")
OLD=$EV/cdda-f1-later-round-1b/retail-native-cdda-ccc4bb8af0f3.kui
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
route() { # NAME TREE MODULE EXTRA
  SDP=1 EXTRA_DEF="$R2 $F2 $4" bash "$SP/route_run.sh" "$2" "$3" "$O/check4-route-$1.jsonl" > "$O/check4-route-$1.log" 2>&1
  sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g" "$O/check4-route-$1.log"; }
route A-base-old "$BT" "$OLD" "" & a=$!
route E-new-new "$NT" "$NEW" "$LR" & e=$!
route F-base-new "$BT" "$NEW" "" & f=$!
wait $a $e $f
route G-new-old "$NT" "$OLD" "$LR" & g=$!
route W-new-withdrawn-new "$NT" "$NEW" "-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=0" & w=$!
wait $g $w
c() { echo "== A: $1; B: $2"; python3 -I "$SP/cmp_rows.py" "$O/check4-route-$3.jsonl" "$O/check4-route-$4.jsonl" | sed 's/^/  /'; }
{ echo "# check 4: route_run.sh (SDP=1) on the 426, read in place. Base tree: git archive 8eec1e9b. New tree: $(cat "$NT/.commit" 2>/dev/null)."
  echo "# Modules: ccc4bb8af0f3 $(sha256sum < "$OLD" | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  c "base K-UI, reader ccc4bb8af0f3" "new K-UI, new reader" A-base-old E-new-new
  c "base K-UI, reader ccc4bb8af0f3" "base K-UI, new reader" A-base-old F-base-new
  c "base K-UI, reader ccc4bb8af0f3" "new K-UI, reader ccc4bb8af0f3" A-base-old G-new-old
  c "base K-UI, reader ccc4bb8af0f3" "new K-UI with the withdraw value 0, new reader" A-base-old W-new-withdrawn-new
  echo "== A: step 0's build sources with the host copy 0xFF8003FF; B: new K-UI, new reader (actual bytes)"
  python3 -I "$SP/cmp_rows.py" "$H/step0/outputs/route426-build-bit25.jsonl" "$O/check4-route-E-new-new.jsonl" | sed 's/^/  /'
} > "$O/check4-compare.txt"
cat "$O/check4-compare.txt"
