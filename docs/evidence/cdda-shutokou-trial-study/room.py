#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The room in a linked CD music reader, from its own symbols, and the word it publishes.
usage: room.py BUILD EVERYDAY.kui   (sh-elf tools on PATH)"""
import struct
import subprocess
import sys
from pathlib import Path
LIMIT = 0x8CFE0000  # tools/check_vmu_native_stage_stack.py


def symbols(elf):
    out = subprocess.check_output(['sh-elf-nm', str(elf)], text=True)
    return {f[2]: int(f[0], 16) for f in map(str.split, out.splitlines()) if len(f) == 3}


b, everyday = Path(sys.argv[1]), Path(sys.argv[2]).read_bytes()
w, s = symbols(b / 'native-worker.elf'), symbols(b / 'stage.elf')
kui = (b / 'retail-toy-test-105.kui').read_bytes()
print(f"worker: free below its stack {w['__vmu_native_worker_stack_bottom'] - w['__vmu_native_worker_bss_end']} bytes")
print(f"stage: ends at {s['__retail_stage_live_end']:08X}, limit {LIMIT:08X}, spare {LIMIT - s['__retail_stage_live_end']} bytes")
for name in ('native-worker.bin', 'native-ra-aux.bin', 'resident-sci.bin', 'resident-legacy.bin', 'stage.bin'):
    print(f'{name}: {(b / name).stat().st_size} bytes')
for name, d in (('this reader', kui), ('the everyday reader', everyday)):
    print(f"{name}: {len(d)} bytes, build {d[40:52].decode()}, published word {struct.unpack_from('<I', d, 0x40 + 0x15C)[0]:08X}")
