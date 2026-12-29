#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""bind_rally.py WORK_DIR SOUTH_PARK_RALLY_1ST_READ.BIN   (from the repository root)
K-UI's own code makes the record of South Park Rally (US), and bind_rally.c, compiled with the switches of round B2's reader stage,
asks the reader's check of the controller buffers about right and wrong memory (docs/cdda-b2-seven-games-study.md 10, check 6)."""
import subprocess
import sys
from pathlib import Path
sys.path.insert(0, 'tests')
import test_native_b1_arena_route as route  # noqa: E402
b1 = route.b1
work, program = Path(sys.argv[1]).resolve(), str(Path(sys.argv[2]).resolve())
gui = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000',
                      *(f'build/dc/src/core/{c}.o' for c in route.CORE)], cwd=b1.ROOT, capture_output=True, text=True)
kui = route.compile_route(work, 'kui', route.switches(gui, 'gui'), ['-DB1_BUILD=1'])
found = route.switches(b1.make('TOY_B1_ARENA=1', 'TOY_B2_ARENA=1'), 'stage')
route.compile_route(work, 'stage', found, [])
record, binary = str(work / 'record'), str(work / 'bind-rally')
subprocess.run([str(kui), 'build', program, record], check=True)
subprocess.run(['cc', '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', *found['vmu_native_resolution_cache'], '-Iinclude',
                str(Path(__file__).with_name('bind_rally.c')), *(str(work / 'stage' / f'{c}.o') for c in route.CORE), '-o', binary],
               cwd=b1.ROOT, check=True)
sys.exit(subprocess.run([binary, program, record]).returncode)
