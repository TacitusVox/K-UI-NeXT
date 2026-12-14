#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# 425's standing lock check at the driver initializer's return (the owner's decision, 14 December 2026).
# Why this dump point differs from the other six's: 425's model to the Maple initializer's return (the record's Maple
# call 8C0CCFAC + 4 = 8C0CCFB0) never reaches it; it loops reading a05f810c and a05f6920 to its 1.5-billion-step limit
# (step0/outputs/model-425-maple.json). The driver initializer 8C1DAA50 is called from the layout wrapper with PR
# 8C1BB35C, so the model runs to 8C1BB35C (that call's return) with the lock cell and the lock byte watched, takes a
# dump there, and the worker's proof (lockcheck.c) and every term (terms.c) run on it with the round's record and the
# lease payload (the pool + 0x20), under section 0's pass rule. The record comes from K-UI's launch check of the
# build's tree with the word 0xFF8003FF (run.sh section 8's route_run.sh call, for 425 alone).
# usage: B2_CORPUS=<corpus> lock_425.sh WORK OUT [RETURN]
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS}"
export B2_CORPUS
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); BACK=${3:-8c1bb35c}
EV="$R/docs/evidence"; SP="$EV/cdda-f1-later-round-1b-spec"
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
mkdir -p "$W/rec425" "$W/d"
SDP=1 EXTRA_DEF="$R2 $F2 $LR" DUMP="$W/rec425" bash "$SP/route_run.sh" "$W/proto" "$W/mod/module-ff8.kui" \
  "$W/rec425/rows.jsonl" 425 2>/dev/null
IFS="$(printf '\t')" read -r id X < "$W/rec425/paths.tsv"
B="${X%/*}/IP.BIN"; REC="$W/rec425/rec.1"
facts=$("$W/bin/lockcheck" "$X" "$REC")
cell=$(echo "$facts" | js "d['lock_cell']"); want=$(echo "$facts" | js "d['lock_expected']")
fam=$(echo "$facts" | js "d['driver_family']"); init=$(echo "$facts" | js "d['driver_initializer']")
pool=$(sed -n 1p "$W/rec425/rows.jsonl" | js "d['pool']"); payload=$(printf %08X $((0x$pool + 0x20)))
wc=$(printf %08x $((0x$cell & 0x1fffffff))); wb=$(printf %08x $((0x$want & 0x1fffffff)))
env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/425.ret" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$BACK" 1 < /dev/null \
  > "$OUT/model-425-return.json" 2> "$OUT/model-425-return.err"
{ echo "== 425: driver family $fam; lock cell $cell, expected $want; driver initializer $init, its return $BACK (not the Maple initializer's return 8c0ccfb0, which the model never reaches); pool $pool, lease payload $payload; record $(head -c 1024 "$REC" | sha256sum | cut -c1-64)"
  "$W/bin/lockcheck" "$X" "$REC" "$W/d/425.ret" "$payload"; } > "$OUT/lock-425-return.json"
"$W/bin/terms" "$X" "$REC" "$W/d/425.ret" "$payload" > "$OUT/terms-425.txt" || true
python3 -I "$SP/dumpwords.py" "$W/d/425.ret" "$(printf %08x $(( (0x$cell & 0x1fffffff) | 0x80000000 )))" \
  "$(printf %08x $(( (0x$want & 0x1fffffff) | 0xa0000000 ))):1" > "$OUT/lock-425-return-words.txt"
for f in $(ls "$W/rec425"); do rm -f "${W:?}/rec425/${f:?}"; done
rm -f "${W:?}/d/425.ret"
