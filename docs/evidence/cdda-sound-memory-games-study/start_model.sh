#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Two start-ups in the evidence emulator (the one of ../cdda-odd-yamazaki/model.sh, without its EMU_POKE).
# 1. Hydro Thunder (US, V1.002) to the call that starts its heap, for six seeds of every unknown value:
#    the values a start row in K-UI needs. 2. Hydro Thunder (E) with the reader's lease of 0x47000 bytes
#    taken from the bottom of its pool, and its first requests after that.
# usage: start_model.sh CORPUS SCRATCH > results/start-model.txt   (a minute; CORPUS is read in place)
set -euo pipefail
C=$1; W=$2; E=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu.c" >&2
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu.c" | sha256sum -c - >&2
cc -O2 -w "$W/emu.c" -o "$W/emu"
export EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
echo "== Hydro Thunder (US, V1.002) at the call that starts its heap, 8C0A897C; the delay slot adds 32 to R4"
Y=$C/games/573-T-9702N-HYDRO-THUNDER
for s in 0 1 2 3 4 5; do
  EMU_SEED=$s "$W/emu" "$Y/IP.BIN" "$Y/1ST_READ.BIN" 60000000 8c0a897c 0 > "$W/us.out" 2> /dev/null || true
  python3 -I -c 'import json,sys
h=json.loads(open(sys.argv[1]).read().strip().splitlines()[0])["hits"][0]
print("  seed",sys.argv[2],"R4",h["r4"],"R5",h["r5"],"PR",h["pr"],"R15",h["sp"],"unknown bits in R4/R5/PR/R15",h["m4"],h["m5"],h["mpr"],h["msp"])' "$W/us.out" "$s"
done
echo "== Hydro Thunder (E): lease of 0x47000 taken when the heap start 8C09643A returns, then every request of the pool"
Y=$C/games/571-T-9702D-50-HYDRO-THUNDER
EMU_SEED=0 EMU_LEASE=8c09643e,8c1bf94a,8c1bf9fc,bc5ce0,47000 EMU_ALLOCLOG=8c1bf94a,8c1bf9fc \
  "$W/emu" "$Y/IP.BIN" "$Y/1ST_READ.BIN" 60000000 8c09642e 200000000 > "$W/e.out" 2> "$W/e.err" || true
python3 -I "$E/cdda-kit-d-diagnosis/model_summary.py" "$W/e.out" "$W/e.err"
