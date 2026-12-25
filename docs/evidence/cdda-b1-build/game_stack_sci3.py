#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tests/test_native_game_stack.py --build on an SCI3 reader. That test's last part (the top-stack checks, with the
arena installer's call of the stack predicate) names the old SCI low reader's addresses, so it stops on every SCI3
build, the standard one included. Here the three addresses come from the STANDARD build's low reader, whose bytes the
B1 build's must equal; everything else is the test as it is.
usage: game_stack_sci3.py REPO STANDARD_BUILD BUILD"""
import sys
from pathlib import Path
sys.dont_write_bytecode = True
root, standard, build = (Path(x).resolve() for x in sys.argv[1:4])
sys.path[:0] = [str(root / 'tests'), str(root / 'tools')]
import test_native_game_stack as g  # noqa: E402
import check_vmu_native_worker_gateway as gw  # noqa: E402
from hook_putback_symbols import reader  # noqa: E402
sci = gw.read_elf(standard / 'resident-sci.elf')
g.t.SCI = {'variables': reader(standard / 'resident-sci.elf'), 'control': sci[4]['_kui_vmu_observe_boot_control'][:2],
           'original': sci[4]['_kui_vmu_native_heap_original'][:2]}
print('SCI3 low reader: ' + ', '.join(f'{k} {v:08X}' if isinstance(v, int) else f'{k} {v[0]:08X}' for k, v in g.t.SCI.items()))
# The check of the installers' instruction shape knows only the pool installer from before pd 1.07 (its pool start is
# now chosen by family), so it is asked of the arena installer alone, the one round B1 changes.
g.t.INSTALLERS = ('_native_arena_install',)
print('installer shape asked of _native_arena_install only')
g.linked(build, 'sh-elf-')
