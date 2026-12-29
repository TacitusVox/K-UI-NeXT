#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-cleopatra-study.md 4.2: the switch TOY_PD202 of the CD music reader's recipe.

make -n of the standard CD music reader's recipe with and without TOY_PD202=1: every line is the same but for
-DKUI_NATIVE_PD202=1, which the stage's and the worker's objects have; the switch is recorded, needs TOY_PD107=1
and takes 0 or 1 only. Without it no line names it, so every other recipe compiles what it compiled before."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_native_b1_arena import lines, make, require  # noqa: E402

FLAG = '-DKUI_NATIVE_PD202=1'


def main():
    old, new = lines(make()), lines(make('TOY_PD202=1'))
    record = "printf '%s\\n' 'TOY_PD202=1' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the switch, {len(new)} with it')
    switched = []
    for a, b in zip(old, new):
        require('PD202' not in a, a)
        if a != b:
            words = b.split()
            require(words.count(FLAG) == 1, b)
            words.remove(FLAG)
            require(' '.join(words) == a, f'another change: {b}')
            switched.append(b)
    text = '\n'.join(switched)
    for source in ('src/loader/vmu_native_passive.c', 'src/loader/vmu_native_passive_hooks.S',
                   'src/loader/vmu_native_sdk_coherence.c', 'src/loader/vmu_native_sdk_coherence.S',
                   'src/loader/vmu_native_heap_probe_stage.c', 'src/core/vmu_native_resolution_cache.c',
                   'src/core/vmu_native_layout.c'):
        require(source in text, f'{source} is not compiled with the switch')
    # The CART recipe asks for few other switches, so pd 1.07's can be taken away there.
    for extra, message in ((('TOY_PD202=2',), 'TOY_PD202 must be 0 or 1'),
                           (('TOY_PD202=1', 'TOY_PD107=0'), 'TOY_PD202 is built on pd 1.07')):
        run = make(*extra, recipe='cart')
        require(run.returncode and message in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print(f'PASS the recipe: {len(switched)} of {len(old)} lines get {FLAG} and nothing else changes; '
          'another value and a reader without TOY_PD107 are refused')


if __name__ == '__main__':
    main()
