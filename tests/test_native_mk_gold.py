#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-mk-gold-study.md: the reader for Mortal Kombat Gold (US, V1.006 and V1.001).

usage: test_native_mk_gold.py [--build DIR]

- make -n of the B1 reader's recipe with and without TOY_MK_GOLD=1: every compile and link line is the same but
  for -DKUI_NATIVE_MK_GOLD=1, which each object linked into the stage has and nothing else has; the switch is
  recorded, takes 0 or 1 and needs the B1 table and the memory-fit rows with their own size;
- the same with and without TOY_MK_CHANNELS=1 (-DKUI_NATIVE_MK_CHANNELS=1), which needs TOY_MK_GOLD=1;
- the same with and without TOY_MK_EUROPE=1 (-DKUI_NATIVE_MK_EUROPE=1), the European disc's rows, which needs both;
- the three places: 0x47000 bytes each, clear of their own program and below the start-up window at 8CE00000;
- each place has its program's memory-fit row, by the same size, and no other program has one of these.
With --build (a TOY_MK_GOLD=1 build): the stage holds the two rows, the resident parts none.
tests/test_stage_memory_fit.py --mk-gold checks the halfwords."""
import argparse
import re
import sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena as b1  # noqa: E402

ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_MK_GOLD=1'
STAGE = 0x8CE00000
OWN = 'TOY_MEMORY_FIT_OWN_SIZE=1'


def table(name='KUI_NATIVE_MK_GOLD', count=2):
    """The rows under the switch: size, SHA-256, place, bytes."""
    text = (ROOT / 'src/core/vmu_native_heap.c').read_text()
    block = re.findall(rf'\n#if defined\({name}\) && {name}\n(.*?)\n#endif(?=\n)', text, flags=re.S)
    require(len(block) == 1, f'{len(block)} blocks of rows')
    rows = []
    for m in re.finditer(r'\{(\d+)u,\{([^}]*)\},\s*((?:UINT32_C\(0x[0-9a-f]{8}\),?\s*){6})\}', block[0]):
        words = [int(x, 16) for x in re.findall(r'0x([0-9a-f]{8})', m[3])]
        rows.append((int(m[1]), bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})\b', m[2])), words[4], words[5]))
    require(len(rows) == count and all(len(sha) == 32 for _, sha, _, _ in rows), f'{len(rows)} rows')
    return rows


def places():
    rows = table() + table('KUI_NATIVE_MK_EUROPE', 1)
    for size, _, begin, bytes_ in rows:
        require(bytes_ == 0x47000 and not begin & 0xFFF, f'{begin:08X}: {bytes_:X} bytes')
        require(0x8C010000 + size <= begin and begin + bytes_ <= STAGE, f'{begin:08X}: the program or the start-up window')
    catalog = (ROOT / 'include/kui/game_memory_fit_catalog.inc').read_text()
    sizes = [int(m[1]) for m in re.finditer(r"\{\"T-?9701[ND]\", \"V1\.00\d\", '[UE]', (\d+)u, 0x[0-9a-f]{8}u,", catalog)]
    require(sizes == [r[0] for r in rows], f'the memory-fit rows are for {sizes}')
    print('PASS the three places: clear of their programs and of the start-up window; each program has its own row')


def switch(base, name, flag):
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
    print(f'PASS {name}: {len(switched)} stage objects with the switch, all that the stage links; every other line '
          'unchanged')


def recipe():
    switch(('TOY_B1_ARENA=1', OWN), 'TOY_MK_GOLD=1', FLAG)
    switch(('TOY_B1_ARENA=1', OWN, 'TOY_MK_GOLD=1'), 'TOY_MK_CHANNELS=1', '-DKUI_NATIVE_MK_CHANNELS=1')
    switch(('TOY_B1_ARENA=1', OWN, 'TOY_MK_GOLD=1', 'TOY_MK_CHANNELS=1'), 'TOY_MK_EUROPE=1', '-DKUI_NATIVE_MK_EUROPE=1')
    needs = 'TOY_MK_GOLD is built on the B1 reader'
    for extra, text in ((('TOY_B1_ARENA=1', OWN, 'TOY_MK_GOLD=2'), 'TOY_MK_GOLD must be 0 or 1'),
                        ((OWN, 'TOY_MK_GOLD=1'), needs), (('TOY_B1_ARENA=1', 'TOY_MK_GOLD=1'), needs),
                        (('TOY_B1_ARENA=1', 'TOY_MK_GOLD=1', 'TOY_MEMORY_FIT=0'), needs),
                        (('TOY_B1_ARENA=1', OWN, 'TOY_MK_GOLD=1', 'TOY_MK_CHANNELS=2'), 'TOY_MK_CHANNELS must be 0 or 1'),
                        (('TOY_B1_ARENA=1', OWN, 'TOY_MK_CHANNELS=1'), 'TOY_MK_CHANNELS needs TOY_MK_GOLD=1')):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value and a reader without the B1 table, the rows or their own size')


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_MK_GOLD=1'} <= set((build / 'toy-suite-config').read_text().split()),
            'not a TOY_MK_GOLD=1 build')
    rows = table()
    stage = (build / 'stage.elf').read_bytes()
    require(all(stage.count(sha) == 1 for _, sha, _, _ in rows), 'the linked stage lacks a row')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        require(not any(sha[:8] in (build / name).read_bytes() for _, sha, _, _ in rows), f'{name} has a row')
    print('PASS the linked stage has the two rows; the resident parts have none')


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
