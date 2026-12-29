#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The start-up of Jet Coaster Dream 2 and Jet Coaster Dream (Japan) in the evidence emulator: what each game asks
# its memory pool for, with and without the CD music reader's lease. Addresses and values only.
# usage: model.sh CORPUS SCRATCH > model.txt     (about ten seconds; CORPUS is read in place)
# The last part reads, from the model's RAM just after the vertex buffer's set-up, where the 3D library will put
# the drawing lists: 8C484654 (the buffer), 8C484830 and 8C484844 (the two frames). That RAM file (16 MB) holds the
# program: it stays in SCRATCH and is deleted at once. The model does not follow the library's own sharing-out of the
# buffer between its lists (its arithmetic there is floating point), so only these three addresses are printed.
# The emulator and its settings are ../cdda-odd-yamazaki/model.sh's. EMU_LEASE makes the stage's three calls, in the
# stage's order, when the pool's set-up returns: allocate(pool - lease - 0x40), allocate(lease), release(the first).
# EMU_POKE=addr:old:new checks a halfword of the loaded program and replaces it before the first step, as a
# memory-fit row does.
set -euo pipefail
C=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); E=$(cd "$H/.." && pwd)
mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu.c" | sha256sum -c - >&2
python3 -I - "$W/emu.c" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
at = '    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n'
assert s.count(at) == 1
s = s.replace(at, at + '''    if(getenv("EMU_POKE")){char *e=getenv("EMU_POKE");uint32_t a=(uint32_t)strtoul(e,&e,16)&0xffffffu;++e;
        unsigned o=(unsigned)strtoul(e,&e,16);++e;unsigned v=(unsigned)strtoul(e,&e,16);
        if((ram[a]|ram[a+1]<<8)!=(int)o){fprintf(stderr,"poke mismatch\\n");return 2;}
        ram[a]=(unsigned char)v;ram[a+1]=(unsigned char)(v>>8);}
''')
open(p, 'w').write(s)
PY
cc -O2 -w "$W/emu.c" -o "$W/emu"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
run() { # title game breaks allocator,release lease poke
    echo; echo "== $1"
    env EMU_HW=$HW EMU_SEED=0 ${5:+EMU_LEASE="$5"} EMU_ALLOCLOG="$4" ${6:+EMU_POKE=$6} \
        "$W/emu" "$C/games/$2/IP.BIN" "$C/games/$2/1ST_READ.BIN" 300000000 "$3" 40000000 \
        > "$W/run.out" 2> "$W/run.err" || true
    python3 -I "$E/cdda-kit-d-diagnosis/model_summary.py" "$W/run.out" "$W/run.err"
}
echo "emulator sha256 (before EMU_POKE) 8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63"
# Breaks: the pool's set-up; the game's first request; just after the vertex buffer's request; the next request.
N=607-T41201M-JETCOASTER-DREAM2; NB=8c1a3c0c,8c010136,8c1a7bf6,8c010158; NA=8c1a3cee,8c1a3dbc; NL=8c02e3d0,$NA
O=606-T40902M-JETCOASTER-DREAM; OB=8c073934,8c010128,8c0771fe,8c01014a; OA=8c073a16,8c073ae4; OL=8c024fbc,$OA
for G in $N $O; do echo "$G 1ST_READ.BIN sha256 $(sha256sum "$C/games/$G/1ST_READ.BIN" | cut -c1-64)"; done
run "Jet Coaster Dream 2, no reader" $N $NB $NA "" ""
run "Jet Coaster Dream 2, lease 47000, the program as it is" $N $NB $NA $NL,af8820,47000 ""
run "Jet Coaster Dream 2, lease 47000, halfword 8C01022E 003A -> 0035" $N $NB $NA $NL,af8820,47000 8c01022e:003a:0035
run "Jet Coaster Dream 2, lease 37000, the program as it is" $N $NB $NA $NL,b08820,37000 ""
run "Jet Coaster Dream, no reader" $O $OB $OA "" ""
run "Jet Coaster Dream, lease 47000, the program as it is" $O $OB $OA $OL,c95d00,47000 ""
echo; echo "== Jet Coaster Dream 2: where the drawing lists go after the vertex buffer's set-up"
lists() { # title lease poke
    env EMU_HW=$HW EMU_SEED=0 EMU_DUMP="$W/ram.bin" ${2:+EMU_LEASE="$2"} EMU_ALLOCLOG="$NA" ${3:+EMU_POKE=$3} \
        "$W/emu" "$C/games/$N/IP.BIN" "$C/games/$N/1ST_READ.BIN" 300000000 8c010158 1000 > /dev/null 2>&1 || true
    python3 -I -c 'import struct,sys
d = open(sys.argv[1], "rb").read()
w = lambda a: struct.unpack_from("<I", d, a & 0xFFFFFF)[0]
print("%-42s buffer %08X, first frame %08X, second frame %08X" % (sys.argv[2] + ":", w(0x8C484654), w(0x8C484830), w(0x8C484844)))' \
        "$W/ram.bin" "$1"
    rm -f "$W/ram.bin"
}
lists "no reader" "" ""
lists "lease 47000, the program as it is" $NL,af8820,47000 ""
lists "lease 47000, halfword 003A -> 0035" $NL,af8820,47000 8c01022e:003a:0035
