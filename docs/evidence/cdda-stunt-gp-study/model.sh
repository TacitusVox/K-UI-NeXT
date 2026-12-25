#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Stunt GP's start-up in the evidence emulator, up to its first controller transfer: the program as it is, with the memory-fit
# row, and with the row beside the reader's memory. Prints addresses, sizes and answers only.
# usage: model.sh CORPUS SCRATCH > model.txt     (CORPUS is read in place; about a minute)
# Leaves SCRATCH/lease.ram and SCRATCH/original.ram for record_proof, and SCRATCH/hook, hook.1 to hook.3 with
# SCRATCH/hook.args for stage_proof. All hold game memory: private, delete SCRATCH after use.
set -euo pipefail
C=$(readlink -f "$1");mkdir -p "$2";W=$(readlink -f "$2");H=$(cd "$(dirname "$0")" && pwd);E=$(cd "$H/.." && pwd)
G=$C/games/1252-T22904D-50-STUNT-GP
python3 -I "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu.c"
cc -O2 -w "$W/emu.c" -o "$W/emu"
echo "emulator source sha256 $(sha256sum "$W/emu.c" | cut -c1-64)"
python3 -I "$H/edit.py" "$G/1ST_READ.BIN" "$W/row.bin" row
python3 -I "$H/edit.py" "$G/1ST_READ.BIN" "$W/row-junk.bin" row junk
python3 -I "$H/edit.py" "$G/1ST_READ.BIN" "$W/original-junk.bin" junk
# the graphics chip's and the bus's identity words, and a free controller port: what a console answers
export EMU_SEED=0 EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000,a05f6c18=00000000
run() { # name program breaks [VARIABLE=value ...]
    local name=$1 program=$2 breaks=$3;shift 3
    env "$@" "$W/emu" "$G/IP.BIN" "$program" 300000000 "$breaks" 100000000 > "$W/$name.out" 2> "$W/$name.err" || true
}
# 1. the two calls that K-UI and the reader state: the pool's start-up and the controllers' (no memory is kept)
run calls "$W/row.bin" 8c03c758,8c03ea5e
# 2. after the controllers' start-up, the library's own list builder and submit once (8C0CA05A; the submit site 8C0CA16C)
run original "$W/original-junk.bin" 8c03eae4,8c0ca16c EMU_DUMP="$W/original" EMU_CALL=8c0ca05a,0
run row "$W/row-junk.bin" 8c03eae4,8c0ca16c EMU_DUMP="$W/row" EMU_CALL=8c0ca05a,0
# 3. the same beside the reader's memory: after the pool's start-up the hook asks for the rest (D73B80), then for the
#    reader's 47000 bytes, and gives the rest back
run lease "$W/row-junk.bin" 8c03eae4,8c0ca16c EMU_DUMP="$W/lease" EMU_CALL=8c0ca05a,0 \
    EMU_LEASE=8c03c75c,8c0b436e,8c0b443c,d73b80,47000 EMU_ALLOCLOG=8c0b436e,8c0b443c
# 4. the reader's allocation step by step at the pool's start-up: before it, after the borrowed rest, after the reader's
#    memory, after the rest is given back (four memory states for stage_proof)
run hook "$W/row-junk.bin" 8c03c75c EMU_DUMP="$W/hook" EMU_CALL='8c0b436e,d73b80;8c0b436e,47000;8c0b443c,@1'
python3 -I "$H/model_read.py" "$W"
mv "$W/lease.1" "$W/lease.ram";mv "$W/original.1" "$W/original.ram"
rm -f "$W/original" "$W/row" "$W/row.1" "$W/lease" "$W"/*-junk.bin "$W/row.bin"
