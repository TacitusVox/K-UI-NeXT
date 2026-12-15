#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 4 (docs/cdda-f1-later-round-2b-spec.md 5): K-UI's launch check over the 426 with the
# actual reader files (round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI switches in every run, this
# round's in the new tree's; read in place). Trees: BASE (git archive of the merge 92923eef: A1's K-UI source with
# remote Main) and NEW (git archive of the delivered K-UI's commit). Modules: A1's reader 75805fbde542 (b284a4a3...,
# 0xFF8003FF) and the new one (0xFFC003FF).
#   A base K-UI, A1's reader                     (A1's answer: READY 195)
#   F base K-UI, new reader                      (expected: no row differs from A, the word aside; after commit 1)
#   E new K-UI, new reader                       (expected: 1018, 1019, 169 UNSUPPORTED -> READY; 198; the records
#                                                 equal the prototype's 8aed6e06..., 4a8c7aa6..., d0398620...)
#   G new K-UI, A1's reader                      (expected: the three refused with the new line; 195)
#   W new K-UI with the withdraw value 0, new reader (expected: as G)
# and E against the study's prototype run (route426-proto-ffc.jsonl) and A against A1's check 4 rows.
# usage: B2_CORPUS=... check4.sh BASE_TREE NEW_TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
BT=$(readlink -f "$1"); NT=$(readlink -f "$2"); NEW=$(readlink -f "$3"); O=$(readlink -f "$4")
OLD=$EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
BASE="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
HD="-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
route() { # NAME TREE MODULE EXTRA
  SDP=1 EXTRA_DEF="$BASE $4" bash "$SP/route_run.sh" "$2" "$3" "$O/check4-route-$1.jsonl" > "$O/check4-route-$1.log" 2>&1
  sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g; s#$BT#base#g; s#$NT#new#g" "$O/check4-route-$1.log"; }
route A-base-old "$BT" "$OLD" "" & a=$!
route F-base-new "$BT" "$NEW" "" & f=$!
route E-new-new "$NT" "$NEW" "$HD" & e=$!
wait $a $f $e
route G-new-old "$NT" "$OLD" "$HD" & g=$!
route W-new-withdrawn-new "$NT" "$NEW" "-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=0" & w=$!
wait $g $w
C=$EV/cdda-f1-later-round-1-spec/compare426.py
c() { echo "== A: $1; B: $2"; python3 -I "$C" "$O/check4-route-$3.jsonl" "$O/check4-route-$4.jsonl" | sed 's/^/  /'; }
{ echo "# check 4: route_run.sh (SDP=1) on the 426, read in place. Base tree: git archive 92923eef. New tree: $(cat "$NT/.commit" 2>/dev/null)."
  echo "# Modules: A1 75805fbde542 $(sha256sum < "$OLD" | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  cmp -s "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "$O/check4-route-A-base-old.jsonl" \
    && echo "A = A1's check 4 rows (K-UI 24e67e824a4c, the same reader), byte for byte" || echo "A differs from A1's check 4 rows in bytes"
  c "base K-UI, A1's reader" "base K-UI, new reader" A-base-old F-base-new
  c "base K-UI, A1's reader" "new K-UI, new reader" A-base-old E-new-new
  c "base K-UI, A1's reader" "new K-UI, A1's reader" A-base-old G-new-old
  c "base K-UI, A1's reader" "new K-UI with the withdraw value 0, new reader" A-base-old W-new-withdrawn-new
  echo "== the study's prototype (route426-proto-ffc.jsonl) against E"
  python3 -I "$C" "$EV/cdda-f1-later-round-2b-spec/outputs/route426-proto-ffc.jsonl" "$O/check4-route-E-new-new.jsonl" | sed 's/^/  /'
  python3 -I - "$EV/cdda-f1-later-round-2b-spec/outputs/route426-proto-ffc.jsonl" "$O/check4-route-E-new-new.jsonl" <<'PY'
import json, sys
a = {r['id']: r for r in map(json.loads, open(sys.argv[1]))}; b = {r['id']: r for r in map(json.loads, open(sys.argv[2]))}
for i in ('1018-T22901D-50-ROADSTERS', '1019-T22901N-ROADSTERS-RC7', '169-6107174-COOL-BOARDERS-BURRRN'):
    print('  %s: %s, stored %s, record %s (prototype %s): %s' % (i, b[i]['result'], b[i].get('stored'), b[i]['record'],
          a[i]['record'], 'equal' if a[i]['record'] == b[i]['record'] else 'DIFFERENT'))
PY
} > "$O/check4-compare.txt"
cat "$O/check4-compare.txt"
