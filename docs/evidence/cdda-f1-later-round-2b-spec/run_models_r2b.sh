#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 2b spec: round 2's run_models_r2.sh (its spec 3.9: round 1's start-up model emu_r3s with
# round 2's make_emu_r2.py, EMU_LEASE2) for the two Cool Boarders Burrrn programs of models_r2b.txt, 1.5 billion
# steps, the same hardware words. Round 2's make_emu_r2.py and catfile.py are used from its folder. Each program's
# IP.BIN and 1ST_READ.BIN reach the model through pipes from catfile.py (python3 -I). Runs (stdout NAME-SIDE.json,
# stderr NAME-SIDE.err; addresses and counts only):
#   nl   no lease;  l2  round 1's lease at the start-up call's return (EMU_LEASE) and the handler's three calls
#   again at every return of the second call (EMU_LEASE2).
# usage: B2_CORPUS=... [JOBS=4] run_models_r2b.sh OUT_DIR
set -e
E=$(cd "$(dirname "$0")" && pwd); R=$E/..; E2=$R/cdda-f1-later-round-2-spec; O=$(readlink -f "$1"); mkdir -p "$O"
T=/dev/shm; d=$(basename "$(mktemp -d -p "$T" r2bmodel.XXXXXX)"); trap 'rm -rf "${T:?}/${d:?}"' EXIT; W=$T/$d
python3 -I "$R/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$R/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$R/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" "$R/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$R/cdda-f1-study-2026-12-11/emu.c" "$W/emu_r3s.c"
python3 -I "$E2/make_emu_r2.py" "$W/emu_r3s.c" "$W/emu_r2.c"
cc -O2 -w "$W/emu_r2.c" -o "$W/emu_r2"
echo "model $(sha256sum < "$W/emu_r3s.c" | cut -c1-64) (round 1's generated source); with EMU_LEASE2 $(sha256sum < "$W/emu_r2.c" | cut -c1-64)" >&2
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
grep -v '^#' "$E/models_r2b.txt" | while read -r name dir init a r ret r5 ret2 skip; do
    s=; [ "$skip" != - ] && s="EMU_SKIP=$skip"
    for side in nl l2; do
        lease=; [ $side = l2 ] && lease="EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000 EMU_LEASE2=$ret2"
        echo "env EMU_HW=$HW EMU_ALLOC=$a,$r EMU_ALLOCLOG=$a,$r $s $lease $W/emu_r2 <(python3 -I $E2/catfile.py $B2_CORPUS/games/$dir/IP.BIN) <(python3 -I $E2/catfile.py $B2_CORPUS/games/$dir/1ST_READ.BIN) 1500000000 $init > $O/$name-$side.json 2> $O/$name-$side.err || true"
    done
done > "$W/jobs.sh"
xargs -d '\n' -P "${JOBS:-6}" -I{} bash -c '{}' < "$W/jobs.sh"
