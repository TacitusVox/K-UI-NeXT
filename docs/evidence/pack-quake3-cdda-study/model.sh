#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Quake III's game program in the shared host model, from its first instruction, as it is and with the
# three halfwords of rows.py: the two memory calls' arguments, what happens to the reader's proposed
# place, the writes into the reader's other memory, and the interrupt table around the borrowed call.
# Addresses, sizes and counts only.
#
# usage: model.sh FILES SCRATCH > outputs/model.txt
#   FILES is the owner's unpacked folder (IP.BIN, QUAKE3/Q3_USA.BIN), read in place. SCRATCH (under
#   1 MB) holds the model: keep it out of the repository.
# Half a minute. The model has no disc, no interrupts and no memory card. The disc library's start is
# stepped over (it answers "started"); the run ends where the game first needs a file and gives up.
set -euo pipefail
F=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); E=$(cd "$H/.." && pwd)
mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu0.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu0.c" | sha256sum -c - >&2
python3 -I "$E/cdda-v-rally-study/make_model.py" "$W/emu0.c" "$W/emu.c"
cc -O2 -w "$W/emu.c" -o "$W/emu"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
ROW=8c14da94:b460:2460,8c14da96:8c54:8c59,8c050816:e010:e00e
HOOK=8c05505a            # the borrowed call
GDFS=8c118ec0=0          # the disc library's start, stepped over
run() { # break place-begin place-end [pokes] [hook]
    env EMU_HW=$HW EMU_SEED=${SEED:-0} ${MEMSEED:+EMU_MEMSEED=$MEMSEED} ${4:+EMU_POKES=$4} EMU_SKIP=$GDFS \
        EMU_PLACE="${5:-$HOOK},$2,$3" nice "$W/emu" "$F/IP.BIN" "$F/QUAKE3/Q3_USA.BIN" 400000000 "$1" 1 > "$W/out" 2> "$W/err"
    python3 -I - "$W/out" "$W/err" <<'PY'
import json, sys
out = json.loads(open(sys.argv[1]).read())
for hit in out["hits"][:1]:
    print("  reached %s after %d steps: R4 %s R5 %s, stack %s" % (hit["at"].upper(), hit["steps"], hit["r4"].upper(), hit["r5"].upper(), hit["sp"].upper()))
if not out["hits"]:
    print("  not reached: the run ended by %s at %s" % (out.get("end"), str(out.get("pc")).upper()))
for line in open(sys.argv[2]):
    if line.startswith("{") and "place" in line:
        d = json.loads(line)
        print("  %s-%s: writes before the borrowed call %d%s, all zero at the call: %s, writes after it %d%s" % (
            d["place"][0].upper(), d["place"][1].upper(), d["writes_before"],
            " (first by %s)" % d["first_before"][0].upper() if d["writes_before"] else "",
            "yes" if d["zero_at_hook"] == 1 else "no", d["writes_after"],
            " (first by %s at %s)" % (d["first_after"][0].upper(), d["first_after"][1].upper()) if d["writes_after"] else ""))
PY
    rm -f "${W:?}/out" "${W:?}/err"
}
both() { # title break
    echo; echo "== $1"
    echo " as on the disc:"; run "$2" 8c54b460 8c592460 ""
    echo " with the three halfwords:"; run "$2" 8c54b460 8c592460 $ROW
}
both "the pool's start (routine 8C11B720: R4 its first address, R5 its size)" 8c11b720
both "the level memory's start (routine 8C0746B8: R4 its first address, R5 its size)" 8c0746b8
both "to where the model stops (the game's shutdown, 8C054FB8, after a file it cannot open)" 8c054fb8
echo; echo "== with the three halfwords, from other starting states, to the level memory's start"
for s in 1 2 3; do echo " random memory, seed $s:"; MEMSEED=$s run 8c0746b8 8c54b460 8c592460 $ROW; done
for s in 1 2 3; do echo " random memory, registers and hardware answers, seed $s:"; SEED=$s run 8c0746b8 8c54b460 8c592460 $ROW; done
echo; echo "== with the three halfwords, the reader's other memory, to where the model stops"
echo " its low memory:"; run 8c054fb8 8c004000 8c00c000 $ROW
echo " the window of its start-up part:"; run 8c054fb8 8ce00000 8cf00000 $ROW
echo " the launch's stack area under 8CFF0000:"; run 8c054fb8 8cfe0000 8cff0000 $ROW
echo; echo "== the interrupt table at 8C00F400 around the borrowed call (with the three halfwords)"
echo " counted from the call:"; run 8c055070 8c00f400 8c00fc00 $ROW
echo " counted from its return, 8C05505E:"; run 8c055070 8c00f400 8c00fc00 $ROW 8c05505e
