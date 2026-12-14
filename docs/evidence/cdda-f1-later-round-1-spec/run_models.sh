#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 1 spec 3.8: the start-up model (emu_r3s: the F-1 study's model with pd 1.07 round 3's,
# PenPen's and CART's additions, generated as round 3's step 0 did) for every line of models.txt, 1.5 billion steps,
# without and with the stage's three lease calls at the start-up call's return (EMU_LEASE: the rest of the pool,
# then the 0x47000-byte lease, then the release, as round 3's step 0 ran them), the same hardware words as there.
# Writes OUT_DIR/NAME-nl.{json,err} and NAME-l.{json,err} (addresses and counts only), then leasecmp.py's table.
# The runs are long (minutes each); JOBS runs that many at once.
# usage: B2_CORPUS=... [JOBS=8] run_models.sh OUT_DIR
set -e
E=$(cd "$(dirname "$0")" && pwd); R=$E/..; O=$(readlink -f "$1"); mkdir -p "$O"
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
python3 -I "$R/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$R/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$R/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" "$R/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$R/cdda-f1-study-2026-12-11/emu.c" "$W/emu_r3s.c"
cc -O2 -w "$W/emu_r3s.c" -o "$W/emu_r3s"
echo "model $(sha256sum < "$W/emu_r3s.c" | cut -c1-64) (generated source)" >&2
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
grep -v '^#' "$E/models.txt" | while read -r name dir init a r ret r5; do
    for side in nl l; do
        lease=; [ $side = l ] && lease="EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000"
        echo "env EMU_HW=$HW EMU_ALLOC=$a,$r EMU_ALLOCLOG=$a,$r $lease $W/emu_r3s $B2_CORPUS/games/$dir/IP.BIN $B2_CORPUS/games/$dir/1ST_READ.BIN 1500000000 $init > $O/$name-$side.json 2> $O/$name-$side.err || true"
    done
done > "$W/jobs.sh"
xargs -d '\n' -P "${JOBS:-8}" -I{} bash -c '{}' < "$W/jobs.sh"
python3 -I "$E/leasecmp.py" "$O" $(grep -v '^#' "$E/models.txt" | cut -d' ' -f1) > "$O/leasecmp.jsonl"
python3 -I "$E/leasecmp.py" --table "$O/leasecmp.jsonl"
