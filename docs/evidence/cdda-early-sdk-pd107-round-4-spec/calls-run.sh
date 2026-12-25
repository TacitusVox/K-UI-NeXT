#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# calls-run.sh: the pd 1.07 round 4 spec's start-up check (3.2, 3.4; F-1's host review, step 1): round 3's
# start-up model (emu_r3) runs Godzilla Generations (502) and Monaco Grand Prix Racing Simulation 2 (J, 753)
# from the boot to syMalloc 1.01's initializer, in a base run and under six seeds for every value the model
# does not know, with the CART study's fixed hardware answers. About a minute.
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-pd107-round-4-spec/calls-run.sh <games> <out>
#
# <games> holds 502-HDR-0004-GODZILLA-GENERATIONS and 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2,
# each with IP.BIN and 1ST_READ.BIN, read in place. <out> is a scratch folder outside the repository: the
# raw outputs hold trace lines, so only calls.py's output belongs in the repository.
set -eu
R=docs/evidence/cdda-early-sdk-pd107-round-3-spec
E=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $R/make_emu_r3.py $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_r3.c"
cc -O2 -w "$O/emu_r3.c" -o "$O/emu_r3"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
# run NAME FOLDER INIT [SEED]: 60 million steps (each call comes before 16 million).
run() {
    name=$1 dir=$G/$2 init=$3 seed=${4:-}
    a=$(printf %x $((0x$init+0xaa))) r=$(printf %x $((0x$init+0x166)))
    set -- env EMU_HW=$HW EMU_ALLOCLOG=$a,$r
    [ -n "$seed" ] && set -- "$@" EMU_SEED=$seed
    "$@" "$O/emu_r3" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 60000000 $init > "$O/$name.json" 2> "$O/$name.err" || true
}
for s in "" 1 2 3 4 5 6; do
    run 502-call${s:+-seed$s} 502-HDR-0004-GODZILLA-GENERATIONS 8c0d1b74 $s &
    run 753-call${s:+-seed$s} 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 $s &
done
wait
python3 -I "$(dirname "$0")/calls.py" "$O"
