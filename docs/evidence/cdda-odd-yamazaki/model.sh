#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Yamazaki's start-up in the evidence emulator, beside the CD music reader's lease, with the 4 MiB
# request as it is and with the proposed one halfword. Addresses and values only.
# usage: model.sh CORPUS SCRATCH > model.txt     (about a minute; CORPUS is read in place)
# It is ../cdda-kit-d-diagnosis/model.sh's emulator and settings with one addition: EMU_POKE=addr:old:new
# checks a halfword of the loaded image and replaces it before the first step, as the stage's memory-fit row does.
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
Y=$C/games/473-HDR-0050-YAMAZAKI
run() { # title lease poke
    echo; echo "== $1"
    env EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000 \
        EMU_SEED=0 EMU_LEASE="$2" EMU_ALLOCLOG=8c06db32,8c06dc00 EMU_JUMP=8c0a5906=8c0a590e ${3:+EMU_POKE=$3} \
        "$W/emu" "$Y/IP.BIN" "$Y/1ST_READ.BIN" 60000000 8c071382,8c012134,8c012156,8c074774 20000000 \
        > "$W/run.out" 2> "$W/run.err" || true
    python3 -I "$E/cdda-kit-d-diagnosis/model_summary.py" "$W/run.out" "$W/run.err"
}
echo "emulator sha256 (before EMU_POKE) 8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63"
echo "1ST_READ.BIN sha256 $(sha256sum "$Y/1ST_READ.BIN" | cut -c1-64)"
run "lease 47000, the program as it is" 8c013760,8c06db32,8c06dc00,67b620,47000 ""
run "lease 47000, halfword 8C012182 0040 -> 003C" 8c013760,8c06db32,8c06dc00,67b620,47000 8c012182:0040:003c
run "lease 37000, the program as it is" 8c013760,8c06db32,8c06dc00,68b620,37000 ""
