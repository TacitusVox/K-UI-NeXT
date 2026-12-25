#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of the F-1 later kinds round 3 build (docs/cdda-f1-later-round-3-spec.md sections 0 and 5), on the build's
# own tree at the real stage end, before commit 1. Host only.
#
# The base is round 1b's pair (K-UI 8eec1e9b3db7, reader ccc4bb8af0f3, source 8eec1e9b), so every K-UI harness run
# carries rounds 2's and 1b's K-UI switches; the host-only module copies of the accepted reader 36dda6dc085a publish
# round 1b's word 0xFD8003FF and the new word 0xFF8003FF (bit 25); the stage's tools are built with round 1b's
# stage switches and this round's.
#   1-3  K-UI's launch check over the 426 (round 1b's route_run.sh, SDP=1), base and build, both words, withdrawn
#   4-5  the driver census (the diagnosis's drivers426.c) and the census guard (round 1b's p2join.py)
#   6    the spec's step0_late.sh for the five (F-1's review of a row on the model's memory) at the real stage end
#   7    the spec's late_points.py (the route admission and the late rule at the heap call and at the first drive
#        call) and lease_guard.py (the lease across the late set-up) for the five
#   8    the standing check (the first submission on the model; round 1b's step 0 section 9) for the five and the
#        controls Monaco Grand Prix (US, 752) and POD SpeedZone (US, 859)
# tree:  git archive 8eec1e9b (src include tests); proto: this worktree's src include tests (the build's sources).
# The owner's programs are read in place (B2_CORPUS) by the compiled tools and python3 -I scripts kept outside
# their folder. The model's dumps and K-UI's record files stay in WORK and are deleted at the end.
# usage: B2_CORPUS=<corpus> run.sh WORK OUT STAGE_END
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS to the corpus (games/ and library.json)}"
export B2_CORPUS
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); END=${3:?stage end}; G="$B2_CORPUS/games"
EV="$R/docs/evidence"; SP="$EV/cdda-f1-later-round-1b-spec"; S3="$EV/cdda-f1-later-round-3-spec"
D="$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis"; S1="$EV/cdda-f1-later-round-1-step0"
mkdir -p "$W/tree" "$W/proto" "$W/bin" "$W/d" "$W/mod" "$W/r426" "$W/rec" "$W/s0src" "$OUT"
CORE=src/core
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"
# The stage's switches: round 1's step-0 defines, rounds 2's and 1b's, and this round's.
SD="$(cat "$S1/stage_defs_host.txt") -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_LATE_ROUTE=1"
waitall() { local p; for p in "$@"; do wait "$p"; done; }

# 1. The trees.
git -C "$R" archive 8eec1e9b src include tests | tar -x -C "$W/tree"
( cd "$R" && tar -c src include tests ) | tar -x -C "$W/proto"
{ echo "tree: git archive 8eec1e9b ($(git -C "$R" rev-parse 8eec1e9b))"
  echo "proto: $(git -C "$R" rev-parse HEAD) with the working tree's src include tests; diff against HEAD:"
  git -C "$R" diff HEAD --stat -- src include tests Makefile.dc Makefile.vmu-native-toy-suite
  git -C "$R" status --porcelain --untracked-files=all -- src include tests | grep '^??' || true
  echo "proto diff SHA-256 $(git -C "$R" diff HEAD -- src include tests Makefile.dc Makefile.vmu-native-toy-suite | sha256sum | cut -c1-64)"
  echo "new header SHA-256 $(sha256sum < "$R/include/kui/native_sdk_sci_late.h" | cut -c1-64)"
} > "$OUT/trees.txt"

# 2. Host-only copies of the accepted reader 36dda6dc085a: round 1b's word 0xFD8003FF and 0xFF8003FF (bit 25).
M="$EV/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui"
python3 -I "$S3/module_bits.py" "$M" 05800000 "$W/mod/module-fd8.kui"
python3 -I "$S3/module_bits.py" "$M" 07800000 "$W/mod/module-ff8.kui"

# 3. K-UI's launch check over the 426 (SDP=1: the harness's reader carries the SDK proof record).
route() { # NAME TREE MODULE EXTRA_DEF
  SDP=1 EXTRA_DEF="$R2 $F2 $4" bash "$SP/route_run.sh" "$W/$2" "$W/mod/$3" "$W/r426/$1.jsonl" \
    2>&1 | sed "s#$W/##g; s#$B2_CORPUS#<corpus>#g" > "$W/r426/$1.log"
}
P=()
route base-fd8 tree module-fd8.kui "" & P+=($!)
route proto-ff8 proto module-ff8.kui "$LR" & P+=($!)
route proto-fd8 proto module-fd8.kui "$LR" & P+=($!)
waitall "${P[@]}"; P=()
route proto-withdrawn-ff8 proto module-ff8.kui "-DKUI_NATIVE_LATE_ROUTE=1" & P+=($!)
route base-ff8 tree module-ff8.kui "" & P+=($!)
route proto-off-ff8 proto module-ff8.kui "" & P+=($!)
waitall "${P[@]}"; P=()
cmp_rows() { python3 -I "$SP/cmp_rows.py" "$W/r426/$1.jsonl" "$W/r426/$2.jsonl"; }
{ echo "A: base-fd8 (round 1b's K-UI, word 0xFD8003FF); B: proto-ff8 (the build's K-UI, word 0xFF8003FF)"
  cmp_rows base-fd8 proto-ff8; } > "$OUT/compare-build-bit25.txt"
{ echo "A: base-fd8; B: proto-fd8 (the build's K-UI, round 1b's word 0xFD8003FF)"
  cmp_rows base-fd8 proto-fd8; } > "$OUT/compare-build-round1b-word.txt"
{ echo "A: base-fd8; B: proto-withdrawn-ff8 (the build's K-UI with the withdraw value 0, word 0xFF8003FF)"
  cmp_rows base-fd8 proto-withdrawn-ff8; } > "$OUT/compare-build-withdrawn-bit25.txt"
{ echo "A: base-fd8; B: base-ff8 (round 1b's K-UI with the word 0xFF8003FF)"
  cmp_rows base-fd8 base-ff8; } > "$OUT/compare-base-kui-bit25.txt"
{ echo "A: base-fd8; B: proto-off-ff8 (the build's tree with the switch off, word 0xFF8003FF)"
  cmp_rows base-fd8 proto-off-ff8; } > "$OUT/compare-build-switch-off.txt"
cp "$W/r426/proto-ff8.jsonl" "$OUT/route426-build-bit25.jsonl"
{ ( cd "$W/r426" && sha256sum ./*.jsonl ); for f in "$W"/r426/*.log; do echo "== ${f##*/}"; cat "$f"; done; } \
  > "$OUT/route426-runs.txt"

# 4. The driver census over the 426 (the diagnosis's drivers426.c), the build's tree with K-UI's form switch, as
#    round 1b's build census (this round changes no discovery: it must equal round 1b's).
( cd "$W/proto" && cc -std=c11 -O2 -w $SD -I include -I $CORE "$D/drivers426.c" $CORE/vmu_native_program.c \
    $CORE/vmu_native_discovery.c $CORE/vmu_native_layout.c $CORE/vmu_native_heap.c $CORE/vmu_native_exit.c \
    $CORE/vmu_native_patch.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
    "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/drivers426" )
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load()
for i in sorted(c): print(c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" > "$W/paths426.txt"
xargs -d '\n' "$W/bin/drivers426" < "$W/paths426.txt" | sed "s#\"path\":\"$G/#\"path\":\"<games>/#" > "$W/drivers426.jsonl"
{ echo "paths $(wc -l < "$W/paths426.txt")"
  if cmp -s "$EV/cdda-f1-later-round-1b-step0/outputs/drivers426-build.jsonl" "$W/drivers426.jsonl"; then
    echo "the build's census equals round 1b's build census (cdda-f1-later-round-1b-step0/outputs/drivers426-build.jsonl)"
  else echo "the build's census DIFFERS from round 1b's"; fi
  ( cd "$W" && sha256sum drivers426.jsonl ); } > "$OUT/census.txt"

# 5. The census guard: every READY record whose driver keeps a cached lock pointer while its program stores the P2
#    alias into that lock cell (round 1b's p2join.py on the diagnosis's outputs), round 1b's K-UI and the build's.
python3 -I "$SP/p2join.py" "$D/outputs/normalizers.jsonl" "$D/outputs/startform.jsonl" "$W/drivers426.jsonl" \
  "$W/drivers426.jsonl" "$W/r426/base-fd8.jsonl" "$W/r426/proto-ff8.jsonl" > "$OUT/p2join.txt"
python3 -I - "$OUT/p2join.txt" > "$OUT/census-guard.txt" <<'PY'
import re, sys
base, build = [], []
for l in open(sys.argv[1]):
    m = re.match(r'(\S+)\s+form .* family 2 -> 2; route (\S+) -> (\S+)', l)
    if not m: continue
    if m.group(2) == 'READY': base.append(m.group(1))
    if m.group(3) == 'READY': build.append(m.group(1))
print('census guard (cached-lock READY records with a P2 store): round 1b\'s K-UI then the build\'s')
for i in base: print('  base:  ' + i)
for i in build: print('  build: ' + i)
print('added by the build:', ' '.join(sorted(set(build) - set(base))) or 'none')
PY

# 6. The spec's step0_late.sh for the five at the real stage end, with round 1's step-0 tools and the stage
#    defines above (s0src: round 1's step-0 folder with this round's stage_defs_host.txt).
cp "$S1"/stage_check.c "$S1"/lease_at_return.c "$S1"/route_at_call.c "$W/s0src/"
printf '%s\n' "$SD" > "$W/s0src/stage_defs_host.txt"
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" \
  "$W/bin/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/bin/emu_r3s.c" | sha256sum -c - > /dev/null
python3 -I "$S3/make_emu_late.py" "$W/bin/emu_r3s.c" "$W/bin/emu_late.c"
cc -O2 -w "$W/bin/emu_r3s.c" -o "$W/bin/emu_r3s"; cc -O2 -w "$W/bin/emu_late.c" -o "$W/bin/emu_late"
EXTRA_DEF="$R2 $F2 $LR" bash "$S3/step0_late.sh" "$W/s0" "$W/s0src" "$W/proto" "$W/mod/module-ff8.kui" "$W/bin/emu_r3s" \
  "$END" 1284 1285 206 207 425 2>&1 | sed "s#$W/##g; s#$B2_CORPUS#<corpus>#g" > "$OUT/step0-late.txt"

# 7. The late points and the lease guard, for the five (late_probe built in the build's tree).
( cd "$W/proto" && cc -std=c11 -O2 -w $SD -I include -I $CORE "$S3/late_probe.c" $CORE/native_sdk_sci_route.c \
    $CORE/vmu_native_heap.c $CORE/vmu_native_program.c $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c \
    $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
    $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
    "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/late_probe" )
mkdir -p "$W/dumps"
python3 -I "$S3/late_points.py" "$G" "$W/bin/emu_late" "$W/bin/late_probe" "$EV/cdda-f1-study-2026-12-11/model-base.jsonl" \
  "$W/dumps" 200000000 425 1284 1285 206:3712448 207:3755200 > "$OUT/late-points.jsonl"
python3 -I "$S3/lease_guard.py" "$G" "$W/bin/emu_late" "$EV/cdda-f1-later-round-1-spec/models.txt" 200000000 \
  425 1284 1285 206 207 > "$OUT/lease-guard.jsonl"

# 8. The standing check (round 1b's step 0 section 9): K-UI's records of the seven from the build's tree (word
#    0xFF8003FF); the start-up model to the driver initializer's entry and to the Maple initializer's return (the
#    record's Maple call + 4), the lock cell and the lock byte watched, a dump at each; the worker's first-submission
#    proof (lockcheck.c) and every term (terms.c) on the return's dump with the record and the lease payload (the
#    pool + 0x20); the gate's words at the entry. 425's return dump is at its driver initializer's return (below).
SDP=1 EXTRA_DEF="$R2 $F2 $LR" DUMP="$W/rec" bash "$SP/route_run.sh" "$W/proto" "$W/mod/module-ff8.kui" \
  "$W/rec/rows.jsonl" 1284 1285 206 207 425 752 859 2>/dev/null
{ cut -f1 "$W/rec/paths.tsv"
  n=0; while IFS="$(printf '\t')" read -r id X; do n=$((n+1))
    if [ -f "$W/rec/rec.$n" ]; then echo "rec.$n wire $(head -c 1024 "$W/rec/rec.$n" | sha256sum | cut -c1-64)"; else echo "rec.$n none"; fi
  done < "$W/rec/paths.tsv"
  cat "$W/rec/rows.jsonl"; } > "$OUT/records.txt"
for tool in "$D/lockcheck.c:lockcheck" "$SP/terms.c:terms"; do
  ( cd "$W/proto" && cc -std=c11 -O2 -w $SD -I include -I $CORE "${tool%%:*}" \
      $CORE/vmu_native_resolution_cache.c $CORE/vmu_native_heap.c $CORE/vmu_native_program.c \
      $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c $CORE/vmu_native_live.c \
      $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
      $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
      "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/${tool##*:}" )
done
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
: > "$OUT/gate-entry.txt"
n=0
while IFS="$(printf '\t')" read -r id X; do
  n=$((n+1)); k=${id%%-*}; B="${X%/*}/IP.BIN"; REC="$W/rec/rec.$n"
  if [ ! -f "$REC" ]; then echo "== $k: no READY record" > "$OUT/lock-$k-maple.json"; continue; fi
  facts=$("$W/bin/lockcheck" "$X" "$REC")
  init=$(echo "$facts" | js "d['driver_initializer']"); lc=$(echo "$facts" | js "d['layout_call']")
  cell=$(echo "$facts" | js "d['lock_cell']"); want=$(echo "$facts" | js "d['lock_expected']")
  fam=$(echo "$facts" | js "d['driver_family']")
  back=$(printf %08x $((0x$lc + 4)))
  # 425: the owner's decision of 14 December. Its model never reaches the Maple initializer's return (8C0CCFB0: it
  # loops reading a05f810c and a05f6920 to the 1.5-billion-step limit; outputs-run1/model-425-maple.json), so its dump
  # is taken at the driver initializer's return, 8C1BB35C (the PR of its call from the layout wrapper), instead.
  if [ "$k" = 425 ]; then back=8c1bb35c; fi
  pool=$(sed -n "${n}p" "$W/rec/rows.jsonl" | js "d['pool']"); payload=$(printf %08X $((0x$pool + 0x20)))
  wc=$(printf %08x $((0x$cell & 0x1fffffff))); wb=$(printf %08x $((0x$want & 0x1fffffff)))
  P=()
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.init" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$init" 1 < /dev/null \
    > "$OUT/model-$k-init.json" 2> "$OUT/model-$k-init.err" & P+=($!)
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.maple" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$back" 1 < /dev/null \
    > "$OUT/model-$k-maple.json" 2> "$OUT/model-$k-maple.err" & P+=($!)
  waitall "${P[@]}"; P=()
  { echo "== $k: driver family $fam; lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
    "$W/bin/lockcheck" "$X" "$REC" "$W/d/$k.maple" "$payload"; } > "$OUT/lock-$k-maple.json"
  "$W/bin/terms" "$X" "$REC" "$W/d/$k.maple" "$payload" > "$OUT/terms-$k.txt" || true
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
done < <(cp "$W/rec/paths.tsv" "$W/paths7.tsv"; cat "$W/paths7.tsv")
python3 -I - "$OUT" 1284 1285 206 207 425 752 859 > "$OUT/lock-summary.txt" <<'PY'
import json, sys, os
out = sys.argv[1]
print('program  family  lock cell word / expected  manager / initial  proof (live_prepare)  terms held/refused  refused not set by the submission  verdict')
for k in sys.argv[2:]:
    p = os.path.join(out, 'lock-%s-maple.json' % k)
    lines = open(p).read().splitlines()
    if len(lines) < 2: print(k, 'no record'); continue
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

# 9. The inputs.
{ echo "stage end $END"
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
