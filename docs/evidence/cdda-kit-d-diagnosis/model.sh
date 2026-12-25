#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Kit D diagnosis (docs/cdda-kit-d-diagnosis.md): the start-up model of
# Yamazaki with and without the CD music reader's lease, and of Rogue
# Spear's launcher with it. Writes model-yamazaki.txt and
# model-rogue-spear.txt next to this script (addresses and values only).
#
# usage: model.sh CORPUS SCRATCH
#   CORPUS: the unpacked 20 November bundle with games/ (the owner's
#           programs; read in place, never committed)
#   SCRATCH: a private directory for the model's build and raw output
#
# The model is the repository's evidence emulator, patched as kit D's own
# host checks patch it (Evidence/D/q6/build-host.sh in the kit's hand-off,
# not in this repository; SHA-256 checked below).
# EMU_LEASE does what the stage does at the pool initializer's return: a
# placeholder for the rest of the pool, the lease, then the placeholder
# released. The model has no display interrupt: one jump steps over
# Yamazaki's wait for the display counter (8C0A5906, a loop on 8C2F08A8).
set -euo pipefail
C=$1; W=$2
R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence; H=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu.c" | sha256sum -c -
cc -O2 -w "$W/emu.c" -o "$W/emu"
HW='a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
Y=$C/games/473-HDR-0050-YAMAZAKI; RS=$C/games/1326-T45002D-05-ROGUE-SPEAR
run() { # name game lease breaks after
    local name=$1 g=$2 lease=$3 brk=$4 after=$5 alog=$6 jump=$7
    env EMU_HW=$HW EMU_SEED=0 ${lease:+EMU_LEASE=$lease} ${alog:+EMU_ALLOCLOG=$alog} ${jump:+EMU_JUMP=$jump} \
        "$W/emu" "$g/IP.BIN" "$g/1ST_READ.BIN" 200000000 "$brk" "$after" > "$W/$name.out" 2> "$W/$name.err" || true
}
YL=8c013760,8c06db32,8c06dc00,67b620,47000
run y-lease "$Y" $YL 8c071382,8c012134,8c012156,8c074774 60000000 8c06db32,8c06dc00 8c0a5906=8c0a590e
run y-none "$Y" "" 8c071382,8c012134,8c012156,8c074774 60000000 8c06db32,8c06dc00 8c0a5906=8c0a590e
run rs-lease "$RS" 8c010284,8c0110d8,8c0111a4,f22e60,47000 8c010284 1000000 8c0110d8,8c0111a4 ""
{ echo "model: emu.c sha256 $(sha256sum "$W/emu.c" | cut -c1-64)"
  echo "Yamazaki 1ST_READ.BIN sha256 $(sha256sum "$Y/1ST_READ.BIN" | cut -c1-64)"
  echo; echo "== With the CD music reader's lease (EMU_LEASE $YL)"
  python3 -I "$H/model_summary.py" "$W/y-lease.out" "$W/y-lease.err"
  echo; echo "== Without a lease"
  python3 -I "$H/model_summary.py" "$W/y-none.out" "$W/y-none.err"; } > "$H/model-yamazaki.txt"
{ echo "model: emu.c sha256 $(sha256sum "$W/emu.c" | cut -c1-64)"
  echo "Rogue Spear 1ST_READ.BIN sha256 $(sha256sum "$RS/1ST_READ.BIN" | cut -c1-64)"
  echo; echo "== The launcher with the lease (placeholder f22e60, lease 47000)"
  python3 -I "$H/model_summary.py" "$W/rs-lease.out" "$W/rs-lease.err"; } > "$H/model-rogue-spear.txt"
cat "$H/model-yamazaki.txt" "$H/model-rogue-spear.txt"
