#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The layouts by which the pack New reader knows a second program's SDK table.

src/loader/native_standalone_reader.inc, standalone_rebind() (docs/pack-new-spec.md).
Reads native programs (loaded at 8C010000) and, for every place that has the shape of the SDK's INTEVT vector, prints what the reader's rows
hold: the event word's distance and the sum of the code up to the two saved
words, pointers left out. --check compares the rows in the source with them. Programs are private inputs: only counts
and sums are printed.   usage: pack_rebind_layouts.py [--check] PROGRAM ...
"""
import argparse
import collections
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'src/loader/native_standalone_reader.inc'
LOAD, SPAN, M32 = 0x8C010000, 0xFE0000, 0xFFFFFFFF
FULL = struct.pack('<3I', 0x00090009, 0x00090009, 0x0009A00D)


def pointer(word):
    return ((word & 0x7FFFFFFF) - 0x0C010000) & M32 < SPAN


def words(data, at, count):
    return struct.unpack_from('<%dI' % count, data, at) if 0 <= at <= len(data) - 4 * count else None


def layouts(data):
    """Each place shaped as the vector: (event distance, sum, early)."""
    found = []
    at = data.find(FULL)
    while at >= 0:
        if not at & 3 and (w := words(data, at, 24)):
            found.append((at, w[19], False))
        at = data.find(FULL, at + 1)
    for at in range(0x34, len(data) - 0x400, 4):    # early: two stubs, then the common handler
        if data[at:at + 4] == b'\x09\x00\x09\x00' and data[at + 10:at + 12] == b'\x16\x2f':
            w = words(data, at, 13)
            if pointer(w[10]) and (w[10] & 0x1FFFFFFF) - ((LOAD + at) & 0x1FFFFFFF) == 0x308:
                found.append((at, w[10], True))
    result = []
    for at, event, early in found:
        distance = ((event & 0x1FFFFFFF) - ((LOAD + at) & 0x1FFFFFFF)) & M32
        if distance > 0x1000 or distance & 3:
            continue
        code = words(data, at, distance // 4 - 2)
        if code:
            result.append((distance, sum(x for x in code if not pointer(x)) & M32, early))
    return result


def rows():
    text = SOURCE.read_text()
    event, total = (re.search(r'%s\[\]=\{(.*?)\};' % name, text, re.S)[1] for name in ('rebind_event', 'rebind_sum'))
    return list(zip([int(x, 16) for x in re.findall(r'0x(\w+)u', event)],
                    [int(x, 16) for x in re.findall(r'0x(\w+)\)', total)], strict=True))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('programs', nargs='+', type=Path)
    args = parser.parse_args()
    table = set(rows())
    shapes, per_program = collections.Counter(), collections.Counter()
    for path in args.programs:
        found = layouts(path.read_bytes())
        shapes.update(found)
        per_program[sum((d, s) in table for d, s, _ in found)] += 1
    for (distance, total, early), count in shapes.most_common(24):
        print('event +%03X sum %08X %s: %d%s' % (distance, total, 'early' if early else 'full', count,
                                                 ', in the reader' if (distance, total) in table else ''))
    print('programs by vectors the reader knows:', dict(sorted(per_program.items())))
    if args.check and not per_program[1]:
        raise SystemExit('FAIL: the reader knows none of these programs')


if __name__ == '__main__':
    main()
