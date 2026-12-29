#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How many bytes of a CD music reader's part in 8C004000-8C007FFF are zero already, so that the game's zero byte
changes nothing there (docs/cdda-freestyle-study.md 2.4). A reader file holds that part several times in a row. The
stretch that repeats with the part's size is looked for, and one copy is counted. Reads this repository's files only.
usage: python3 -I resident_zeros.py TREE"""
import sys
AREA, STACK = 16384, 512
READERS = (('December, rule E1 (the list was added to this recipe)', 15868, 0,
            'cdda-e1-round/retail-native-cdda-36d3b303a1cd.kui'),
           ('today, the everyday reader', 14304, STACK, 'cdda-run-fix/retail-native-cdda-1897440c59f4.kui'))
for name, size, stack, path in READERS:
    b = open(f'{sys.argv[1]}/docs/evidence/{path}', 'rb').read()
    best = at = run = 0
    for i in range(len(b) - size):
        run = run + 1 if b[i] == b[i + size] else 0
        if run > best:
            best, at = run, i + 1 - run
    assert best >= size, 'the part is not in the file twice'
    zero = b[at:at + size].count(0)
    print(f'{name}: {path.split("/")[1]}')
    print(f'  {size} bytes, {best // size + 1} copies in the file; {zero} zero already, {size - zero} not')
    print(f'  a zero at a random place of the {AREA} lands on it {100 * (size + stack) / AREA:.1f}%'
          f'{" with its stack of " + str(stack) + " bytes" if stack else ""}, and changes a byte'
          f' {100 * (size - zero) / AREA:.1f}%{f" (at most {100 * (size - zero + stack) / AREA:.1f}% with the stack)" if stack else ""}')
