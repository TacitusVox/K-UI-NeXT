#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-b1-build-spec.md 5, check 5: the arena route on the six real programs, read in place.

usage: test_native_b1_arena_route.py [--rogue-spear | --vrally | --b2 | --mk-gold | --mk-europe | --hoopz-soccer | --rally-europe | --deep-fighter | --fisheyes | --quake3 | --ggx | --ggs] WORK_DIR PROGRAMS   (PROGRAMS: lines of ID<TAB>PATH)
  --rogue-spear: the stage's switches with Rogue Spear's reader's own too (docs/cdda-rogue-spear-study.md 6)
  --vrally: the stage's switches with TOY_VRALLY=1 too (docs/cdda-v-rally-study.md 7)
  --b2: the stage's switches with TOY_B2_ARENA=1 too (docs/cdda-b2-build.md)
  --mk-gold: the stage's switches of the reader for Mortal Kombat Gold and South Park Rally too
    (docs/cdda-mk-gold-study.md, docs/cdda-south-park-lock.md)
  --mk-europe: those and the European disc's
  --hoopz-soccer: the stage's switches with TOY_HOOPZ=1 and TOY_SOCCER=1 too (docs/stragglers-for-3.0-study.md)
  --rally-europe: those of --mk-gold and South Park Rally's European disc's
  --deep-fighter: the stage's switches with TOY_DEEP_FIGHTER=1 too (docs/cdda-deep-fighter-build.md)
  --fisheyes: the stage's switches with TOY_FISHEYES=1 too (docs/cdda-fisheyes-wild-build.md)
  --quake3: the stage's switches with TOY_QUAKE3=1 too (docs/pack-quake3-cdda-spec.md); needs K-UI's GUI_QUAKE3
  --ggx, --ggs: the stage's switches with TOY_GGX=1 or 2 too (docs/cdda-unknown-sound-driver-study.md)

tests/test_vmu_native_b1_arena_route.c compiled twice from the production sources, each file with the switches
its own make line gives it: K-UI's (Makefile.dc, default GUI) and the B1 reader stage's. K-UI's builds each
record with the flag; both replay it, find the plan again, make the lease and the worker's lifetime plan."""
import re
import shlex
import subprocess
import sys
from pathlib import Path
sys.dont_write_bytecode = True
import test_native_b1_arena as b1  # noqa: E402

CORE = ('vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout '
        'vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 '
        'vmu_native_discovery_pd107 vmu_native_discovery_pd202 vmu_native_stage_placement vmu_native_lifetime hash data native_scan_index').split()


def switches(text, kind):
    """core file: the -DKUI_ words of its compile line."""
    found = {}
    # The lifetime plan is the worker's file; every other one is taken from the stage.
    for line in b1.lines(text):
        m = re.search(r' -c (?:-o \S+ )?src/core/(\w+)\.c\b', line) or re.search(r'\bsrc/core/(\w+)\.c -o \S+\.o', line)
        if m and (kind == 'gui' or ' -o build/b1n/stage/' in line or
                  (m[1] == 'vmu_native_lifetime' and ' -o build/b1n/native/' in line)):
            words = [w for w in shlex.split(line) if w.startswith('-DKUI_') and 'KUI_BUILD_ID' not in w]
            found.setdefault(m[1], words)
    return found


def compile_route(work, name, found, extra):
    out = work / name
    out.mkdir(parents=True, exist_ok=True)
    main = found['vmu_native_resolution_cache']
    b1.require(b1.FLAG in main and b1.FLAG in found['vmu_native_heap'], f'{name}: a file without the switch')
    missing = [c for c in CORE if c not in found]
    objects = []
    for c in CORE:
        objects.append(str(out / f'{c}.o'))
        subprocess.run(['cc', '-std=c11', '-O1', '-w', *found.get(c, main), '-Iinclude', '-Isrc/core', '-Isrc/loader',
                        '-c', f'src/core/{c}.c', '-o', objects[-1]], cwd=b1.ROOT, check=True)
    binary = out / 'route'
    subprocess.run(['cc', '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', *main, *extra, '-Iinclude',
                    'tests/test_vmu_native_b1_arena_route.c', *objects, '-o', str(binary)], cwd=b1.ROOT, check=True)
    print(f'{name}: {len(CORE) - len(missing)} core files with their own switches; '
          f'not in that build, compiled with the replay\'s: {", ".join(missing) or "none"}')
    return binary


def main():
    args, extra = sys.argv[1:], []
    if args[:1] == ['--rogue-spear']:
        args, extra = args[1:], ['TOY_LONG_MAP=1', 'TOY_ROGUE_SPEAR=1']
    elif args[:1] == ['--vrally']:
        args, extra = args[1:], ['TOY_VRALLY=1']
    elif args[:1] == ['--b2']:
        args, extra = args[1:], ['TOY_B2_ARENA=1']
    elif args[:1] == ['--mk-gold']:
        args, extra = args[1:], ['TOY_MEMORY_FIT_OWN_SIZE=1', 'TOY_MK_GOLD=1', 'TOY_B2_ARENA=1', 'TOY_RALLY_LOCK=1']
    elif args[:1] == ['--mk-europe']:
        args, extra = args[1:], ['TOY_MEMORY_FIT_OWN_SIZE=1', 'TOY_MK_GOLD=1', 'TOY_MK_CHANNELS=1', 'TOY_MK_EUROPE=1', 'TOY_B2_ARENA=1',
                                 'TOY_RALLY_LOCK=1']
    elif args[:1] == ['--hoopz-soccer']:
        args, extra = args[1:], ['TOY_MEMORY_FIT_OWN_SIZE=1', 'TOY_HOOPZ=1', 'TOY_SOCCER=1']
    elif args[:1] == ['--rally-europe']:
        args, extra = args[1:], ['TOY_MEMORY_FIT_OWN_SIZE=1', 'TOY_MK_GOLD=1', 'TOY_MK_CHANNELS=1', 'TOY_B2_ARENA=1', 'TOY_RALLY_LOCK=1',
                                 'TOY_RALLY_EUROPE=1']
    elif args[:1] == ['--deep-fighter']:
        args, extra = args[1:], ['TOY_DISC_HEADER=1', 'TOY_DEEP_FIGHTER=1']
    elif args[:1] == ['--fisheyes']:
        args, extra = args[1:], ['TOY_FISHEYES=1']
    elif args[:1] == ['--quake3']:
        args, extra = args[1:], ['TOY_QUAKE3=1']
    elif args[:1] in (['--ggx'], ['--ggs']):
        args, extra = args[1:], ['TOY_GGX=1' if args[0] == '--ggx' else 'TOY_GGX=2', 'TOY_CDDA_AICADRV=1', 'TOY_PLAY2_FAD24=1']
    work, programs = Path(args[0]).resolve(), Path(args[1])
    gui = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000',
                          *(f'build/dc/src/core/{c}.o' for c in CORE)], cwd=b1.ROOT, capture_output=True, text=True)
    kui = compile_route(work, 'kui', switches(gui, 'gui'), ['-DB1_BUILD=1'])
    stage = compile_route(work, 'stage', switches(b1.make('TOY_B1_ARENA=1', *extra), 'stage'), [])
    rows = [x.split('\t') for x in programs.read_text().splitlines() if x]
    for i, (name, path) in enumerate(rows):
        print(name)
        record = work / f'record-{i}'
        for binary, mode, who in ((kui, 'build', 'K-UI'), (kui, 'replay', 'K-UI'), (stage, 'replay', 'the stage')):
            run = subprocess.run([binary, mode, path, record], capture_output=True, text=True)
            b1.require(run.returncode == 0, f'{who} {mode} {name}: {run.stdout}{run.stderr}')
            print(f' {who}, {mode}\n{run.stdout}', end='')
    print(f'PASS round B1\'s arena route: {len(rows)} programs, each record built by K-UI and replayed by K-UI\'s and by '
          'the stage\'s own code')


if __name__ == '__main__':
    main()
