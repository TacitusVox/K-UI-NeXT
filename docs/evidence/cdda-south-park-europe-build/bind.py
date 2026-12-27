#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""bind.py WORK_DIR 1ST_READ.BIN...   (from the repository root)
K-UI's own code makes the record of each program, and ../cdda-mk-gold-build/bind.c, compiled with the switches of this round's reader stage, asks the
reader's check of the controller buffers about right and wrong memory."""
import subprocess
import sys
from pathlib import Path
sys.path.insert(0, 'tests')
import test_native_b1_arena_route as route  # noqa: E402
b1 = route.b1
work, programs = Path(sys.argv[1]).resolve(), [str(Path(p).resolve()) for p in sys.argv[2:]]
gui = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000',
                      *(f'build/dc/src/core/{c}.o' for c in route.CORE)], cwd=b1.ROOT, capture_output=True, text=True)
kui = route.compile_route(work, 'kui', route.switches(gui, 'gui'), ['-DB1_BUILD=1'])
found = route.switches(b1.make(*(Path(__file__).with_name('recipes') / 'spe').read_text().split()), 'stage')
route.compile_route(work, 'stage', found, [])
record, binary = str(work / 'record'), str(work / 'bind')
subprocess.run(['cc', '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', *found['vmu_native_resolution_cache'], '-Iinclude',
                str(Path(__file__).resolve().parent.parent / 'cdda-mk-gold-build/bind.c'), *(str(work / 'stage' / f'{c}.o') for c in route.CORE), '-o', binary],
               cwd=b1.ROOT, check=True)
bad = 0
for program in programs:
    print(Path(program).parent.name, flush=True)
    subprocess.run([str(kui), 'build', program, record], check=True)
    bad |= subprocess.run([binary, program, record]).returncode
sys.exit(bad)
