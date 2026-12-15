#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 4 (docs/cdda-s2-prefix-sha-spec.md 7): the 426 answers unchanged. Fix A1's check4.sh route (round 1b's
# route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI switches; read in place) with the commit's tree,
# -DKUI_NATIVE_ZERO_TAIL_MARKS=1 and the reader 75805fbde542: every row equal to A1's check4-route-E-a1.jsonl;
# READY 195.
# usage: B2_CORPUS=... check4.sh TREE OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
KT=$(readlink -f "$1"); O=$(readlink -f "$2"); MOD=$EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
SDP=1 EXTRA_DEF="$R2 $F2 $LR -DKUI_NATIVE_ZERO_TAIL_MARKS=1" bash "$SP/route_run.sh" "$KT" "$MOD" "$O/check4-route-E-s2.jsonl" > "$O/check4-route-E-s2.log" 2>&1
sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g; s#$KT#<tree>#g" "$O/check4-route-E-s2.log"
{ echo "# check 4: route_run.sh (SDP=1) on the 426, read in place. K-UI tree: commit $(git -C "$KT" rev-parse HEAD 2>/dev/null || echo "$KT")."
  echo "# Module: 75805fbde542 $(sha256sum < "$MOD" | cut -c1-64)"
  echo "== A: A1's check 4 (K-UI 24e67e824a4c's tree, reader 75805fbde542); B: the S2 tree with the switch, the same reader"
  python3 -I "$SP/cmp_rows.py" "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "$O/check4-route-E-s2.jsonl" | sed 's/^/  /'
  echo "byte-identical to A1's rows: $(cmp -s "$EV/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl" "$O/check4-route-E-s2.jsonl" && echo yes || echo no)"
  echo "READY rows: $(grep -c '"READY"' "$O/check4-route-E-s2.jsonl")"
} > "$O/check4-compare.txt"
cat "$O/check4-compare.txt"
