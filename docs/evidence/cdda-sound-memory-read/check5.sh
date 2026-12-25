#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 5 (docs/cdda-sound-memory-read-spec.md 7: K-UI's answers with the actual file). Round
# 2b's route E (cdda-f1-later-round-2b/check4.sh: round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's K-UI
# switches and round 2b's direct-restart switches; the 426 programs read in place) with K-UI fdec3387be2a's tree
# (git archive fdec3387, its .commit file beside) and the new reader's actual file. Every row must equal round 2b's
# outputs/check4-route-E-new-new.jsonl, the module's digest aside: READY 198, Roadsters READY. Then K-UI's
# production admission of the packaged reader on the CD music route (and be05b52800ec on the CART title route) in
# the same tree, as round 2b's gui.sh step route-packaged.
# usage: B2_CORPUS=... check5.sh KUI_TREE NEW_READER.kui OUTDIR
set -e
H=$(cd "$(dirname "$0")" && pwd); EV=$(git -C "$H" rev-parse --show-toplevel)/docs/evidence; SP=$EV/cdda-f1-later-round-1b-spec
KT=$(readlink -f "$1"); NEW=$(readlink -f "$2"); O=$(readlink -f "$3"); mkdir -p "$O"
CART=$EV/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui
BASE="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
HD="-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1"
SDP=1 EXTRA_DEF="$BASE $HD" bash "$SP/route_run.sh" "$KT" "$NEW" "$O/check5-route-E.jsonl" > "$O/check5-route-E.log" 2>&1
sed -i "s#$B2_CORPUS#<corpus>#g; s#$O/##g; s#$KT#<K-UI fdec3387be2a tree>#g" "$O/check5-route-E.log"
{ echo "# K-UI's answers: route_run.sh (SDP=1) on the 426, read in place. K-UI tree: git archive of $(cat "$KT/.commit")."
  echo "# Modules: round 2b's 9d30e9155a1e $(sha256sum < $EV/cdda-f1-later-round-2b/retail-native-cdda-9d30e9155a1e.kui | cut -c1-64); new $(sha256sum < "$NEW" | cut -c1-64)"
  echo "== A: round 2b's route E (K-UI fdec3387be2a, reader 9d30e9155a1e); B: K-UI fdec3387be2a, the new reader"
  python3 -I "$SP/cmp_rows.py" "$EV/cdda-f1-later-round-2b/outputs/check4-route-E-new-new.jsonl" "$O/check5-route-E.jsonl" | sed 's/^/  /'
  python3 -I - "$O/check5-route-E.jsonl" <<'PY'
import json, sys
rows = [json.loads(l) for l in open(sys.argv[1])]
print('  rows %d; READY %d' % (len(rows), sum(r['result'] == 'READY' for r in rows)))
for r in rows:
    if r['id'].startswith(('1018-', '1019-')): print('  %s: %s, record %s' % (r['id'], r['result'], r.get('record')))
PY
} > "$O/check5-compare.txt"
cat "$O/check5-compare.txt"
cd "$KT"
{ echo "make test-games-native-cdda-route CDDA_READER_MODULE=<the new reader> CDDA_CART_MODULE=<be05b52800ec>   (in the K-UI tree, git archive of $(cat .commit | cut -c1-12))"
  make --no-print-directory test-games-native-cdda-route CDDA_READER_MODULE="$NEW" CDDA_CART_MODULE="$CART" 2>&1; echo "exit $?"; } > "$O/check5-route-packaged.log"
sed -i "s#$KT#<K-UI tree>#g; s#$(dirname "$NEW")#<new reader dir>#g; s#$EV#docs/evidence#g" "$O/check5-route-packaged.log"
tail -2 "$O/check5-route-packaged.log"
