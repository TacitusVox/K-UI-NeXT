#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-south-park-lock.md: South Park Rally (US, Europe)'s controller lock, in the reader's stage and in K-UI.

usage: test_native_rally_lock.py [--build DIR] [--program 1ST_READ.BIN]

- make -n of the round's recipe with and without TOY_RALLY_LOCK=1: every compile and link line is the same but for
  -DKUI_NATIVE_RALLY_LOCK=1, on each object linked into the stage and on nothing else; the switch takes 0 or 1 and
  needs round B2's rows and the third start-up form; the same for TOY_RALLY_EUROPE=1, which needs that switch;
- tests/test_native_rally_lock.c, `authored`, with K-UI's switches and with the stage's.
With --program: K-UI's own code makes the game's record, the stage's own code replays it, and the stage's installer
puts the lock gate into the program (`gate`).
With --build (a TOY_RALLY_LOCK=1 build): the stage holds the row, the resident parts none; the European program's row
only with TOY_RALLY_EUROPE=1."""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena_route as route  # noqa: E402

b1 = route.b1
ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_RALLY_LOCK=1'
EUROPE = '-DKUI_NATIVE_RALLY_EUROPE=1'
NEEDS = ('TOY_B1_ARENA=1', 'TOY_B2_ARENA=1', 'TOY_EARLY_P2_FORM2=1', 'TOY_EARLY_P2_FORM3=1')
SHA = bytes.fromhex('e065c0d3705405c73af608eba654a58c25e5a878088c0da4442c71c52ec6cc77')
SHA_E = bytes.fromhex('e3db6d0aa0cb10c96d0ea62f82a912d1dd61847dac497f3c3f2ac3ad7431ce4e')


def recipe(base, name, flag):
    old, new = b1.lines(b1.make(*base)), b1.lines(b1.make(*base, name))
    record = f"printf '%s\\n' '{name}' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the switch, {len(new)} with it')
    switched = set()
    for a, b in zip(old, new):
        require(flag not in a, a)
        if a != b:
            words = b.split()
            require(words.count(flag) == 1, b)
            words.remove(flag)
            require(' '.join(words) == a, f'another change: {b}')
            switched.add(re.search(r' -o (\S+)', b).group(1))
    link = [x for x in new if re.search(r' -o build/b1n/stage\.elf\b', x)]
    linked = {x for x in link[0].split() if x.endswith('.o')}
    switched.discard('build/b1n/stage_asm.s.original')
    require(len(link) == 1 and switched == linked, 'the switched objects are not the stage\'s')
    print(f'PASS the recipe, {name}: {len(switched)} stage objects with the switch, all that the stage links; every other '
          'line unchanged')


def refusals():
    needs = 'TOY_RALLY_LOCK needs TOY_B2_ARENA=1'
    for extra, text in (((*NEEDS, 'TOY_RALLY_LOCK=2'), 'TOY_RALLY_LOCK must be 0 or 1'),
                        ((*NEEDS[:3], 'TOY_EARLY_P2_FORM3=0', 'TOY_RALLY_LOCK=1'),
                         'requires the split startup reader'),
                        ((NEEDS[0], *NEEDS[2:], 'TOY_RALLY_LOCK=1'), needs),
                        ((*NEEDS, 'TOY_RALLY_LOCK=1', 'TOY_RALLY_EUROPE=2'), 'TOY_RALLY_EUROPE must be 0 or 1'),
                        ((*NEEDS, 'TOY_RALLY_EUROPE=1'), 'TOY_RALLY_EUROPE needs TOY_RALLY_LOCK=1'),
                        ((*NEEDS, 'TOY_RALLY_LOCK=1', 'TOY_RALLY_EUROPE=1', 'TOY_TV60=0'), 'TOY_RALLY_EUROPE needs TOY_TV60=1')):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value and a reader without round B2\'s rows or the third start-up form, and Europe without the lock')


def host(work, program):
    gui = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000',
                          *(f'build/dc/src/core/{c}.o' for c in route.CORE)], cwd=ROOT, capture_output=True, text=True)
    stage = route.switches(b1.make(*NEEDS, 'TOY_RALLY_LOCK=1', 'TOY_RALLY_EUROPE=1'), 'stage')
    record = work / 'record'
    for name, found in (('kui', route.switches(gui, 'gui')), ('stage', stage)):
        require(FLAG in found['vmu_native_discovery'] and FLAG in found['vmu_native_resolution_cache'] and
                FLAG in found['vmu_native_layout'], f'{name}: a file without the switch')
        require(all(EUROPE in found[x] for x in ('vmu_native_discovery', 'vmu_native_resolution_cache', 'vmu_native_layout',
                                                 'vmu_native_heap', 'vmu_native_exit')), f'{name}: a file without the European switch')
        built = route.compile_route(work, name, found, ['-DB1_BUILD=1'] if name == 'kui' else [])
        binary = work / name / 'rally-lock'
        subprocess.run(['cc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', *found['vmu_native_discovery'],
                        *(['-DRALLY_GATE=1'] if name == 'stage' else []), '-Iinclude', '-Isrc/core', '-Isrc/loader',
                        'tests/test_native_rally_lock.c',
                        *(str(work / name / f'{c}.o') for c in route.CORE if c != 'vmu_native_discovery'),
                        '-o', str(binary)], cwd=ROOT, check=True)
        runs = [[binary, 'authored']]
        if program:
            runs += [[built, 'build', program, record]] if name == 'kui' else []
            runs += [[built, 'replay', program, record]] + ([[binary, 'gate', program, record]] if name == 'stage' else [])
        for words in runs:
            run = subprocess.run(words, capture_output=True, text=True)
            require(run.returncode == 0, f'{name} {words[1]}: {run.stdout}{run.stderr}')
            print(f'{name}, {words[1]}:\n{run.stdout}', end='')


def linked(build):
    config = set((build / 'toy-suite-config').read_text().split())
    require({'TOY_B2_ARENA=1', 'TOY_RALLY_LOCK=1'} <= config, 'not a TOY_RALLY_LOCK=1 build')
    europe = 2 if 'TOY_RALLY_EUROPE=1' in config else 0
    # The program's digest is in the arena table and in the lock's row.
    require((build / 'stage.elf').read_bytes().count(SHA) == 2, 'the linked stage lacks the row')
    require((build / 'stage.elf').read_bytes().count(SHA_E) == europe, 'the European row')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        require(not any(x in (build / name).read_bytes() for x in (SHA, SHA_E)), f'{name} has a row')
    print(f'PASS the linked stage has the row{" and the European one" if europe else ""}; the resident parts have none')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('--program', type=Path)
    args = parser.parse_args()
    recipe(NEEDS, 'TOY_RALLY_LOCK=1', FLAG)
    recipe((*NEEDS, 'TOY_RALLY_LOCK=1'), 'TOY_RALLY_EUROPE=1', EUROPE)
    refusals()
    with tempfile.TemporaryDirectory() as work:
        host(Path(work), str(args.program.resolve()) if args.program else None)
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
