#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S1, check 5 of the spec (docs/cdda-s1-zero-tail-cache-spec.md 7: K-UI's answers with the actual file). Fix A1's
# check4.sh (round 3's route E: round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI switches; read in place)
# with K-UI 24e67e824a4c's tree (git archive 24e67e82) and the new reader: every row equal to A1's
# outputs/check4-route-E-a1.jsonl, the module's digest aside. READY 195.
# usage: B2_CORPUS=... check5-kui.sh KUI_TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
KT=$(readlink -f "$1"); NEW=$(readlink -f "$2"); O=$(readlink -f "$3")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
SDP=1 EXTRA_DEF="$R2 $F2 $LR" bash "$SP/route_run.sh" "$KT" "$NEW" "$O/check5-route-E-s1.jsonl" > "$O/check5-route-E-s1.log" 2>&1
sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g; s#$KT#<K-UI 24e67e824a4c tree>#g" "$O/check5-route-E-s1.log"
{ echo "# K-UI's answers: route_run.sh (SDP=1) on the 426, read in place. K-UI tree: $(cat "$KT/.commit" 2>/dev/null || echo "$KT")."
  echo "# Modules: A1's run 75805fbde542 $(sha256sum < $EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  echo "== A: A1's route E (K-UI 24e67e824a4c, reader 75805fbde542); B: K-UI 24e67e824a4c, the new reader"
  python3 -I "$SP/cmp_rows.py" "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "$O/check5-route-E-s1.jsonl" | sed 's/^/  /'
} > "$O/check5-compare.txt"
cat "$O/check5-compare.txt"
