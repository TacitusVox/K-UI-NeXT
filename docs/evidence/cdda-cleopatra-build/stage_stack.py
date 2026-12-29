#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 2 (docs/cdda-cleopatra-study.md 4.5): sizes and stacks of the pd 2.02 reader beside the standard reader's.
../cdda-yamazaki-build/stage_stack.py for two builds; the functions whose frame differs are listed. Each function's stack
is the compiler's own number (the .su files), not a bound on the deepest call chain.
usage: stage_stack.py REPO STANDARD PD202   (build folders; sh-elf tools on PATH)"""
import re
import subprocess
import sys
from pathlib import Path
LIMIT = 0x8CFE0000  # tools/check_vmu_native_stage_stack.py


def symbols(elf):
    out = subprocess.check_output(['sh-elf-nm', str(elf)], text=True)
    return {f[2]: int(f[0], 16) for f in map(str.split, out.splitlines()) if len(f) == 3}


def stacks(build):
    out = {}
    for p in sorted((build / 'stage').rglob('*.su')):
        for line in p.read_text().splitlines():
            where, size, kind = line.split('\t')
            out[str(p.relative_to(build)), where.split(':')[0], where.split(':')[-1], line.split(':')[1]] = (int(size), kind)
    return out


repo, *builds = sys.argv[1:]
found = {}
for name, b in zip(('standard', 'pd 2.02'), map(Path, builds)):
    r = subprocess.run([sys.executable, repo + '/tools/check_vmu_native_stage_stack.py', str(b)], capture_output=True, text=True)
    w, a, s = symbols(b / 'native-worker.elf'), symbols(b / 'native-ra-aux.elf'), symbols(b / 'stage.elf')
    end = s['__retail_stage_live_end']
    assert end <= LIMIT
    top, low = w['__vmu_native_worker_end'], w['__vmu_native_worker_stack_bottom']
    found[name] = stacks(b)
    deepest = max(found[name].items(), key=lambda i: i[1][0])
    print(f'{name}: stage live end {end:08X}, limit {LIMIT:08X}, spare {LIMIT - end}; worker span {top - 0xAC100000:X}, '
          f'stack {top - low}, free below it {low - w["__vmu_native_worker_bss_end"]}; auxiliary stack '
          f'{a["__native_ra_stack_top"] - a["__native_ra_stack_bottom"]}')
    print(f'  stage functions {len(found[name])}, largest frame {deepest[1][0]} ({deepest[0][2]}), '
          f'not static: {sorted(k[2] for k, v in found[name].items() if v[1] != "static") or "none"}')
    print(f'  check_vmu_native_stage_stack.py exit {r.returncode}: {(r.stderr or r.stdout).strip().splitlines()[-1][:170]}')
for name in ('stage.bin', 'native-worker.bin', 'native-ra-aux.bin', 'retail-toy-test-105.kui'):
    a, b = ((Path(d) / name).stat().st_size for d in builds)
    print(f'{name}: {a} -> {b} ({b - a:+d})')
print('stage frames that differ, or are in one build only (file, function, standard, pd 2.02):')
where = {}
for n, f in enumerate(found.values()):
    for (obj, src, fn, _), v in sorted(f.items()):
        where.setdefault((src, fn), [[], []])[n].append(v[0])
for (src, fn), (a, b) in sorted(where.items()):
    if a != b:
        print(f'  {src} {fn} {a} {b}')
