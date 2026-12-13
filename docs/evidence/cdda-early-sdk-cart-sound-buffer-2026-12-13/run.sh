#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# run.sh: build the patched start-up model and make this study's model runs.
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/run.sh <games> <out>
#
# <games> holds 455-MK-51007-CART-RACING, 1280-HDR-0013-SUPER-SPEED-RACING
# and 1444-T8111N-WETRIXPLUS, each with IP.BIN and 1ST_READ.BIN. The model
# reads those two files and nothing else. <out> is a scratch folder outside
# the repository: the raw outputs hold trace lines with instruction words,
# so only summarize.py's output (model-runs.txt) belongs in the repository.
set -eu
E=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $E/make_emu_sound.py $F/emu.c "$O/emu_sound.c"
cc -O2 -w "$O/emu_sound.c" -o "$O/emu_sound"
cc -O2 -w $F/emu.c -o "$O/emu"

# Check A: with none of the new variables set, the patched model prints
# what the F-1 study's model prints (CART to its pool initializer).
C=455-MK-51007-CART-RACING
"$O/emu" "$G/$C/IP.BIN" "$G/$C/1ST_READ.BIN" 20000000 8c091748 > "$O/checka-emu.json" 2>/dev/null || true
"$O/emu_sound" "$G/$C/IP.BIN" "$G/$C/1ST_READ.BIN" 20000000 8c091748 > "$O/checka-emu_sound.json" 2>/dev/null || true
if cmp -s "$O/checka-emu.json" "$O/checka-emu_sound.json"; then echo "check A: same output"; else echo "check A: DIFFERENT"; fi
# Fixed answers the model cannot know: the graphics chip's ID and revision,
# a version byte read at 8C0B3E60, and the clock pair read at 8C069820.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000

# run NAME FOLDER BREAKS AFTER SKIP ALLOCLOG [LEASE]
run() {
    name=$1 dir=$G/$2 brk=$3 after=$4 skip=$5 alog=$6 lease=${7:-}
    if [ -n "$lease" ]; then
        env EMU_HW=$HW EMU_SKIP=$skip EMU_ALLOCLOG=$alog EMU_LEASE=$lease \
            "$O/emu_sound" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 400000000 "$brk" "$after" \
            > "$O/$name.json" 2> "$O/$name.err" || true
    else
        env EMU_HW=$HW EMU_SKIP=$skip EMU_ALLOCLOG=$alog \
            "$O/emu_sound" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 400000000 "$brk" "$after" \
            > "$O/$name.json" 2> "$O/$name.err" || true
    fi
}

# CART: pool initializer 8C091748 (returns to 8C01E158), allocate 8C0917F6,
# release 8C0918A8, disc library set-up 8C08FF22, the arena's allocation
# returns at 8C0101C4 (break 8C0101CC), the SOUND.BIN load call 8C0293C2.
# The stage's placeholder is pool - lease - 0x40, pool 0xC99BE0.
CB=8c091748,8c0101cc,8c0293c2
CA=8c0917f6,8c0918a8
CL=8c01e158,8c0917f6,8c0918a8
run cart-nolease     $C $CB 33000000 8c08ff22=0 $CA
run cart-lease-47000 $C $CB 33000000 8c08ff22=0 $CA $CL,c52ba0,47000
run cart-lease-37000 $C $CB 33000000 8c08ff22=0 $CA $CL,c62ba0,37000
run cart-lease-37320 $C $CB 33000000 8c08ff22=0 $CA $CL,c62880,37320
run cart-lease-37340 $C $CB 33000000 8c08ff22=0 $CA $CL,c62860,37340

# Super Speed Racing: the same program at other addresses. Pool 0xC99E60.
S=1280-HDR-0013-SUPER-SPEED-RACING
SB=8c0914c8,8c0101cc,8c029372
SA=8c091576,8c091628
SL=8c01e158,8c091576,8c091628
run ssr-nolease     $S $SB 33000000 8c08fca2=0 $SA
run ssr-lease-47000 $S $SB 33000000 8c08fca2=0 $SA $SL,c52e20,47000
run ssr-lease-37000 $S $SB 33000000 8c08fca2=0 $SA $SL,c62e20,37000

# Wetrix+ (US): pool initializer 8C136308 (returns to 8C01068A), allocate
# 8C1363B6, release 8C136468. Pool 0x87D7A0. No skip is needed before the
# model stalls; 8c000000=0 names an address the model never enters.
W=1444-T8111N-WETRIXPLUS
run wet-lease-47000 $W 8c136308 300000000 8c000000=0 8c1363b6,8c136468 8c01068a,8c1363b6,8c136468,836760,47000

python3 -I $E/summarize.py "$O" cart-nolease cart-lease-47000 cart-lease-37000 \
    cart-lease-37320 cart-lease-37340 ssr-nolease ssr-lease-47000 ssr-lease-37000 \
    wet-lease-47000
