#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1, check 4 (docs/cdda-disc-check-a1-spec.md 6): K-UI's answers with the actual file. Round 3's route E
# (its check4.sh: round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI switches; read in place) with K-UI
# 24e67e824a4c's tree (git archive 24e67e82) and the new reader: every row equal to round 3's
# outputs/check4-route-E-new-new.jsonl, the module's digest aside. READY 195.
# usage: B2_CORPUS=... check4.sh KUI_TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
KT=$(readlink -f "$1"); NEW=$(readlink -f "$2"); O=$(readlink -f "$3")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
SDP=1 EXTRA_DEF="$R2 $F2 $LR" bash "$SP/route_run.sh" "$KT" "$NEW" "$O/check4-route-E-a1.jsonl" > "$O/check4-route-E-a1.log" 2>&1
sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g" "$O/check4-route-E-a1.log"
{ echo "# check 4: route_run.sh (SDP=1) on the 426, read in place. K-UI tree: $(cat "$KT/.commit" 2>/dev/null || echo "$KT")."
  echo "# Modules: round 3's run 40a75f064390 $(sha256sum < $EV/cdda-f1-later-round-3/retail-native-cdda-40a75f064390.kui | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  echo "== A: round 3's route E (K-UI 24e67e824a4c, reader 40a75f064390); B: K-UI 24e67e824a4c, the new reader"
  python3 -I "$SP/cmp_rows.py" "$EV/cdda-f1-later-round-3/outputs/check4-route-E-new-new.jsonl" "$O/check4-route-E-a1.jsonl" | sed 's/^/  /'
} > "$O/check4-compare.txt"
cat "$O/check4-compare.txt"
