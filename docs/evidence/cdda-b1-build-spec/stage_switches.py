#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which of the arena's and game window's switches each stage object of the standard CD music reader gets.
usage: stage_switches.py MAKE_N_OUTPUT   (make -n -B of the recipe in ../cdda-run-fix/build.sh)"""
import re, sys
want = ('vmu_native_heap_probe_stage.c', 'vmu_native_heap.c', 'vmu_native_resolution_cache.c', 'vmu_native_heap_budget.c')
for l in open(sys.argv[1]).read().replace('\\\n', ' ').split('\n'):
    m = re.search(r' -c (\S+)', l)
    if not m or m.group(1).split('/')[-1] not in want: continue
    o = re.search(r' -o (\S+)', l).group(1); o = o[o.rindex('/native/') + 1 if '/native/' in o else o.rindex('/stage/') + 1:]
    on = sorted({x[2:] for x in l.split() if re.match(r'-DKUI_NATIVE_(DUAL_READERS|GAME_STACK|CACHED_RESOLUTION|TOP_STACK|ZERO_TAIL)=', x)})
    print(o, ' '.join(on))
