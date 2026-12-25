#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The start-up model of round 3's step 0 (emu_late, from make_emu_late.py
# over emu_r3s.c; both pinned by SHA-256 as in
# docs/evidence/cdda-f1-later-round-3/step0/outputs/inputs.txt) on Dave
# Mirra PAL (206), with marks on H (8C0CFE80), F (8C087DA0), the disc check
# routine (8C0441A4), the exit routine (8C04419C), the second site
# (8C087F20) and the routine F calls first (8C035860). A host model, not a
# Dreamcast run. The model is built and run in a temporary folder under
# /dev/shm; only its two logs are kept.
# usage: REPO=... CORPUS=... model.sh OUT_DIR
set -euo pipefail
R=${REPO:?} C=${CORPUS:?} OUT=${1:?}
EV=$R/docs/evidence
P=/dev/shm
d=$(mktemp -d "$P/model.XXXXXX"); d=${d##*/}
trap 'rm -rf "${P:?}/${d:?}"' EXIT
W=$P/$d
python3 -I "$EV/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$EV/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$EV/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$EV/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$EV/cdda-f1-study-2026-12-11/emu.c" "$W/emu_r3s.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu_r3s.c" | sha256sum -c -
python3 -I "$EV/cdda-f1-later-round-3-spec/make_emu_late.py" "$W/emu_r3s.c" "$W/emu_late.c"
echo "838a61f79245ad0a93a11e6229b111ce8a256a59798e6322ac685a1b19c70bee  $W/emu_late.c" | sha256sum -c -
cc -O2 -w "$W/emu_late.c" -o "$W/emu_late"
G=$(ls -d "$C"/games/206-*)
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
env EMU_LATE=1 EMU_HW=$HW EMU_MARKS=8c0cfe80,8c087da0,8c0441a4,8c04419c,8c087f20,8c035860 \
  "$W/emu_late" "$G/IP.BIN" "$G/1ST_READ.BIN" 200000000 8c045f40 > "$OUT/model-206.out" 2> "$OUT/model-206.err" || true
