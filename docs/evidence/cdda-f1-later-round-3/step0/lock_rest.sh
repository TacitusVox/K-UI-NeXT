#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The rest of run.sh after its section 8 stopped at 425 (run 1, 14 December 2026): 425's model to the Maple
# initializer's return (8C0CCFB0) ended at its step limit (1.5 billion) without the hit, so no dump was taken there and
# lockcheck had nothing to read; run.sh's set -e ended the run. This script, with run.sh's tools and records left in
# WORK, writes 425's lock file and its gate words at the driver initializer's entry (that dump was taken), runs
# section 8 unchanged for the controls 752 and 859, the summary (425 marked "no dump at the Maple return"), run.sh's
# section 9 and its section 10's deletions.
# usage: B2_CORPUS=<corpus> lock_rest.sh WORK OUT STAGE_END
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS}"
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); END=${3:?stage end}; G="$B2_CORPUS/games"
EV="$R/docs/evidence"; SP="$EV/cdda-f1-later-round-1b-spec"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
waitall() { local p; for p in "$@"; do wait "$p"; done; }
gate() { # k fam init cell want
  local k=$1 fam=$2 init=$3 cell=$4 want=$5
  { echo "== $k (driver family $fam) at the driver initializer's entry ($init)"
    python3 -I -c "
import json,sys
h=json.load(open(sys.argv[1]))['hits'][0]
print('step %d pc %s sr %s (IMASK %d) pr %s sp %s' % (h['steps'],h['at'],h['sr'],(int(h['sr'],16)>>4)&15,h['pr'],h['sp']))" \
      "$OUT/model-$k-init.json"
    p1c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0x80000000 ))); p2c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0xa0000000 )))
    p1b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0x80000000 ))); p2b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0xa0000000 )))
    python3 -I "$SP/dumpwords.py" "$W/d/$k.init" "$p1c" "$p2c" "$p1b:1" "$p2b:1"; } >> "$OUT/gate-entry.txt"
}
n=0
while IFS="$(printf '\t')" read -r id X; do
  n=$((n+1)); k=${id%%-*}; B="${X%/*}/IP.BIN"; REC="$W/rec/rec.$n"
  case $k in 425|752|859) ;; *) continue ;; esac
  if [ ! -f "$REC" ]; then echo "== $k: no READY record" > "$OUT/lock-$k-maple.json"; continue; fi
  facts=$("$W/bin/lockcheck" "$X" "$REC")
  init=$(echo "$facts" | js "d['driver_initializer']"); lc=$(echo "$facts" | js "d['layout_call']")
  cell=$(echo "$facts" | js "d['lock_cell']"); want=$(echo "$facts" | js "d['lock_expected']")
  fam=$(echo "$facts" | js "d['driver_family']")
  back=$(printf %08x $((0x$lc + 4)))
  pool=$(sed -n "${n}p" "$W/rec/rows.jsonl" | js "d['pool']"); payload=$(printf %08X $((0x$pool + 0x20)))
  if [ "$k" = 425 ]; then
    { echo "== $k: driver family $fam; lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
      echo "$facts"
      echo "no dump at the Maple initializer's return: model-$k-maple.json ended at its step limit without the hit"; } > "$OUT/lock-$k-maple.json"
    gate "$k" "$fam" "$init" "$cell" "$want"
    rm -f "${W:?}/d/${k:?}.init"; continue
  fi
  wc=$(printf %08x $((0x$cell & 0x1fffffff))); wb=$(printf %08x $((0x$want & 0x1fffffff)))
  P=()
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.init" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$init" 1 < /dev/null \
    > "$OUT/model-$k-init.json" 2> "$OUT/model-$k-init.err" & P+=($!)
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.maple" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$back" 1 < /dev/null \
    > "$OUT/model-$k-maple.json" 2> "$OUT/model-$k-maple.err" & P+=($!)
  waitall "${P[@]}"; P=()
  if [ -f "$W/d/$k.maple" ]; then
    { echo "== $k: driver family $fam; lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
      "$W/bin/lockcheck" "$X" "$REC" "$W/d/$k.maple" "$payload"; } > "$OUT/lock-$k-maple.json"
    "$W/bin/terms" "$X" "$REC" "$W/d/$k.maple" "$payload" > "$OUT/terms-$k.txt" || true
  else
    { echo "== $k: driver family $fam; lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
      echo "$facts"
      echo "no dump at the Maple initializer's return: model-$k-maple.json ended without the hit"; } > "$OUT/lock-$k-maple.json"
  fi
  if [ -f "$W/d/$k.init" ]; then gate "$k" "$fam" "$init" "$cell" "$want"; fi
  for f in "$k.init" "$k.maple"; do rm -f "${W:?}/d/${f:?}"; done
done < "$W/paths7.tsv"
python3 -I - "$OUT" 1284 1285 206 207 425 752 859 > "$OUT/lock-summary.txt" <<'PY'
import json, sys, os
out = sys.argv[1]
print('program  family  lock cell word / expected  manager / initial  proof (live_prepare)  terms held/refused  refused not set by the submission  verdict')
for k in sys.argv[2:]:
    lines = open(os.path.join(out, 'lock-%s-maple.json' % k)).read().splitlines()
    if len(lines) < 2: print(k, 'no record'); continue
    d = json.loads(lines[1])
    if len(lines) > 2 and lines[2].startswith('no dump'):
        print('%-8s %-7s lock cell %s / expected %s; manager initial %s  NOT RUN: %s' % (k, d['driver_family'],
              d['lock_cell'], d['lock_expected'], d['manager_initial'], lines[2]))
        continue
    dm = d.get('dump', {}); fs = d.get('first_submission', {})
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

# 9. The inputs.
{ echo "stage end $END (run.sh run 1; lock_rest.sh for 425 to 859)"
  ( cd "$R" && sha256sum docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui \
      docs/evidence/cdda-f1-later-round-1b-spec/route_run.sh docs/evidence/cdda-f1-later-round-1b-spec/terms.c \
      docs/evidence/cdda-f1-later-round-1b-spec/p2join.py docs/evidence/cdda-f1-later-round-1b-spec/cmp_rows.py \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/lockcheck.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/drivers426.c \
      docs/evidence/cdda-f1-later-round-3-spec/step0_late.sh docs/evidence/cdda-f1-later-round-3-spec/late_points.py \
      docs/evidence/cdda-f1-later-round-3-spec/lease_guard.py docs/evidence/cdda-f1-later-round-3-spec/late_probe.c \
      docs/evidence/cdda-f1-later-round-3-spec/make_emu_late.py docs/evidence/cdda-f1-later-round-3-spec/module_bits.py )
  ( cd "$W/mod" && sha256sum module-fd8.kui module-ff8.kui | sed 's#  #  $W/mod/#' )
  ( cd "$W/bin" && sha256sum emu_r3s.c emu_late.c | sed 's#  #  $W/bin/#' )
  ( cd "$G" && for p in $(cut -f1 "$W/paths7.tsv"); do sha256sum "$p/1ST_READ.BIN" "$p/IP.BIN"; done | sed 's#  #  <games>/#' )
  echo "426 paths read: $(wc -l < "$W/paths426.txt")"
  echo "host cc: $(cc --version | head -1); python: $(python3 --version)"; } > "$OUT/inputs.txt"

# 10. The record files and the dumps hold program-derived data: delete them.
for f in $(ls "$W/rec"); do rm -f "${W:?}/rec/${f:?}"; done
for f in $(ls "$W/d"); do rm -f "${W:?}/d/${f:?}"; done
for f in $(ls "$W/s0/rec"); do rm -f "${W:?}/s0/rec/${f:?}"; done
for f in $(ls "$W/s0/d"); do rm -f "${W:?}/s0/d/${f:?}"; done
echo "done: $OUT"
