#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# docs/cdda-looney-tunes-l1-spec.md: Looney Tunes Space Race (EU)'s start-up in
# the evidence model, with and without the CD music reader's lease, and with
# fix L1's two halfwords (and L1''s one, and L1's low halfword alone as a
# mutation) applied in the model's own memory.
# Writes outputs/model.txt next to this script (addresses and values only).
#
# usage: model_l1.sh LT SCRATCH
#   LT:      the folder holding IP.BIN and SPACERACE.BIN (read in place, never
#            written or copied)
#   SCRATCH: a private folder for the model's build and raw output
#
# The model is kit D's (docs/evidence/cdda-kit-d-diagnosis/model.sh: the same
# four patchers over the F-1 study's emu.c, SHA-256 checked), plus EMU_POKE
# (make_emu_l1.py). EMU_LEASE does what the stage does at the SDK
# initializer's return: allocate the pool less the lease less 64 bytes,
# allocate the lease (0x47000), release the first. Not a console model: no
# interrupts, no drive, hardware reads marked.
set -euo pipefail
L=$1; W=$2
R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence; H=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu.c" | sha256sum -c - >/dev/null
python3 -I "$H/make_emu_l1.py" "$W/emu.c" "$W/emu_l1.c"
cc -O2 -w "$W/emu_l1.c" -o "$W/emu_l1"
echo "9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10  $L/SPACERACE.BIN" | sha256sum -c - >/dev/null
HW='a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
LEASE=8c078cd4,8c09f1e4,8c09f2b0,d79e40,47000
LOG=8c09f1e4,8c09f2b0
BRK=8c078cd4,8c0788f2,8c0cd0bc,8c078dcc,8c078ef0
run() { # name after [env...]
    local name=$1 after=$2; shift 2
    env EMU_HW=$HW EMU_SEED=0 EMU_ALLOCLOG=$LOG "$@" "$W/emu_l1" "$L/IP.BIN" "$L/SPACERACE.BIN" \
        2000000000 $BRK "$after" > "$W/$name.out" 2> "$W/$name.err" || true
}
run none 100000000
run lease 100000000 EMU_LEASE=$LEASE
run lease-l1 100000000 EMU_LEASE=$LEASE EMU_POKE=68954=17c0,68956=fffb
run lease-l1p 100000000 EMU_LEASE=$LEASE EMU_POKE=68956=fffa
run lease-low 100000000 EMU_LEASE=$LEASE EMU_POKE=68954=17c0
{ echo "model: emu.c sha256 $(sha256sum "$W/emu.c" | cut -c1-64), emu_l1.c sha256 $(sha256sum "$W/emu_l1.c" | cut -c1-64)"
  echo "SPACERACE.BIN sha256 9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10"
  echo "each run: 100,000,000 steps after the first break"
  echo; echo "== No reader (no lease), the program as it is"
  python3 -I -B "$H/model_summary.py" "$W/none.out" "$W/none.err"
  echo; echo "== The lease, the program as it is (the 19 December launch)"
  python3 -I -B "$H/model_summary.py" "$W/lease.out" "$W/lease.err"
  echo; echo "== The lease and L1 (8800 -> 17c0, ffff -> fffb)"
  python3 -I -B "$H/model_summary.py" "$W/lease-l1.out" "$W/lease-l1.err"
  echo; echo "== The lease and L1' (ffff -> fffa only)"
  python3 -I -B "$H/model_summary.py" "$W/lease-l1p.out" "$W/lease-l1p.err"
  echo; echo "== Mutation: the lease and L1's low halfword only (8800 -> 17c0; literal ffff17c0)"
  python3 -I -B "$H/model_summary.py" "$W/lease-low.out" "$W/lease-low.err"; } > "$H/outputs/model.txt"
cat "$H/outputs/model.txt"
