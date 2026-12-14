#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 2 spec 3.9: the start-up model (round 1's emu_r3s, with make_emu_r2.py's EMU_LEASE2) for
# the three call-row programs, 1.5 billion steps, the same hardware words as round 1's run_models.sh. Each program's
# IP.BIN and 1ST_READ.BIN reach the model through pipes from catfile.py (python3 -I). Runs (stdout NAME-SIDE.json,
# stderr NAME-SIDE.err; addresses and counts only):
#   nl   no lease;  l2  round 1's lease at the start-up call's return (EMU_LEASE) and the handler's three calls
#   again at every return of the second call (EMU_LEASE2).
# For Rippin' Riders and Snow Surfers, models_r2.txt names their second call's middleware wait for EMU_SKIP (return 0
# at once from the wait's query). The model never reached that wait (skips 0 in outputs/lease2.jsonl): it stays in
# the boot's file-read loop, whose drive calls do no work in the model (spec 3.9).
# usage: B2_CORPUS=... [JOBS=6] run_models_r2.sh OUT_DIR
set -e
E=$(cd "$(dirname "$0")" && pwd); R=$E/..; O=$(readlink -f "$1"); mkdir -p "$O"
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
python3 -I "$R/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$R/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$R/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" "$R/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$R/cdda-f1-study-2026-12-11/emu.c" "$W/emu_r3s.c"
python3 -I "$E/make_emu_r2.py" "$W/emu_r3s.c" "$W/emu_r2.c"
cc -O2 -w "$W/emu_r2.c" -o "$W/emu_r2"
echo "model $(sha256sum < "$W/emu_r3s.c" | cut -c1-64) (round 1's generated source); with EMU_LEASE2 $(sha256sum < "$W/emu_r2.c" | cut -c1-64)" >&2
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
grep -v '^#' "$E/models_r2.txt" | while read -r name dir init a r ret r5 ret2 skip; do
    s=; [ "$skip" != - ] && s="EMU_SKIP=$skip"
    for side in nl l2; do
        lease=; [ $side = l2 ] && lease="EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000 EMU_LEASE2=$ret2"
        echo "env EMU_HW=$HW EMU_ALLOC=$a,$r EMU_ALLOCLOG=$a,$r $s $lease $W/emu_r2 <(python3 -I $E/catfile.py $B2_CORPUS/games/$dir/IP.BIN) <(python3 -I $E/catfile.py $B2_CORPUS/games/$dir/1ST_READ.BIN) 1500000000 $init > $O/$name-$side.json 2> $O/$name-$side.err || true"
    done
done > "$W/jobs.sh"
xargs -d '\n' -P "${JOBS:-6}" -I{} bash -c '{}' < "$W/jobs.sh"
