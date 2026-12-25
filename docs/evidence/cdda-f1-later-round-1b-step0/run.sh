#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of the F-1 later kinds round 1b build (docs/cdda-f1-later-round-1b-spec.md section 5): the spec's run.sh
# sections 3 to 9 on the build's own tree, with the standing check (the first submission on the model). Host only.
#
# The base is round 2's pair (K-UI 31305dc93085, reader 76ed0379abc9, source 31305dc9), so:
#   - every K-UI harness run carries round 2's K-UI switches (KUI_NATIVE_HEAP_RESTART_CALL and its withdraw value);
#   - the host-only module copies of the accepted reader 36dda6dc085a publish round 2's word 0xFD0003FF and the new
#     word 0xFD8003FF (bit 23);
#   - the stage check is built with round 2's stage switch as well, at the new reader's real stage end;
#   - the standing check runs for 1399 and 1400 and the controls 681 (MDK2 PAL) and 1232 (Star Wars Demolition PAL).
# tree:  git archive 31305dc9 (src include tests); proto: this worktree's src include tests (the build's sources).
#
# The owner's programs reach this run only as scratch copies (B2_CORPUS, a mirror written by python3 -I): the
# compiled tools read those copies. The model's dumps and K-UI's record files stay in WORK and are deleted at the end.
# usage: B2_CORPUS=<scratch mirror> run.sh WORK OUT STAGE_END
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS to the scratch mirror (games/ and library.json)}"
export B2_CORPUS
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); END=${3:?stage end}; G="$B2_CORPUS/games"
EV="$R/docs/evidence"; SP="$EV/cdda-f1-later-round-1b-spec"; D="$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis"
mkdir -p "$W/tree" "$W/proto" "$W/bin" "$W/d" "$W/mod" "$W/r426" "$W/s426" "$W/rec" "$OUT"
CORE=src/core
R2="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"
SD="$(cat "$EV/cdda-f1-later-round-1-step0/stage_defs_host.txt") -DKUI_NATIVE_HEAP_RESTART_CALL=1"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
V8J=1398-T36501M-VIGILANTE8-SECOND-BATTLE
V8E=1399-T13002D-VIGILANTE-8-SECOND-OFFENSE; V8U=1400-T13002N-VIGILANTE-8-SECOND-OFFENSE
MDK=681-T12501D-50-MDK2; SWD=1232-T13010D-05-STAR-WARS-DEMOLITION
waitall() { local p; for p in "$@"; do wait "$p"; done; }

# 1. The trees.
git -C "$R" archive 31305dc9 src include tests | tar -x -C "$W/tree"
( cd "$R" && tar -c src include tests ) | tar -x -C "$W/proto"
{ echo "tree: git archive 31305dc9 ($(git -C "$R" rev-parse 31305dc9))"
  echo "proto: $(git -C "$R" rev-parse HEAD) with the working tree's src include tests; diff against HEAD:"
  git -C "$R" diff HEAD --stat -- src include tests Makefile.dc Makefile.vmu-native-toy-suite
  echo "proto diff SHA-256 $(git -C "$R" diff HEAD -- src include tests Makefile.dc Makefile.vmu-native-toy-suite | sha256sum | cut -c1-64)"
} > "$OUT/trees.txt"

# 2. Host-only copies of the accepted reader 36dda6dc085a: round 2's word 0xFD0003FF and 0xFD8003FF (bit 23).
M="$EV/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui"
python3 -I "$EV/cdda-f1-later-round-3-spec/module_bits.py" "$M" 05000000 "$W/mod/module-fd.kui"
python3 -I "$EV/cdda-f1-later-round-3-spec/module_bits.py" "$M" 05800000 "$W/mod/module-fd8.kui"

# 3. K-UI's launch check over the 426 (the spec's section 3, round 2's switches in every run).
route() { # NAME TREE MODULE EXTRA_DEF SDP [ID...]
  local name=$1 tree=$2 module=$3 extra=$4 sdp=$5; shift 5
  SDP=$sdp EXTRA_DEF="$R2 $extra" bash "$SP/route_run.sh" "$W/$tree" "$W/mod/$module" "$W/r426/$name.jsonl" "$@" \
    2>&1 | sed "s#$W/##g; s#$B2_CORPUS#<corpus>#g" > "$W/r426/$name.log"
}
P=()
route base-fd tree module-fd.kui "" 0 & P+=($!)
route base-fd-sdp tree module-fd.kui "" 1 & P+=($!)
route proto-fd8-sdp proto module-fd8.kui "$F2" 1 & P+=($!)
route proto-fd-sdp proto module-fd.kui "$F2" 1 & P+=($!)
waitall "${P[@]}"; P=()
route proto-withdrawn-fd8-sdp proto module-fd8.kui "-DKUI_NATIVE_EARLY_P2_FORM2=1" 1 & P+=($!)
route base-fd8-sdp tree module-fd8.kui "" 1 & P+=($!)
route proto-off-fd-sdp proto module-fd.kui "" 1 & P+=($!)
waitall "${P[@]}"; P=()
cmp_rows() { python3 -I "$SP/cmp_rows.py" "$W/r426/$1.jsonl" "$W/r426/$2.jsonl"; }
{ echo "A: base-fd (the harness's builder module without the SDK proof record); B: base-fd-sdp (with it)"
  cmp_rows base-fd base-fd-sdp; } > "$OUT/compare-harness-sdp.txt"
{ echo "A: base-fd-sdp (round 2's K-UI, word 0xFD0003FF); B: proto-fd8-sdp (the build's K-UI, word 0xFD8003FF)"
  cmp_rows base-fd-sdp proto-fd8-sdp; } > "$OUT/compare-proto-bit23.txt"
{ echo "A: base-fd-sdp; B: proto-fd-sdp (the build's K-UI, round 2's word 0xFD0003FF)"
  cmp_rows base-fd-sdp proto-fd-sdp; } > "$OUT/compare-proto-round2-word.txt"
{ echo "A: base-fd-sdp; B: proto-withdrawn-fd8-sdp (the build's K-UI with the withdraw value 0, word 0xFD8003FF)"
  cmp_rows base-fd-sdp proto-withdrawn-fd8-sdp; } > "$OUT/compare-proto-withdrawn-bit23.txt"
{ echo "A: base-fd-sdp; B: base-fd8-sdp (round 2's K-UI with the word 0xFD8003FF)"
  cmp_rows base-fd-sdp base-fd8-sdp; } > "$OUT/compare-base-kui-bit23.txt"
{ echo "A: base-fd-sdp; B: proto-off-fd-sdp (the build's tree with the switch off)"
  cmp_rows base-fd-sdp proto-off-fd-sdp; } > "$OUT/compare-proto-switch-off.txt"
cp "$W/r426/base-fd-sdp.jsonl" "$OUT/route426-base-sdp.jsonl"
cp "$W/r426/proto-fd8-sdp.jsonl" "$OUT/route426-proto-bit23.jsonl"
{ ( cd "$W/r426" && sha256sum ./*.jsonl ); for f in "$W"/r426/*.log; do echo "== ${f##*/}"; cat "$f"; done; } \
  > "$OUT/route426-runs.txt"

# 4. The driver census over the 426 (the diagnosis's drivers426.c), from the base tree and from the build's.
for t in tree proto; do
  f=""; [ "$t" = proto ] && f="-DKUI_NATIVE_EARLY_P2_FORM2=1"
  ( cd "$W/$t" && cc -std=c11 -O2 -w $SD $f -I include -I $CORE "$D/drivers426.c" $CORE/vmu_native_program.c \
      $CORE/vmu_native_discovery.c $CORE/vmu_native_layout.c $CORE/vmu_native_heap.c $CORE/vmu_native_exit.c \
      $CORE/vmu_native_patch.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
      "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/drivers426-$t" )
done
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load()
for i in sorted(c): print(c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" > "$W/paths426.txt"
for t in tree proto; do
  xargs -d '\n' "$W/bin/drivers426-$t" < "$W/paths426.txt" | sed "s#\"path\":\"$G/#\"path\":\"<games>/#" \
    > "$W/drivers426-$t.jsonl"
done
cp "$W/drivers426-proto.jsonl" "$OUT/drivers426-build.jsonl"
{ echo "paths $(wc -l < "$W/paths426.txt")"
  if cmp -s "$D/outputs/drivers426.jsonl" "$W/drivers426-tree.jsonl"; then
    echo "base census equals the diagnosis's outputs/drivers426.jsonl"; else echo "base census DIFFERS from the diagnosis's"; fi
  if cmp -s "$SP/outputs/drivers426-proto.jsonl" "$W/drivers426-proto.jsonl"; then
    echo "the build's census equals the spec's outputs/drivers426-proto.jsonl"; else echo "the build's census DIFFERS from the spec's"; fi
  ( cd "$W" && sha256sum drivers426-tree.jsonl drivers426-proto.jsonl )
  python3 -I "$SP/cmp_drivers.py" "$W/drivers426-tree.jsonl" "$W/drivers426-proto.jsonl"; } > "$OUT/census.txt"

# 5. The family 2 programs with a P2 store, joined with the censuses and the route rows; the standing check's census
#    guard: every READY record whose driver keeps a cached lock pointer while its program stores the P2 alias.
python3 -I "$SP/p2join.py" "$D/outputs/normalizers.jsonl" "$D/outputs/startform.jsonl" "$W/drivers426-tree.jsonl" \
  "$W/drivers426-proto.jsonl" "$W/r426/base-fd-sdp.jsonl" "$W/r426/proto-fd8-sdp.jsonl" > "$OUT/p2join.txt"
{ echo "census guard (cached-lock READY records with a P2 store), base then build:"
  grep -E 'family 2 -> 2; route READY' "$OUT/p2join.txt" | awk '{print "  build: " $1}'
  grep -E 'family 2 -> .*; route READY ->' "$OUT/p2join.txt" | awk '{print "  base:  " $1}'; } > "$OUT/census-guard.txt"

# 6. The second form's head check and its pool in closed form.
for x in "$V8J:8c05b720" "$V8E:8c05ba60" "$V8U:8c05ba60"; do
  echo "== ${x%%:*}, head ${x##*:}"; python3 -I "$SP/head_entries.py" "$G/${x%%:*}/1ST_READ.BIN" "${x##*:}"
done > "$OUT/head-entries.txt"
for x in "$V8J:8c055cb4" "$V8E:8c055c74" "$V8U:8c055c74"; do
  echo "${x%%:*} $(python3 -I "$SP/form2_pool.py" "$G/${x%%:*}/1ST_READ.BIN" "${x##*:}")"
done > "$OUT/form2-pool.txt"

# 7. The reader's stage over every READY record at the new reader's real stage end: the build's K-UI's records
#    (word 0xFD8003FF) through round 2's stage and the build's; round 2's K-UI's records through both.
stage() { # NAME K_TREE MODULE K_DEF
  SDP=1 K_DEF="$R2 $4" R_BASE_EXTRA="-DKUI_NATIVE_HEAP_RESTART_CALL=1" \
    R_EXTRA="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1" NAMED=1399:8CFFFF8C,1400:8CFFFF90 \
    bash "$HERE/stage_f2b.sh" "$W/$2" "$W/tree" "$W/proto" "$W/mod/$3" "$END" "$W/s426/$1" 2>&1 \
    | sed "s#$W/##g; s#$B2_CORPUS#<corpus>#g" > "$W/s426/$1.txt"
}
stage build-records proto module-fd8.kui "$F2" & P+=($!)
stage base-records tree module-fd.kui "" & P+=($!)

# 8. K-UI's records of the four programs from the build's tree (rec.N the Nth line of paths.tsv: 1232, 1399, 1400,
#    681 in the corpus's order).
SDP=1 EXTRA_DEF="$R2 $F2" DUMP="$W/rec" bash "$SP/route_run.sh" "$W/proto" "$W/mod/module-fd8.kui" "$W/rec/rows.jsonl" \
  681 1232 1399 1400 2>/dev/null
waitall "${P[@]}"; P=()
cp "$W/s426/build-records.jsonl" "$OUT/stage426-build-records.jsonl"
cp "$W/s426/build-records.txt" "$OUT/stage426-build-records.txt"
{ cat "$W/s426/base-records.txt"; ( cd "$W/s426" && sha256sum base-records.jsonl ); } > "$OUT/stage426-base-records.txt"
{ cut -f1 "$W/rec/paths.tsv"
  for i in 1 2 3 4; do echo "rec.$i wire $(head -c 1024 "$W/rec/rec.$i" | sha256sum | cut -c1-64)"; done
  cat "$W/rec/rows.jsonl"; } > "$OUT/records.txt"

# 9. The standing check (section 5): the start-up model to the driver initializer's entry and to the Maple
#    initializer's return (the record's Maple call + 4), the lock cell and the lock byte watched, a dump at each;
#    the worker's first-submission proof (lockcheck.c) and every term (terms.c) on the return's dump with the record
#    and the lease payload (the pool + 0x20); the gate's words at the entry.
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" \
  "$W/bin/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/bin/emu_r3s.c" | sha256sum -c - > /dev/null
cc -O2 -w "$W/bin/emu_r3s.c" -o "$W/bin/emu_r3s"
for tool in "$D/lockcheck.c:lockcheck" "$SP/terms.c:terms"; do
  ( cd "$W/proto" && cc -std=c11 -O2 -w $SD -DKUI_NATIVE_EARLY_P2_FORM2=1 -I include -I $CORE "${tool%%:*}" \
      $CORE/vmu_native_resolution_cache.c $CORE/vmu_native_heap.c $CORE/vmu_native_program.c \
      $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c $CORE/vmu_native_live.c \
      $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
      $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
      "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/${tool##*:}" )
done
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
js() { python3 -I -c "import sys,json;d=json.load(sys.stdin);print($1)"; }
n=0
while IFS="$(printf '\t')" read -r id X; do
  n=$((n+1)); k=${id%%-*}; B="${X%/*}/IP.BIN"; REC="$W/rec/rec.$n"
  facts=$("$W/bin/lockcheck" "$X" "$REC")
  init=$(echo "$facts" | js "d['driver_initializer']"); lc=$(echo "$facts" | js "d['layout_call']")
  cell=$(echo "$facts" | js "d['lock_cell']"); want=$(echo "$facts" | js "d['lock_expected']")
  back=$(printf %08x $((0x$lc + 4)))
  pool=$(sed -n "$((n+8))p" "$OUT/records.txt" | js "d['pool']"); payload=$(printf %08X $((0x$pool + 0x20)))
  wc=$(printf %08x $((0x$cell & 0x1fffffff))); wb=$(printf %08x $((0x$want & 0x1fffffff)))
  P=()
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.init" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$init" 1 < /dev/null \
    > "$OUT/model-$k-init.json" 2> "$OUT/model-$k-init.err" & P+=($!)
  env EMU_HW="$HW" EMU_WATCH="$wc,$wb" EMU_DUMP="$W/d/$k.maple" "$W/bin/emu_r3s" "$B" "$X" 1500000000 "$back" 1 < /dev/null \
    > "$OUT/model-$k-maple.json" 2> "$OUT/model-$k-maple.err" & P+=($!)
  waitall "${P[@]}"; P=()
  { echo "== $k: driver family $(echo "$facts" | js "d['driver_family']"); lock cell $cell, expected $want; driver initializer $init; Maple call $lc, return $back; pool $pool, lease payload $payload"
    "$W/bin/lockcheck" "$X" "$REC" "$W/d/$k.maple" "$payload"; } > "$OUT/lock-$k-maple.json"
  "$W/bin/terms" "$X" "$REC" "$W/d/$k.maple" "$payload" > "$OUT/terms-$k.txt" || true
  { echo "== $k at the driver initializer's entry ($init)"
    python3 -I -c "
import json,sys
h=json.load(open(sys.argv[1]))['hits'][0]
print('step %d pc %s sr %s (IMASK %d) pr %s sp %s' % (h['steps'],h['at'],h['sr'],(int(h['sr'],16)>>4)&15,h['pr'],h['sp']))" \
      "$OUT/model-$k-init.json"
    p1c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0x80000000 ))); p2c=$(printf %08x $(( (0x$cell & 0x1fffffff) | 0xa0000000 )))
    p1b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0x80000000 ))); p2b=$(printf %08x $(( (0x$want & 0x1fffffff) | 0xa0000000 )))
    python3 -I "$SP/dumpwords.py" "$W/d/$k.init" "$p1c" "$p2c" "$p1b:1" "$p2b:1"; } >> "$OUT/gate-entry.txt"
  for f in "$k.init" "$k.maple"; do rm -f "${W:?}/d/${f:?}"; done
done < <(cp "$W/rec/paths.tsv" "$W/paths4.tsv"; cat "$W/paths4.tsv")

# 10. The inputs.
{ echo "stage end $END"
  ( cd "$R" && sha256sum docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui \
      docs/evidence/cdda-f1-later-round-1b-spec/route_run.sh docs/evidence/cdda-f1-later-round-1b-spec/terms.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/lockcheck.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/drivers426.c \
      docs/evidence/cdda-f1-later-round-1-spec/stage_check.c docs/evidence/cdda-f1-later-round-1b-step0/stage_f2b.sh )
  ( cd "$W/mod" && sha256sum module-fd.kui module-fd8.kui | sed 's#  #  $W/mod/#' )
  ( cd "$G" && for p in "$V8J" "$V8E" "$V8U" "$MDK" "$SWD"; do sha256sum "$p/1ST_READ.BIN" "$p/IP.BIN"; done | sed 's#  #  <games>/#' )
  echo "426 paths read: $(wc -l < "$W/paths426.txt")"
  echo "host cc: $(cc --version | head -1); python: $(python3 --version)"; } > "$OUT/inputs.txt"

# 11. The record files hold program-derived data: delete them.
for f in rec.1 rec.2 rec.3 rec.4 paths.tsv rows.jsonl; do rm -f "${W:?}/rec/${f:?}"; done
echo "done: $OUT"
