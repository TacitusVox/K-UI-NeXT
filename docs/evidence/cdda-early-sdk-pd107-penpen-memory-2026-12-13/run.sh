#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# run.sh: the PenPen memory check's model runs (13 December 2026).
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13/run.sh <games> <out>
#
# <games> holds 868-T17001M-PENPEN-TRIICELON, 869-6107102-PENPEN-TRIAL-VERSION
# and 870-T17001M-PENPEN-TRIICELON, each with IP.BIN, 1ST_READ.BIN and
# startup-info.json (the extraction record; only its directory inventory is
# read). <out> is a scratch folder outside the repository: the raw outputs
# hold trace lines with instruction words, so only summarize.py's output
# (model-runs.txt) belongs in the repository.
set -eu
E=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_pd107.c"
cc -O2 -w "$O/emu_pd107.c" -o "$O/emu_pd107"
cc -O2 -w $F/emu.c -o "$O/emu"

# Check A: with none of the new variables set, the patched model prints what
# the F-1 study's model prints (868 to its pool initializer).
P=868-T17001M-PENPEN-TRIICELON
"$O/emu" "$G/$P/IP.BIN" "$G/$P/1ST_READ.BIN" 20000000 8c09913c > "$O/checka-emu.json" 2>/dev/null || true
"$O/emu_pd107" "$G/$P/IP.BIN" "$G/$P/1ST_READ.BIN" 20000000 8c09913c > "$O/checka-emu_pd107.json" 2>/dev/null || true
if cmp -s "$O/checka-emu.json" "$O/checka-emu_pd107.json"; then echo "check A: same output"; else echo "check A: DIFFERENT"; fi

# The CART study's fixed hardware answers.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000

# run NAME FOLDER INIT ALLOC RELEASE RET FSINIT OPEN READ JUMPS [LEASE]
run() {
    name=$1 dir=$G/$2 init=$3 alloc=$4 rel=$5 ret=$6 fsinit=$7 open=$8 read=$9
    shift 9
    jumps=$1 lease=${2:-}
    python3 -I $E/sizes.py "$dir/startup-info.json" > "$O/$name.sizes"
    set -- env EMU_HW=$HW EMU_SKIP=$fsinit=0 EMU_JUMP=$jumps \
        EMU_FS=$open,$read,$O/$name.sizes EMU_ALLOCLOG=$alloc,$rel
    if [ -n "$lease" ]; then
        # The stage's three calls at the heap call's return: allocate(pool
        # bytes - lease - 0x40), allocate(lease), release(the first).
        set -- "$@" EMU_LEASE=$ret,$alloc,$rel,$lease
    fi
    "$@" "$O/emu_pd107" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 3000000000 "$init" \
        > "$O/$name.json" 2> "$O/$name.err" || true
}

# 868: initializer 8C09913C, allocate +0xAA, release +0x166; heap call
# returns to 8C010222. File system set-up 8C097168 (skipped: returns 0);
# open 8C09869C, read 8C097FDC (EMU_FS). Interrupt waits stepped past:
# the vertical-blank counter in Ninja's set-up (8C0C38E6 -> 8C0C38EE) and
# the frame loop's two waits (8C104D3E -> 8C104D5A, 8C104DE0 -> 8C104DF0).
# Pool from the call: begin R4+32 = 8C1FC8E0, bytes R5 = 0xC43740.
J868=8c0c38e6=8c0c38ee,8c104d3e=8c104d5a,8c104de0=8c104df0
run 868-nolease 868-T17001M-PENPEN-TRIICELON 8c09913c 8c0991e6 8c0992a2 8c010222 8c097168 8c09869c 8c097fdc $J868
run 868-lease-47000 868-T17001M-PENPEN-TRIICELON 8c09913c 8c0991e6 8c0992a2 8c010222 8c097168 8c09869c 8c097fdc $J868 bfc700,47000

# 869: the same code at other addresses (match.py). Pool 8C1FBA40, 0xC445E0.
P=869-6107102-PENPEN-TRIAL-VERSION
J869=8c0c2a1a=8c0c2a22,8c103e9e=8c103eba,8c103f40=8c103f50
run 869-nolease $P 8c09829c 8c098346 8c098402 8c010222 8c0962c8 8c0977fc 8c09713c $J869
run 869-lease-47000 $P 8c09829c 8c098346 8c098402 8c010222 8c0962c8 8c0977fc 8c09713c $J869 bfd5a0,47000

# 870 (syInt 1.02): heap call returns to 8C01021E. Pool 8C1F0D40, 0xC3F2E0.
P=870-T17001M-PENPEN-TRIICELON
J870=8c0b86ea=8c0b86f2,8c0f9c3a=8c0f9c56,8c0f9cdc=8c0f9cec
run 870-nolease $P 8c08d7fc 8c08d8a6 8c08d962 8c01021e 8c08b828 8c08cd5c 8c08c69c $J870
run 870-lease-47000 $P 8c08d7fc 8c08d8a6 8c08d962 8c01021e 8c08b828 8c08cd5c 8c08c69c $J870 bf82a0,47000

python3 -I $E/summarize.py "$O" 868-nolease 868-lease-47000 869-nolease 869-lease-47000 \
    870-nolease 870-lease-47000
