#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# run.sh: the model runs behind the pd 1.07 round 3 spec (13 December 2026).
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-pd107-round-3-spec/run.sh <games> <out>
#
# <games> holds 583-T15001M-INCOMING, 940-6107109-PUYO4, 941-HDR-0014-PUYOPUYO4,
# 1107-T38802M-SEVENTH-CROSS and 1315-T20801M-TETRIS-4D, each with IP.BIN and
# 1ST_READ.BIN, read in place. <out> is a scratch folder outside the
# repository: the raw outputs hold trace lines with instruction words, so only
# summ.py's and free.py's outputs (model-runs.txt, free.txt) belong in the
# repository.
set -eu
R=docs/evidence/cdda-early-sdk-pd107-round-3-spec
E=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_pd107.c"
python3 -I $R/make_emu_r3.py $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_r3.c"
cc -O2 -w "$O/emu_pd107.c" -o "$O/emu_pd107"
cc -O2 -w "$O/emu_r3.c" -o "$O/emu_r3"

# The CART study's fixed hardware answers, as the PenPen memory check.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000

# Check A: without EMU_TOPWATCH the new model prints what the PenPen check's
# model prints (940 to 60 million steps, with its allocator log).
P=940-6107109-PUYO4
env EMU_HW=$HW EMU_ALLOCLOG=8c114102,8c1141be "$O/emu_pd107" "$G/$P/IP.BIN" "$G/$P/1ST_READ.BIN" 60000000 8c114058 \
    > "$O/a1.json" 2> "$O/a1.err" || true
env EMU_HW=$HW EMU_ALLOCLOG=8c114102,8c1141be "$O/emu_r3" "$G/$P/IP.BIN" "$G/$P/1ST_READ.BIN" 60000000 8c114058 \
    > "$O/a2.json" 2> "$O/a2.err" || true
if cmp -s "$O/a1.json" "$O/a2.json" && cmp -s "$O/a1.err" "$O/a2.err"; then
    echo "check A: same output"; else echo "check A: DIFFERENT"; fi

# run NAME FOLDER INIT RET R5 STEPS JUMPS SKIPS [lease]
# INIT is syMalloc 1.01's initializer (allocate +0xAA, release +0x166); RET is
# where the heap call returns; R5 the call's bytes. With "lease", the stage's
# three calls at RET, as the stage makes them: allocate(R5 - 0x47000 - 0x40),
# allocate(0x47000), release(the first).
run() {
    name=$1 dir=$G/$2 init=$3 ret=$4 r5=$5 steps=$6 jumps=$7 skips=$8 lease=${9:-}
    a=$(printf %x $((0x$init+0xaa))) r=$(printf %x $((0x$init+0x166)))
    set -- env EMU_HW=$HW EMU_TOPWATCH=1 EMU_ALLOCLOG=$a,$r
    [ -n "$jumps" ] && set -- "$@" EMU_JUMP=$jumps
    [ -n "$skips" ] && set -- "$@" EMU_SKIP=$skips
    [ -n "$lease" ] && set -- "$@" EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000
    "$@" "$O/emu_r3" "$dir/IP.BIN" "$dir/1ST_READ.BIN" $steps $init > "$O/$name.json" 2> "$O/$name.err" || true
}

# 583 Incoming: the call at 8C061F12 returns 0 at once (a routine the model
# cannot run: it runs from the uncached area). No wait stepped past.
run 583-nl 583-T15001M-INCOMING 8c0a9af4 8c06040c 5082c0 3000000000 "" 8c061f12=0
run 583-l  583-T15001M-INCOMING 8c0a9af4 8c06040c 5082c0 3000000000 "" 8c061f12=0 lease
# 940 and 941 Puyo Puyo 4, 1107 Seventh Cross, 1315 Tetris 4D: one wait for a
# word that only an interrupt changes is stepped past (the model has none).
run 940-nl 940-6107109-PUYO4 8c114058 8c010222 cfbe60 1500000000 8c1195e0=8c1195e2 ""
run 940-l  940-6107109-PUYO4 8c114058 8c010222 cfbe60 1500000000 8c1195e0=8c1195e2 "" lease
run 941-nl 941-HDR-0014-PUYOPUYO4 8c184e18 8c010222 c68140 3000000000 8c18bedc=8c18bede ""
run 941-l  941-HDR-0014-PUYOPUYO4 8c184e18 8c010222 c68140 3000000000 8c18bedc=8c18bede "" lease
run 1107-nl 1107-T38802M-SEVENTH-CROSS 8c10a638 8c01022c 838840 3000000000 8c133d00=8c133d02 ""
run 1107-l  1107-T38802M-SEVENTH-CROSS 8c10a638 8c01022c 838840 3000000000 8c133d00=8c133d02 "" lease
run 1315-nl 1315-T20801M-TETRIS-4D 8c03cdc4 8c010a82 e1d240 3000000000 8c088dfc=8c088dfe ""
run 1315-l  1315-T20801M-TETRIS-4D 8c03cdc4 8c010a82 e1d240 3000000000 8c088dfc=8c088dfe "" lease

N="583-nl 583-l 940-nl 940-l 941-nl 941-l 1107-nl 1107-l 1315-nl 1315-l"
python3 -I $R/summ.py "$O" $N > "$O/model-runs.txt"
python3 -I $R/free.py "$O" $N > "$O/free.txt"
