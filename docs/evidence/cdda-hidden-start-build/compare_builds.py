#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Two finished reader builds at one label: which linked parts and which objects differ in what they load, and the room.
usage: compare_builds.py ONE TWO   (build folders; sh-elf-nm on PATH). Names, sizes and hashes only."""
import hashlib
import struct
import subprocess
import sys
from pathlib import Path


def loaded(path):
    b = path.read_bytes()
    table, = struct.unpack_from('<I', b, 32)
    count, names = struct.unpack_from('<HH', b, 48)
    s = [struct.unpack_from('<10I', b, table + 40 * i) for i in range(count)]
    text = b[s[names][4]:s[names][4] + s[names][5]]
    out = {}
    for h in s:
        if h[2] & 2:  # SHF_ALLOC
            name = text[h[0]:text.index(b'\0', h[0])].decode()
            out.setdefault(name, []).append((h[5], '' if h[1] == 8 else hashlib.sha256(b[h[4]:h[4] + h[5]]).hexdigest()))
    return out


def symbols(elf):
    out = subprocess.check_output(['sh-elf-nm', str(elf)], text=True)
    return {f[2]: int(f[0], 16) for f in map(str.split, out.splitlines()) if len(f) == 3}


a, b = map(Path, sys.argv[1:3])
configs = [set((d / 'toy-suite-config').read_text().split('\n')) for d in (a, b)]
print('switches only in one:', sorted(configs[0] - configs[1]), 'only in two:', sorted(configs[1] - configs[0]))
for p in sorted(a.glob('*.bin')) + [a / 'retail-toy-test-105.kui']:
    q = b / p.name
    same = p.read_bytes() == q.read_bytes()
    print(f'{p.name}: {p.stat().st_size} -> {q.stat().st_size} bytes, {"the same bytes" if same else "differs"}')
objects = {str(p.relative_to(a)) for p in a.rglob('*.o')}
assert objects == {str(p.relative_to(b)) for p in b.rglob('*.o')}
size = lambda s: sum(n for v in s.values() for n, _ in v)
moved = [(o, x, y) for o in sorted(objects) if (x := loaded(a / o)) != (y := loaded(b / o))]
print(f'{len(objects)} objects, {len(moved)} differ in what they load:')
for o, x, y in moved:
    print(f'  {o}: {size(x)} -> {size(y)} bytes')
for name, d in (('one', a), ('two', b)):
    w, x, s = (symbols(d / n) for n in ('native-worker.elf', 'native-ra-aux.elf', 'stage.elf'))
    low = w['__vmu_native_worker_stack_bottom']
    print(f'{name}: worker span {w["__vmu_native_worker_end"] - 0xAC100000}, free below its stack '
          f'{low - w["__vmu_native_worker_bss_end"]}; stage live end {s["__retail_stage_live_end"]:08X}, '
          f'spare below 8CFE0000 {0x8CFE0000 - s["__retail_stage_live_end"]}')
