#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-b2-build.md: the reader for Reel Fishing Wild (US), South Park Rally (US) and Virtual-On (J, US).

usage: test_native_b2_arena.py [--build DIR]

- make -n of the B1 reader's recipe with and without TOY_B2_ARENA=1: every compile and link line is the same but
  for -DKUI_NATIVE_B2_ARENA=1, which each object linked into the stage has and nothing else has; the switch is
  recorded, takes 0 or 1 and needs TOY_B1_ARENA=1;
- the four places: 0x47000 bytes each, clear of their own program, of the start-up window 8CE00000-8CF00000 and
  of the top of RAM from 8CFE0000.
With --build (a TOY_B2_ARENA=1 build): the stage holds the four rows, the resident parts none, and the stage's own
memory ends below 8CF00000: three of the rows' places lie above it."""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena as b1  # noqa: E402

ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_B2_ARENA=1'
STAGE, STAGE_END, TOP = 0x8CE00000, 0x8CF00000, 0x8CFE0000


def table():
    """The rows under the switch: size, SHA-256, place, bytes."""
    text = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    block = re.findall(r'\n#if defined\(KUI_NATIVE_B2_ARENA\) && KUI_NATIVE_B2_ARENA\n(.*?)\n#endif(?=\n)', text, flags=re.S)
    require(len(block) == 1, f'{len(block)} blocks of rows')
    rows = []
    for m in re.finditer(r'\{(\d+)u,\{([^}]*)\},\s*((?:UINT32_C\(0x[0-9a-f]{8}\),?\s*){6})\}', block[0]):
        words = [int(x, 16) for x in re.findall(r'0x([0-9a-f]{8})', m[3])]
        rows.append((int(m[1]), bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', m[2])), words[4], words[5]))
    require(len(rows) == 4 and all(len(sha) == 32 for _, sha, _, _ in rows), f'{len(rows)} rows')
    return rows


def places():
    for size, _, begin, bytes_ in table():
        end = begin + bytes_
        require(bytes_ == 0x47000 and not begin & 0xFFF, f'{begin:08X}: {bytes_:X} bytes')
        require(begin >= 0x8C010000 + size and end <= TOP, f'{begin:08X}: the program or the top of RAM')
        require(end <= STAGE or begin >= STAGE_END, f'{begin:08X}: the start-up window')
    print('PASS the four places: clear of their programs, of the start-up window and of the top of RAM')


def recipe():
    old, new = b1.lines(b1.make('TOY_B1_ARENA=1')), b1.lines(b1.make('TOY_B1_ARENA=1', 'TOY_B2_ARENA=1'))
    record = "printf '%s\\n' 'TOY_B2_ARENA=1' >> build/b1n/toy-suite-config.tmp"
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
    linked = {x for x in link[0].split() if x.endswith('.o')}
    switched.discard('build/b1n/stage_asm.s.original')
    require(len(link) == 1 and switched == linked, 'the switched objects are not the stage\'s')
    print(f'PASS the recipe: {len(switched)} stage objects with the switch, all that the stage links; every other '
          'line unchanged')
    for extra, text in ((('TOY_B1_ARENA=1', 'TOY_B2_ARENA=2'), 'TOY_B2_ARENA must be 0 or 1'),
                        (('TOY_B2_ARENA=1',), 'TOY_B2_ARENA adds rows to the B1 table')):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value and a reader without the B1 table')


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_B2_ARENA=1'} <= set((build / 'toy-suite-config').read_text().split()),
            'not a TOY_B2_ARENA=1 build')
    rows = table()
    stage = (build / 'stage.elf').read_bytes()
    # With TOY_RALLY_LOCK=1 South Park Rally's digest is in the lock's row as well (docs/cdda-south-park-lock.md).
    lock = 'TOY_RALLY_LOCK=1' in (build / 'toy-suite-config').read_text().split()
    require(all(stage.count(sha) == (2 if lock and size == 1182628 else 1) for size, sha, _, _ in rows),
            'the linked stage lacks a row')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        require(not any(sha[:8] in (build / name).read_bytes() for _, sha, _, _ in rows), f'{name} has a row')
    print('PASS the linked stage has the four rows; the resident parts have none')
    nm = subprocess.run([os.environ.get('KOS_NM', 'sh-elf-nm'), str(build / 'stage.elf')], check=True, capture_output=True,
                        text=True).stdout
    end = max(int(line.split()[0], 16) & 0x1FFFFFFF | 0x80000000 for line in nm.splitlines()
              if line.split()[-1] == '__retail_stage_bss_end')
    require(STAGE < end <= STAGE_END, f'the stage ends at {end:08X}')
    print(f'PASS the stage\'s memory ends at {end:08X}, below the places above the start-up window')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    args = parser.parse_args()
    places()
    recipe()
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
