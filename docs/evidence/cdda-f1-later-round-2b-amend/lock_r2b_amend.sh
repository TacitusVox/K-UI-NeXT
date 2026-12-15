#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 2b spec, step 0's standing check (round 1b's spec section 5; round 3's step 0 section 8) for
# the programs K-UI's prototype admits. REC holds K-UI's records (rec.N and paths.tsv, from round 1b's route_run.sh
# with DUMP, on the prototype tree with this study's switch). For each: the start-up model (round 1's emu_r3s) to
# the driver initializer's entry and to the Maple initializer's return (the record's Maple call + 4), the lock cell
# and the lock byte watched, a dump at each; the worker's first-submission proof (the V8 diagnosis's lockcheck.c) and
# every term (round 1b's terms.c) on the return's dump with the record and the lease payload (the pool + 0x20); the
# gate's words at the entry. The programs reach the model through pipes from catfile.py (python3 -I); lockcheck and
# terms read a temporary copy made by catfile.py. Dumps, copies and records are deleted at the end.
# Section 0's amendment (item 5): the study's lock_r2b.sh with two changes only. The work folder is under LOCK_TMP
# (a scratch folder on disk), not /dev/shm; and the tools are compiled with A1's stage switch
# (-DKUI_NATIVE_DISC_CHECK_PASS=1) as well, as A1's reader is built.
# usage: B2_CORPUS=... LOCK_TMP=<scratch dir> lock_r2b_amend.sh TREE REC OUT
set -euo pipefail
: "${B2_CORPUS:?}"
TREE=$(readlink -f "$1"); REC=$(readlink -f "$2"); OUT=$(readlink -f "$3"); G="$B2_CORPUS/games"
HERE=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$HERE" rev-parse --show-toplevel); EV="$R/docs/evidence"
SP="$EV/cdda-f1-later-round-1b-spec"; D="$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis"
S1="$EV/cdda-f1-later-round-1-step0"; CAT="$EV/cdda-f1-later-round-2-spec/catfile.py"
T=$(readlink -f "${LOCK_TMP:?set LOCK_TMP to a scratch folder}"); d=$(basename "$(mktemp -d -p "$T" r2block.XXXXXX)"); trap 'rm -rf "${T:?}/${d:?}"' EXIT; W=$T/$d
mkdir -p "$W/bin" "$W/d" "$W/p" "$OUT"
SD="$(cat "$S1/stage_defs_host.txt") -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_DISC_CHECK_PASS=1"
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" "$W/bin/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/bin/emu_r3s.c" | sha256sum -c - > /dev/null
cc -O2 -w "$W/bin/emu_r3s.c" -o "$W/bin/emu_r3s"
CORE=src/core
for tool in "$D/lockcheck.c:lockcheck" "$SP/terms.c:terms"; do
  ( cd "$TREE" && cc -std=c11 -O2 -w $SD -I include -I $CORE "${tool%%:*}" \
      $CORE/vmu_native_resolution_cache.c $CORE/vmu_native_heap.c $CORE/vmu_native_program.c \
      $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c $CORE/vmu_native_live.c \
      $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
      $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
      "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/${tool##*:}" )
done
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
: > "$OUT/gate-entry.txt"; ids=()
n=0
while IFS="$(printf '\t')" read -r id X; do
  n=$((n+1)); k=${id%%-*}; RF="$REC/rec.$n"
  if [ ! -f "$RF" ]; then echo "== $k: no READY record" > "$OUT/lock-$k-maple.json"; continue; fi
  ids+=("$k"); dir=$(basename "$(dirname "$X")")
  python3 -I "$CAT" "$G/$dir/1ST_READ.BIN" > "$W/p/$k.bin"
  facts=$("$W/bin/lockcheck" "$W/p/$k.bin" "$RF")
  init=$(echo "$facts" | js "d['driver_initializer']"); lc=$(echo "$facts" | js "d['layout_call']")
  cell=$(echo "$facts" | js "d['lock_cell']"); want=$(echo "$facts" | js "d['lock_expected']")
  fam=$(echo "$facts" | js "d['driver_family']"); back=$(printf %08x $((0x$lc + 4)))
  pool=$(python3 -I -c "import json,sys;print([json.loads(l) for l in open(sys.argv[1])][int(sys.argv[2])-1]['pool'])" "$OUT/records.jsonl" "$n")
  payload=$(printf %08X $((0x$pool + 0x20)))
  wc=$(printf %08x $((0x$cell & 0x1fffffff))); wb=$(printf %08x $((0x$want & 0x1fffffff)))
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.init" "$W/bin/emu_r3s" <(python3 -I "$CAT" "$G/$dir/IP.BIN") \
    <(python3 -I "$CAT" "$G/$dir/1ST_READ.BIN") 1500000000 "$init" 1 > "$OUT/model-$k-init.json" 2> "$OUT/model-$k-init.err" &
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.maple" "$W/bin/emu_r3s" <(python3 -I "$CAT" "$G/$dir/IP.BIN") \
    <(python3 -I "$CAT" "$G/$dir/1ST_READ.BIN") 1500000000 "$back" 1 > "$OUT/model-$k-maple.json" 2> "$OUT/model-$k-maple.err" &
  wait
  { echo "== $k: driver family $fam; lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
    "$W/bin/lockcheck" "$W/p/$k.bin" "$RF" "$W/d/$k.maple" "$payload"; } > "$OUT/lock-$k-maple.json"
  "$W/bin/terms" "$W/p/$k.bin" "$RF" "$W/d/$k.maple" "$payload" > "$OUT/terms-$k.txt" || true
  { echo "== $k (driver family $fam) at the driver initializer's entry ($init)"
    python3 -I -c "
import json,sys
h=json.load(open(sys.argv[1]))['hits'][0]
print('step %d pc %s sr %s (IMASK %d) pr %s sp %s' % (h['steps'],h['at'],h['sr'],(int(h['sr'],16)>>4)&15,h['pr'],h['sp']))" \
      "$OUT/model-$k-init.json"
    p1c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0x80000000 ))); p2c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0xa0000000 )))
    p1b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0x80000000 ))); p2b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0xa0000000 )))
    python3 -I "$SP/dumpwords.py" "$W/d/$k.init" "$p1c" "$p2c" "$p1b:1" "$p2b:1"; } >> "$OUT/gate-entry.txt"
  for f in "$k.init" "$k.maple"; do rm -f "${W:?}/d/${f:?}"; done
  rm -f "${W:?}/p/${k:?}.bin"
done < "$REC/paths.tsv"
python3 -I - "$OUT" "${ids[@]}" > "$OUT/lock-summary.txt" <<'PY'
import json, sys, os
out = sys.argv[1]
print('program  family  lock cell word / expected  manager / initial  proof (live_prepare)  terms held/refused  refused not set by the submission  verdict')
for k in sys.argv[2:]:
    lines = open(os.path.join(out, 'lock-%s-maple.json' % k)).read().splitlines()
    d = json.loads(lines[1]); dm = d.get('dump', {}); fs = d.get('first_submission', {})
    t = [json.loads(l) for l in open(os.path.join(out, 'terms-%s.txt' % k)) if l.startswith('{')]
    summary = [x for x in t if 'terms_held' in x][-1]
    refused = [x['term'] for x in t if x.get('holds') is False]
    lp = fs.get('live_prepare')
    ok = dm.get('lock_matches_family') and dm.get('manager_matches') and lp not in (-3, -5) and \
        summary['refused_not_set_by_submission'] == 0
    print('%-8s %-7s %s / %s  %s / %s  %s  %d/%d  %d  %s' % (k, d['driver_family'], dm.get('lock_cell_word'),
          d['lock_expected'], dm.get('manager_cell_word'), d['manager_initial'], lp, summary['terms_held'],
          summary['terms_refused'], summary['refused_not_set_by_submission'], 'PASS' if ok else 'REFUSED'))
    print('         refused terms: %s' % ('; '.join(refused) or 'none'))
PY
