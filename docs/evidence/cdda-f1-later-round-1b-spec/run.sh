#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1's later kinds, round 1b spec (Vigilante 8: Second Offense as driver family 3, the second start-up form):
# every command behind ../../cdda-f1-later-round-1b-spec.md. Host only. Nothing here is packaged or run on a console.
#
# The owner's programs are read in place: by the compiled tools and K-UI's route harness (their paths as arguments)
# and by python3 -I scripts kept in this folder. The model's memory dumps and K-UI's records hold program-derived
# data: they stay in WORK and are deleted at the end. OUT receives ids, addresses, values, counts and digests only.
#
# usage: B2_CORPUS=<scratch>/cdaudio-20nov run.sh WORK OUT
# WORK: an empty scratch folder outside the corpus and the repository. About ten minutes here (4 cores).
set -euo pipefail
: "${B2_CORPUS:?set B2_CORPUS to the corpus folder (games/ and library.json)}"
export B2_CORPUS
HERE=$(cd "$(dirname "$0")" && pwd)
R=$(git -C "$HERE" rev-parse --show-toplevel)
W=$(readlink -f "$1"); OUT=$(readlink -f "$2"); G="$B2_CORPUS/games"
EV="$R/docs/evidence"; D="$EV/cdda-f1-later-round-1/console-2026-12-14/diagnosis"
mkdir -p "$W/tree" "$W/bin" "$W/d" "$W/mod" "$W/r426" "$W/s426" "$W/room" "$W/rec" "$OUT"
CORE=src/core
SD="$(cat "$EV/cdda-f1-later-round-1-step0/stage_defs_host.txt")"
F2="-DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1"
V8J=1398-T36501M-VIGILANTE8-SECOND-BATTLE
V8E=1399-T13002D-VIGILANTE-8-SECOND-OFFENSE; V8U=1400-T13002N-VIGILANTE-8-SECOND-OFFENSE
waitall() { local p; for p in "$@"; do wait "$p"; done; }

# 1. The trees: round 1's delivered source (K-UI e3690f642191 and the reader 005d600b1889 were built from it), and
#    the prototype: the same with proto.patch.
git -C "$R" archive e3690f64 src include tests | tar -x -C "$W/tree"
cp -a "$W/tree" "$W/proto"
patch -s -p1 -d "$W/proto" < "$HERE/proto.patch"

# 2. Host-only copies of the accepted reader 36dda6dc085a with more bits in its published word: round 1's word
#    0xFC0003FF (bit 26), and 0xFC8003FF (bit 26 and this round's bit 23). K-UI's harness reads only the word and
#    the lease of a module file.
M="$EV/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui"
python3 -I "$EV/cdda-f1-later-round-3-spec/module_bits.py" "$M" 04000000 "$W/mod/module-fc.kui"
python3 -I "$EV/cdda-f1-later-round-3-spec/module_bits.py" "$M" 04800000 "$W/mod/module-fc8.kui"

# 3. K-UI's launch check over the 426 (the CD music route, Virtual VMU Off, a first launch). SDP=1: the harness's
#    reader module carries the SDK proof record, as every delivered CD music reader does (section 9 below).
route() { # NAME TREE MODULE EXTRA_DEF SDP [ID...]
  local name=$1 tree=$2 module=$3 extra=$4 sdp=$5; shift 5
  SDP=$sdp EXTRA_DEF="$extra" bash "$HERE/route_run.sh" "$W/$tree" "$W/mod/$module" "$W/r426/$name.jsonl" "$@" \
    2>&1 | sed "s#$W/##g" > "$W/r426/$name.log"
}
P=()
route base-fc tree module-fc.kui "" 0 & P+=($!)
route base-fc-sdp tree module-fc.kui "" 1 & P+=($!)
route proto-fc8-sdp proto module-fc8.kui "$F2" 1 & P+=($!)
route proto-fc-sdp proto module-fc.kui "$F2" 1 & P+=($!)
waitall "${P[@]}"; P=()
route proto-withdrawn-fc8-sdp proto module-fc8.kui "-DKUI_NATIVE_EARLY_P2_FORM2=1" 1 & P+=($!)
route base-fc8-sdp tree module-fc8.kui "" 1 & P+=($!)
route proto-off-fc-sdp proto module-fc.kui "" 1 & P+=($!)
( export DEBUG=1; route base-fc-sdp-mdk2 tree module-fc.kui "" 1 681 682 ) & P+=($!)
waitall "${P[@]}"; P=()
cmp_rows() { python3 -I "$HERE/cmp_rows.py" "$W/r426/$1.jsonl" "$W/r426/$2.jsonl"; }
{ echo "A: base-fc (round 1's harness as it was); B: base-fc-sdp (the reader module with its SDK proof record)"
  cmp_rows base-fc base-fc-sdp; } > "$OUT/compare-harness-sdp.txt"
{ echo "A: base-fc-sdp; B: proto-fc8-sdp (the prototype K-UI, word 0xFC8003FF)"
  cmp_rows base-fc-sdp proto-fc8-sdp; } > "$OUT/compare-proto-bit23.txt"
{ echo "A: base-fc-sdp; B: proto-fc-sdp (the prototype K-UI, round 1's word 0xFC0003FF)"
  cmp_rows base-fc-sdp proto-fc-sdp; } > "$OUT/compare-proto-round1-word.txt"
{ echo "A: base-fc-sdp; B: proto-withdrawn-fc8-sdp (the prototype K-UI with the withdraw value 0, word 0xFC8003FF)"
  cmp_rows base-fc-sdp proto-withdrawn-fc8-sdp; } > "$OUT/compare-proto-withdrawn-bit23.txt"
{ echo "A: base-fc-sdp; B: base-fc8-sdp (round 1's K-UI with the word 0xFC8003FF)"
  cmp_rows base-fc-sdp base-fc8-sdp; } > "$OUT/compare-base-kui-bit23.txt"
{ echo "A: base-fc-sdp; B: proto-off-fc-sdp (the prototype tree with the switch off)"
  cmp_rows base-fc-sdp proto-off-fc-sdp; } > "$OUT/compare-proto-switch-off.txt"
cp "$W/r426/base-fc-sdp.jsonl" "$OUT/route426-base-sdp.jsonl"
cp "$W/r426/proto-fc8-sdp.jsonl" "$OUT/route426-proto-bit23.jsonl"
cp "$W/r426/base-fc-sdp-mdk2.jsonl.debug" "$OUT/mdk2-builder.jsonl"
{ ( cd "$W/r426" && sha256sum ./*.jsonl ); for f in "$W"/r426/*.log; do echo "== ${f##*/}"; cat "$f"; done; } \
  > "$OUT/route426-runs.txt"

# 4. The driver census over the 426 (the diagnosis's drivers426.c), from the base tree and from the prototype.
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
cp "$W/drivers426-proto.jsonl" "$OUT/drivers426-proto.jsonl"
{ echo "paths $(wc -l < "$W/paths426.txt")"
  if cmp -s "$D/outputs/drivers426.jsonl" "$W/drivers426-tree.jsonl"; then
    echo "base census equals the diagnosis's outputs/drivers426.jsonl"; else echo "base census DIFFERS from the diagnosis's"; fi
  ( cd "$W" && sha256sum drivers426-tree.jsonl drivers426-proto.jsonl )
  python3 -I "$HERE/cmp_drivers.py" "$W/drivers426-tree.jsonl" "$W/drivers426-proto.jsonl"; } > "$OUT/census.txt"

# 5. The family 2 programs with a P2 store (the diagnosis's scan), joined with the censuses and the route rows.
python3 -I "$HERE/p2join.py" "$D/outputs/normalizers.jsonl" "$D/outputs/startform.jsonl" "$W/drivers426-tree.jsonl" \
  "$W/drivers426-proto.jsonl" "$W/r426/base-fc-sdp.jsonl" "$W/r426/proto-fc8-sdp.jsonl" > "$OUT/p2join.txt"

# 6. The second form's head check and its pool in closed form, for the three programs that have the form.
for x in "$V8J:8c05b720" "$V8E:8c05ba60" "$V8U:8c05ba60"; do
  echo "== ${x%%:*}, head ${x##*:}"; python3 -I "$HERE/head_entries.py" "$G/${x%%:*}/1ST_READ.BIN" "${x##*:}"
done > "$OUT/head-entries.txt"
for x in "$V8J:8c055cb4" "$V8E:8c055c74" "$V8U:8c055c74"; do
  echo "${x%%:*} $(python3 -I "$HERE/form2_pool.py" "$G/${x%%:*}/1ST_READ.BIN" "${x##*:}")"
done > "$OUT/form2-pool.txt"

# 7. The reader's stage over every READY record (round 1's stage_check.c): the prototype K-UI's records through
#    round 1's stage and the prototype stage; and round 1's K-UI's records through both.
stage() { # NAME K_TREE MODULE K_DEF
  SDP=1 K_DEF="$4" R_EXTRA="-DKUI_NATIVE_EARLY_P2_FORM2=1" NAMED=1399:8CFFFF8C,1400:8CFFFF90 \
    bash "$HERE/stage_f2.sh" "$W/$2" "$W/tree" "$W/proto" "$W/mod/$3" 8CED6728 "$W/s426/$1" 2>&1 \
    | sed "s#$W/##g" > "$W/s426/$1.txt"
}
stage proto-records proto module-fc8.kui "$F2" & P+=($!)
stage base-records tree module-fc.kui "" & P+=($!)

# 8. K-UI's records of 1399 and 1400 from the prototype, for the model checks (rec.1 1399, rec.2 1400).
SDP=1 EXTRA_DEF="$F2" DUMP="$W/rec" bash "$HERE/route_run.sh" "$W/proto" "$W/mod/module-fc8.kui" "$W/rec/rows.jsonl" \
  1399 1400 2>/dev/null
waitall "${P[@]}"; P=()
cp "$W/s426/proto-records.jsonl" "$OUT/stage426-proto-records.jsonl"
cp "$W/s426/proto-records.txt" "$OUT/stage426-proto-records.txt"
{ cat "$W/s426/base-records.txt"; ( cd "$W/s426" && sha256sum base-records.jsonl ); } > "$OUT/stage426-base-records.txt"
{ cut -f1 "$W/rec/paths.tsv"
  for i in 1 2; do echo "rec.$i wire $(head -c 1024 "$W/rec/rec.$i" | sha256sum | cut -c1-64)"; done
  cat "$W/rec/rows.jsonl"; } > "$OUT/records.txt"

# 9. The start-up model (round 1's, as step 0 and the diagnosis generated it), to the driver's initializer entry
#    (8C03BB9C: where the coherence gate runs) and to the Maple initializer's return (8C05BAF6); the lock cell
#    0C0305F8 and the lock byte 0C0305FC watched. Then the worker's first-submission proof (the diagnosis's
#    lockcheck.c) and every term of it (terms.c) on the return's memory, and the gate's words at the entry.
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" \
  "$W/bin/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/bin/emu_r3s.c" | sha256sum -c - > /dev/null
cc -O2 -w "$W/bin/emu_r3s.c" -o "$W/bin/emu_r3s"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
model() { # NAME PROGRAM DUMP BREAK
  env EMU_HW="$HW" EMU_WATCH=0c0305f8,0c0305fc EMU_DUMP="$W/d/$3" "$W/bin/emu_r3s" "$G/$2/IP.BIN" "$G/$2/1ST_READ.BIN" \
    1500000000 "$4" 1 > "$OUT/model-$1.json" 2> "$OUT/model-$1.err"
}
model 1399-init "$V8E" 1399.init 8c03bb9c & P+=($!)
model 1399-maple "$V8E" 1399.maple 8c05baf6 & P+=($!)
model 1400-init "$V8U" 1400.init 8c03bb9c & P+=($!)
model 1400-maple "$V8U" 1400.maple 8c05baf6 & P+=($!)
waitall "${P[@]}"; P=()
for tool in "$D/lockcheck.c:lockcheck-f2" "$HERE/terms.c:terms"; do
  ( cd "$W/proto" && cc -std=c11 -O2 -w $SD -DKUI_NATIVE_EARLY_P2_FORM2=1 -I include -I $CORE "${tool%%:*}" \
      $CORE/vmu_native_resolution_cache.c $CORE/vmu_native_heap.c $CORE/vmu_native_program.c \
      $CORE/vmu_native_discovery.c $CORE/vmu_native_runtime.c $CORE/vmu_native_live.c \
      $CORE/vmu_native_stage_placement.c $CORE/hash.c $CORE/data.c $CORE/native_sdk_sci_family.c \
      $CORE/vmu_native_exit.c $CORE/vmu_native_patch.c $CORE/vmu_native_layout.c \
      "$EV/cdda-groups-b-d-after-e1/stub.c" -o "$W/bin/${tool##*:}" )
done
# The lease payload is the record's pool + 0x20.
"$W/bin/lockcheck-f2" "$G/$V8E/1ST_READ.BIN" "$W/rec/rec.1" "$W/d/1399.maple" 8C34E1E0 > "$OUT/lock-1399-maple.json"
"$W/bin/lockcheck-f2" "$G/$V8U/1ST_READ.BIN" "$W/rec/rec.2" "$W/d/1400.maple" 8C34DEC0 > "$OUT/lock-1400-maple.json"
"$W/bin/terms" "$G/$V8E/1ST_READ.BIN" "$W/rec/rec.1" "$W/d/1399.maple" 8C34E1E0 > "$OUT/terms-1399.txt"
"$W/bin/terms" "$G/$V8U/1ST_READ.BIN" "$W/rec/rec.2" "$W/d/1400.maple" 8C34DEC0 > "$OUT/terms-1400.txt"
# The gate's words at the driver initializer's entry: the lock cell (P1 and P2 views of one RAM word: the model has
# no cache) and the lock byte; the gate needs the cell to hold the alias AC0305FC and the byte to be 0.
for p in 1399 1400; do
  echo "== $p at the driver initializer's entry"
  python3 -I -c "
import json,sys
h=json.load(open(sys.argv[1]))['hits'][0]
print('step %d pc %s sr %s (IMASK %d) pr %s sp %s' % (h['steps'],h['at'],h['sr'],(int(h['sr'],16)>>4)&15,h['pr'],h['sp']))" \
    "$OUT/model-$p-init.json"
  python3 -I "$HERE/dumpwords.py" "$W/d/$p.init" 8c0305f8 ac0305f8 8c0305fc:1 ac0305fc:1
done > "$OUT/gate-entry.txt"

# 10. Room: the two shared objects with the switch off and on, by the repository's sh-elf-gcc, with the stage's
#     defines (the reader) and with K-UI's (games_retail.o's) — an estimate of each image's growth.
SHB="$R/.deps/sh-elf/bin"
RF="-std=c11 -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -ffunction-sections -fdata-sections -fno-jump-tables -m4-single -ml -mdiv=call-div1 -mfixed-range=fr0-fr15,fpul-fpul"
KF="-std=c11 -Os -ffunction-sections -fdata-sections -ml -m4-single-only -fno-builtin"
KD="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_GUI_DIGEST_REUSE=1 -DKUI_NATIVE_DATA_WORD_PROOF=1 -DKUI_NATIVE_START_ROWS=1"
for side in stage kui; do
  if [ "$side" = stage ]; then FL="$RF $SD"; else FL="$KF $KD"; fi
  for f in off on; do
    X=""; [ "$f" = on ] && X="-DKUI_NATIVE_EARLY_P2_FORM2=1"
    for s in vmu_native_discovery vmu_native_resolution_cache; do
      ( cd "$W/proto" && "$SHB/sh-elf-gcc" $FL $X -I include -c "$CORE/$s.c" -o "$W/room/$side-$f-$s.o" )
    done
  done
done
{ echo "$("$SHB/sh-elf-gcc" --version | head -1)"; echo "stage: $RF + stage_defs_host.txt"; echo "kui: $KF $KD"
  for side in stage kui; do for s in vmu_native_discovery vmu_native_resolution_cache; do
    ( cd "$W/room" && python3 -I "$HERE/room_delta.py" "$SHB/sh-elf-size" "$side-off-$s.o" "$side-on-$s.o" )
  done; done; } > "$OUT/room-delta.txt"

# 11. The readers' published records: the word (KUIXRL01, payload 0x150) and the SDK proof record (KUISDP01,
#     payload 0x1f0) in the delivered reader, the accepted reader and the two host-only copies.
{ for m in "$EV/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui" "$M" "$W/mod/module-fc.kui" "$W/mod/module-fc8.kui"; do
    echo "== ${m##*/} $(sha256sum < "$m" | cut -c1-64)"
    od -A x -t x1 -j $((0x190)) -N 16 "$m" | head -1; od -A x -t x1 -j $((0x230)) -N 16 "$m" | head -1
  done; } > "$OUT/reader-records.txt"

# 12. The inputs, by SHA-256 (programs by corpus id).
{ echo "tree: git archive e3690f64 src include tests ($(git -C "$R" rev-parse e3690f64), tree $(git -C "$R" rev-parse 'e3690f64^{tree}'))"
  echo "proto: that tree with proto.patch"
  ( cd "$R" && sha256sum docs/evidence/cdda-f1-later-round-1b-spec/proto.patch \
      docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui \
      docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui \
      docs/evidence/cdda-f1-later-round-3-spec/module_bits.py \
      docs/evidence/cdda-f1-later-round-1-spec/make_route426zt.py docs/evidence/cdda-early-sdk-pd107-round-3/route426.c \
      docs/evidence/cdda-f1-later-round-1-spec/stage_check.c docs/evidence/cdda-b2-study-2026-12-05/corpus.py \
      docs/evidence/cdda-f1-later-round-1-step0/stage_defs_host.txt docs/evidence/cdda-groups-b-d-after-e1/stub.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/lockcheck.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/drivers426.c \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/outputs/normalizers.jsonl \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/outputs/startform.jsonl \
      docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/outputs/drivers426.jsonl \
      docs/evidence/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py docs/evidence/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py \
      docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py \
      docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py docs/evidence/cdda-f1-study-2026-12-11/emu.c )
  ( cd "$W/mod" && sha256sum module-fc.kui module-fc8.kui | sed 's#  #  $W/mod/#' )
  ( cd "$W/bin" && sha256sum emu_r3s.c | sed 's#  #  $W/bin/#' )
  ( cd "$B2_CORPUS" && sha256sum library.json | sed 's#  #  <corpus>/#' )
  ( cd "$G" && for p in "$V8J" "$V8E" "$V8U" 681-T12501D-50-MDK2 682-T12502N-MDK2 \
      1232-T13010D-05-STAR-WARS-DEMOLITION 1233-T23003N-STAR-WARS-DEMOLITION 780-T-9706D-50-NBA-SHOWTIME-NBA-ON-NBC; do
      sha256sum "$p/1ST_READ.BIN" "$p/IP.BIN"; done | sed 's#  #  <games>/#' )
  echo "426 paths read by the census, the route harness and the stage check: $(wc -l < "$W/paths426.txt")"
  echo "host cc: $(cc --version | head -1); python: $(python3 --version)"; } > "$OUT/inputs.txt"

# 13. The dumps and the records hold program-derived data: delete them.
for d in 1399.init 1399.maple 1400.init 1400.maple; do rm -f "${W:?}/d/${d:?}"; done
for f in rec.1 rec.2 paths.tsv rows.jsonl; do rm -f "${W:?}/rec/${f:?}"; done
echo "done: $OUT"
