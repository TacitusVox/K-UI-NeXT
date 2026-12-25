#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# step0-run.sh: the step-0 style memory check of the pd 1.07 round 4 spec (13 December 2026, CST), for
# Godzilla Generations (502) and Monaco Grand Prix Racing Simulation 2 (J, 753). About 10 minutes.
#
# usage, from the repository root:
#   sh docs/evidence/cdda-early-sdk-pd107-round-4-spec/step0-run.sh <games> <out>
#
# <games> holds 502-HDR-0004-GODZILLA-GENERATIONS and 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2,
# each with IP.BIN, 1ST_READ.BIN and startup-info.json (only its directory inventory is read), read in
# place. <out> is a scratch folder outside the repository: the raw outputs hold trace lines, so only
# step0.py's output belongs in the repository. Round 3's step-0 model, unchanged.
set -eu
H=docs/evidence/cdda-early-sdk-pd107-round-3-step0
R=docs/evidence/cdda-early-sdk-pd107-round-3-spec
E=docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13
C=docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13
F=docs/evidence/cdda-f1-study-2026-12-11
G=$1
O=$2
mkdir -p "$O"
python3 -I $H/make_emu_r3s.py $R/make_emu_r3.py $E/make_emu_pd107.py $C/make_emu_sound.py $F/emu.c "$O/emu_r3s.c"
cc -O2 -w "$O/emu_r3s.c" -o "$O/emu_r3s"
# emu_r3t: the same model, which also prints the registers at the first access of each top-watch kind.
python3 -I - "$O/emu_r3s.c" "$O/emu_r3t.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = "if(!top_n[k]){top_first_pc[k]=pc;top_first_step[k]=steps;}"
assert s.count(old) == 1
new = old[:-1] + ('fprintf(stderr,"{\\"top_first\\":%u,\\"pc\\":\\"%08x\\",\\"pr\\":\\"%08x\\",\\"r4\\":\\"%08x\\",'
                  '\\"r5\\":\\"%08x\\",\\"r6\\":\\"%08x\\",\\"sp\\":\\"%08x\\",\\"step\\":%llu}\\n",k,pc,pr,r[4],r[5],r[6],r[15],'
                  '(unsigned long long)steps);}')
open(sys.argv[2], 'w').write(s.replace(old, new))
PY
cc -O2 -w "$O/emu_r3t.c" -o "$O/emu_r3t"
emu=emu_r3s
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000

# run NAME FOLDER INIT RET R5 JUMPS SKIPS OPEN READ FLAG [lease [STEPS]], as round 3's step 0.
run() {
    name=$1 dir=$G/$2 init=$3 ret=$4 r5=$5 jumps=$6 skips=$7 open=$8 read=$9
    shift 9
    flag=$1 lease=${2:-} steps=${3:-1500000000}
    a=$(printf %x $((0x$init+0xaa))) r=$(printf %x $((0x$init+0x166)))
    python3 -I $E/sizes.py "$dir/startup-info.json" > "$O/$name.sizes"
    set -- env EMU_HW=$HW EMU_TOPWATCH=1 EMU_ALLOCLOG=$a,$r EMU_JUMP=$jumps EMU_SKIP=$skips \
        EMU_FS=$open,$read,$O/$name.sizes EMU_FSFLAG=$flag
    [ -n "$lease" ] && set -- "$@" EMU_LEASE=$ret,$a,$r,$(printf %x $((0x$r5-0x47000-0x40))),47000
    "$@" "$O/$emu" "$dir/IP.BIN" "$dir/1ST_READ.BIN" $steps $init > "$O/$name.json" 2> "$O/$name.err" || true
}

# The library addresses below were found by their bytes from round 3's step-0 addresses (match.py of
# the PenPen memory check): 502 from Tetris 4D (1315) and Incoming (583), 753 from Puyo Puyo 4 (940).
# Where the 16 bytes recur (the status call), the one at the same distance from the set-up was taken.
# 502 Godzilla Generations. Waits: Ninja's vertical-blank counter (8C0E6078), the frame loop's two
# (8C0F53A6, 8C0F5448) and the frame counter (8C0F4478). Skips: the file system's set-up (8C0D127C),
# its synchronous read (8C0D0CBC) and status (8C0D10E8). Open 8C0D137C, asynchronous read 8C0D0DC4.
# Handle flag at +0x48, as 1315's and 583's file system.
J=8c0e6078=8c0e607a,8c0f53a6=8c0f53c2,8c0f5448=8c0f5458,8c0f4478=8c0f4480
S=8c0d127c=0,8c0d0cbc=0,8c0d10e8=1
run 502-nl 502-HDR-0004-GODZILLA-GENERATIONS 8c0d1b74 8c010222 c41fa0 $J $S 8c0d137c 8c0d0dc4 48 &
run 502-l  502-HDR-0004-GODZILLA-GENERATIONS 8c0d1b74 8c010222 c41fa0 $J $S 8c0d137c 8c0d0dc4 48 lease &
wait
# 753 Monaco Grand Prix Racing Simulation 2 (J). Waits: 8C160A80, 8C1626E6, 8C162788, 8C1617B8, as
# 940's. Skips: set-up 8C15DF58, synchronous read 8C15D86C, status 8C15DCF0. Open 8C15E058,
# asynchronous read 8C15D9CC. Handle flag at +0x4C, as 940's file system.
J=8c160a80=8c160a82,8c1626e6=8c162702,8c162788=8c162798,8c1617b8=8c1617c0
S=8c15df58=0,8c15d86c=0,8c15dcf0=1
run 753-nl 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 8c0f4820 b5d7a0 $J $S 8c15e058 8c15d9cc 4c &
run 753-l  753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 8c0f4820 b5d7a0 $J $S 8c15e058 8c15d9cc 4c lease &
wait
# 753 again with the lease, stopped at step 1,009,500,000: before the copy that walks the address space
# (spec 3.8), to see whether the game writes the reader's low memory before it.
run 753-l-cut 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 8c0f4820 b5d7a0 $J $S 8c15e058 8c15d9cc 4c lease 1009500000
# 753 without the lease on emu_r3t: the registers at the first access of each kind (the copy's pointers
# and its count).
emu=emu_r3t
run 753-nl-regs 753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2 8c15e868 8c0f4820 b5d7a0 $J $S 8c15e058 8c15d9cc 4c

python3 -I $H/step0.py "$O" 502:c41fa0 753:b5d7a0
python3 -I "$(dirname "$0")/lows.py" "$O"/502-nl.json "$O"/502-l.json "$O"/753-nl.json "$O"/753-l.json "$O"/753-l-cut.json
grep '^{"top_first"' "$O/753-nl-regs.err"
