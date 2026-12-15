#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S5, check 5 (docs/cdda-s5-cached-route-bind-spec.md 7: K-UI's answers with the actual file). Fix S1's
# check5-kui.sh (round 3's route E: round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI switches; the 426
# programs read in place) with a K-UI tree (git archive of the K-UI's commit) and the new reader's actual file: every
# row equal to S1's outputs/check5-route-E-s1.jsonl (K-UI 24e67e824a4c, reader 84b6a23bde6c), the module's digest
# aside. READY 195. For K-UI 5e555cf70a86 (fix S2) give EXTRA=-DKUI_NATIVE_ZERO_TAIL_MARKS=1, the switch its
# Makefile.dc sets on games_retail.o (S2's check 4 ran route E the same way).
# usage: B2_CORPUS=... [EXTRA=...] check5-kui.sh KUI_TREE KUI_LABEL NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
KT=$(readlink -f "$1"); KL=$2; NEW=$(readlink -f "$3"); O=$(readlink -f "$4")
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
SDP=1 EXTRA_DEF="$R2 $F2 $LR ${EXTRA:-}" bash "$SP/route_run.sh" "$KT" "$NEW" "$O/check5-route-E-$KL.jsonl" > "$O/check5-route-E-$KL.log" 2>&1
sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g; s#$KT#<K-UI $KL tree>#g" "$O/check5-route-E-$KL.log"
{ echo "# K-UI's answers: route_run.sh (SDP=1) on the 426, read in place. K-UI tree: git archive of $(cat "$KT/.commit"); extra switches: ${EXTRA:-none}."
  echo "# Modules: S1's run 84b6a23bde6c $(sha256sum < $EV/cdda-s1-zero-tail-cache/retail-native-cdda-84b6a23bde6c.kui | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  echo "== A: S1's route E (K-UI 24e67e824a4c, reader 84b6a23bde6c); B: K-UI $KL, the new reader"
  python3 -I "$SP/cmp_rows.py" "$EV/cdda-s1-zero-tail-cache/outputs/check5-route-E-s1.jsonl" "$O/check5-route-E-$KL.jsonl" | sed 's/^/  /'
} > "$O/check5-compare-$KL.txt"
cat "$O/check5-compare-$KL.txt"
