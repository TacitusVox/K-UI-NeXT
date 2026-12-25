#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# run.sh: step 0 of the pd 1.07 round 3 build, the deeper memory check (13 December 2026).
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-pd107-round-3-step0/run.sh <games> <out>
#
# <games> holds 583-T15001M-INCOMING, 940-6107109-PUYO4, 941-HDR-0014-PUYOPUYO4,
# 1107-T38802M-SEVENTH-CROSS and 1315-T20801M-TETRIS-4D, each with IP.BIN,
# 1ST_READ.BIN and startup-info.json (the extraction record; only its directory
# inventory is read), read in place. <out> is a scratch folder outside the
# repository: the raw outputs hold trace lines, so only step0.py's output
# (model-runs.txt) belongs in the repository.
set -eu
H=docs/evidence/cdda-early-sdk-pd107-round-3-step0
R=docs/evidence/cdda-early-sdk-pd107-round-3-spec
E=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $R/make_emu_r3.py $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_r3.c"
python3 -I $H/make_emu_r3s.py $R/make_emu_r3.py $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_r3s.c"
cc -O2 -w "$O/emu_r3.c" -o "$O/emu_r3"
cc -O2 -w "$O/emu_r3s.c" -o "$O/emu_r3s"

# The CART study's fixed hardware answers, as the PenPen memory check.
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000

# Check A: with none of the step's additions in use, the step-0 model prints
# what the spec's model prints (the spec's 940 run to 1.5 billion steps, with
# EMU_TOPWATCH and its allocator log: four skips at most, under 64 entries).
P=940-6107109-PUYO4
for m in emu_r3 emu_r3s; do
    env EMU_HW=$HW EMU_TOPWATCH=1 EMU_ALLOCLOG=8c114102,8c1141be EMU_JUMP=8c1195e0=8c1195e2 \
        "$O/$m" "$G/$P/IP.BIN" "$G/$P/1ST_READ.BIN" 1500000000 8c114058 > "$O/a-$m.json" 2> "$O/a-$m.err" || true
done
if cmp -s "$O/a-emu_r3.json" "$O/a-emu_r3s.json" && cmp -s "$O/a-emu_r3.err" "$O/a-emu_r3s.err"; then
    echo "check A: same output"; else echo "check A: DIFFERENT"; fi

# run NAME FOLDER INIT RET R5 JUMPS SKIPS OPEN READ FLAG [lease]
# INIT is syMalloc 1.01's initializer (allocate +0xAA, release +0x166); RET is
# where the heap call returns; R5 the call's bytes. JUMPS step past waits for
# words that only an interrupt or the video counter changes. SKIPS return at
# once with a fixed r0: the file system's set-up (0), its synchronous read
# (0), its status call (1, "complete"), and the program's own routines named
# below. OPEN and READ are the file system's open and asynchronous read
# (EMU_FS: open returns a handle record with the directory's size; read
# returns 0 and loads nothing). FLAG is the handle's open-flag offset. With
# "lease", the stage's three calls at RET, as the stage makes them:
# allocate(R5 - 0x47000 - 0x40), allocate(0x47000), release(the first).
run() {
    name=$1 dir=$G/$2 init=$3 ret=$4 r5=$5 jumps=$6 skips=$7 open=$8 read=$9
    shift 9
    flag=$1 lease=${2:-}
    a=$(printf %x $((0x$init+0xaa))) r=$(printf %x $((0x$init+0x166)))
    python3 -I $E/sizes.py "$dir/startup-info.json" > "$O/$name.sizes"
    set -- env EMU_HW=$HW EMU_TOPWATCH=1 EMU_ALLOCLOG=$a,$r EMU_JUMP=$jumps EMU_SKIP=$skips \
        EMU_FS=$open,$read,$O/$name.sizes EMU_FSFLAG=$flag
    [ -n "$lease" ] && set -- "$@" EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000
    "$@" "$O/emu_r3s" "$dir/IP.BIN" "$dir/1ST_READ.BIN" 1500000000 $init > "$O/$name.json" 2> "$O/$name.err" || true
}

# 583 Incoming. Waits: the frame loop's two (8C0ADF86, 8C0AE028) and the
# frame counter (8C0AD058), the PenPen check's waits found by their bytes
# (match.py). Skips: the routine that runs from the uncached area (8C061F12,
# as the spec's runs), the file system's set-up (8C0A91FC), its synchronous
# read (8C0A8C3C) and status (8C0A9068). Open 8C0A92FC, asynchronous read
# 8C0A8D44. Handle flag at +0x48, as PenPen.
J=8c0adf86=8c0adfa2,8c0ae028=8c0ae038,8c0ad058=8c0ad060
S=8c061f12=0,8c0a91fc=0,8c0a8c3c=0,8c0a9068=1
run 583-nl 583-T15001M-INCOMING 8c0a9af4 8c06040c 5082c0 $J $S 8c0a92fc 8c0a8d44 48 &
run 583-l  583-T15001M-INCOMING 8c0a9af4 8c06040c 5082c0 $J $S 8c0a92fc 8c0a8d44 48 lease &
wait
# 940 Puyo Puyo 4 (6107109). Waits: Ninja's vertical-blank counter (8C1195E0,
# as the spec's runs), the frame loop's two and the frame counter. Skips:
# set-up 8C1134A0, synchronous read 8C112DB4, status 8C113238. Open 8C1135A0,
# asynchronous read 8C112F14. Handle flag at +0x4C (this pressing's file
# system).
J=8c1195e0=8c1195e2,8c12a0aa=8c12a0c6,8c12a14c=8c12a15c,8c12917c=8c129184
S=8c1134a0=0,8c112db4=0,8c113238=1
run 940-nl 940-6107109-PUYO4 8c114058 8c010222 cfbe60 $J $S 8c1135a0 8c112f14 4c &
run 940-l  940-6107109-PUYO4 8c114058 8c010222 cfbe60 $J $S 8c1135a0 8c112f14 4c lease &
wait
# 941 Puyo Puyo 4 (HDR-0014): the same code at other addresses.
J=8c18bedc=8c18bede,8c19c9a6=8c19c9c2,8c19ca48=8c19ca58,8c19ba78=8c19ba80
S=8c184260=0,8c183b74=0,8c183ff8=1
run 941-nl 941-HDR-0014-PUYOPUYO4 8c184e18 8c010222 c68140 $J $S 8c184360 8c183cd4 4c &
run 941-l  941-HDR-0014-PUYOPUYO4 8c184e18 8c010222 c68140 $J $S 8c184360 8c183cd4 4c lease &
wait
# 1107 Seventh Cross. Waits as 940's. Skips: set-up 8C1094CC, synchronous
# read 8C108F0C, status 8C109338, and the program's timed wait 8C063D60 (it
# counts a timer the model does not run). Open 8C1095CC, asynchronous read
# 8C109014. Handle flag at +0x48.
J=8c133d00=8c133d02,8c14d0d6=8c14d0f2,8c14d178=8c14d188,8c14c1a8=8c14c1b0
S=8c1094cc=0,8c108f0c=0,8c109338=1,8c063d60=0
run 1107-nl 1107-T38802M-SEVENTH-CROSS 8c10a638 8c01022c 838840 $J $S 8c1095cc 8c109014 48 &
run 1107-l  1107-T38802M-SEVENTH-CROSS 8c10a638 8c01022c 838840 $J $S 8c1095cc 8c109014 48 lease &
wait
# 1315 Tetris 4D. Waits as 940's. Skips: set-up 8C03C4CC, synchronous read
# 8C03BF0C, status 8C03C338. Open 8C03C5CC, asynchronous read 8C03C014.
J=8c088dfc=8c088dfe,8c0a48a2=8c0a48be,8c0a4944=8c0a4954,8c0a3974=8c0a397c
S=8c03c4cc=0,8c03bf0c=0,8c03c338=1
run 1315-nl 1315-T20801M-TETRIS-4D 8c03cdc4 8c010a82 e1d240 $J $S 8c03c5cc 8c03c014 48 &
run 1315-l  1315-T20801M-TETRIS-4D 8c03cdc4 8c010a82 e1d240 $J $S 8c03c5cc 8c03c014 48 lease &
wait

python3 -I $H/step0.py "$O" 583:5082c0 940:cfbe60 941:c68140 1107:838840 1315:e1d240
