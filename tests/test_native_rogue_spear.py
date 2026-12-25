#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-rogue-spear-study.md 6: reader R, for Rogue Spear (Europe).

usage: test_native_rogue_spear.py [--build DIR]

- make -n of round B1's recipe with the 224-slot track map, with and without TOY_ROGUE_SPEAR=1: every compile and
  link line is the same but for -DKUI_NATIVE_ROGUE_SPEAR=1, which each object linked into the stage has and nothing
  else has; the switch is recorded, takes 0 or 1, and needs TOY_B1_ARENA=1, TOY_LONG_MAP=1 and TOY_MEMORY_FIT=1.
With --build (a TOY_ROGUE_SPEAR=1 build): the stage holds the program's place; the resident parts do not."""
import argparse
import re
import sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena as b1  # noqa: E402

ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_ROGUE_SPEAR=1'
BASE = ('TOY_B1_ARENA=1', 'TOY_LONG_MAP=1')
SHA = bytes.fromhex('d9211e593ed376aa9f655b22069fffde')


def recipe():
    old, new = b1.lines(b1.make(*BASE)), b1.lines(b1.make(*BASE, 'TOY_ROGUE_SPEAR=1'))
    record = "printf '%s\\n' 'TOY_ROGUE_SPEAR=1' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the switch, {len(new)} with it')
    switched = set()
    for a, b in zip(old, new):
        require(FLAG not in a, a)
        if a != b:
            words = b.split()
            require(words.count(FLAG) == 1, b)
            words.remove(FLAG)
            require(' '.join(words) == a, f'another change: {b}')
            switched.add(re.search(r' -o (\S+)', b).group(1))
    link = [x for x in new if re.search(r' -o build/b1n/stage\.elf\b', x)]
    require(len(link) == 1, f'{len(link)} links of the stage')
    linked = {x for x in link[0].split() if x.endswith('.o')}
    # stage_asm.o is assembled from this preprocessed text of its own source.
    switched.discard('build/b1n/stage_asm.s.original')
    require(switched == linked, 'the switched objects are not the stage\'s: ' + ' '.join(sorted(switched ^ linked)))
    print(f'PASS the recipe: {len(switched)} stage objects with the switch, all that the stage links; every other '
          'line unchanged')
    needs = 'TOY_ROGUE_SPEAR is reader R\'s'
    for extra, text in (((*BASE, 'TOY_ROGUE_SPEAR=2'), 'TOY_ROGUE_SPEAR must be 0 or 1'),
                        (('TOY_LONG_MAP=1', 'TOY_ROGUE_SPEAR=1'), needs), (('TOY_B1_ARENA=1', 'TOY_ROGUE_SPEAR=1'), needs),
                        ((*BASE, 'TOY_ROGUE_SPEAR=1', 'TOY_MEMORY_FIT=0'), needs)):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value, and a reader without the B1 table, the long map or the memory rows')


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_LONG_MAP=1', 'TOY_ROGUE_SPEAR=1'} <=
            set((build / 'toy-suite-config').read_text().split()), 'not a TOY_ROGUE_SPEAR=1 build')
    require((build / 'stage.elf').read_bytes().count(SHA) == 1, 'the linked stage has not exactly one row for the program')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        require(SHA not in (build / name).read_bytes(), f'{name} has the row')
    print('PASS the linked stage has the program\'s place; the resident parts have none of it')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    args = parser.parse_args()
    recipe()
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
