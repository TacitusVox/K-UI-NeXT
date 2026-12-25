#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 8, sizes and stacks of reader Y beside the long-map-only and standard builds at the same label. Each function's
stack is the compiler's own number (the .su files), not a bound on the deepest call chain;
tools/check_vmu_native_stage_stack.py's answer is printed for each.
usage: stage_stack.py REPO STANDARD LONG Y   (build folders; sh-elf tools on PATH)"""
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
for name, b in zip(('standard', 'long map only', 'Y'), map(Path, builds)):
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
same = found['long map only'] == found['Y']
print(f"every stage function's frame, Y against the long map only: {'equal' if same else 'DIFFERENT'}")
sys.exit(not same)
