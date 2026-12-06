#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pool sizes and allocator families of the programs the CD music reader admits.

Usage: python3 -I pool_bands.py docs/evidence/cdda-sakatsuku-diagnosis/sweep.json

The sweep is the diagnosis's (426 programs). A program counts when its
'cdda' record is ok. Families: 1 TAIL32, 3 DIRECT32
(include/kui/vmu_native_heap.h).
"""
import collections
import json
import sys

MIB = 1 << 20


def band(size):
    if size < MIB:
        return 'under 1 MiB'
    if size < 4 * MIB:
        return '1 to 4 MiB'
    if size < 8 * MIB:
        return '4 to 8 MiB'
    return '8 MiB or more'


def main():
    sweep = json.load(open(sys.argv[1]))
    families = collections.Counter()
    bands = collections.Counter()
    listed = []
    for name, record in sweep.items():
        cdda = record.get('cdda', {})
        if not cdda.get('ok'):
            continue
        families[cdda.get('heap_family')] += 1
        bands[band(cdda['pool_bytes'])] += 1
        if cdda['pool_bytes'] < 8 * MIB:
            listed.append((cdda['pool_bytes'], name, cdda['pool'], cdda.get('heap_family'), cdda.get('small')))
    print(f'programs {len(sweep)}, admitted by the CD music reader {sum(bands.values())}')
    print('families', dict(sorted(families.items())))
    for key in ('under 1 MiB', '1 to 4 MiB', '4 to 8 MiB', '8 MiB or more'):
        print(f'{key}: {bands[key]}')
    print('pools under 8 MiB (bytes, program, begin, family, refused as small today)')
    for size, name, begin, family, small in sorted(listed):
        print(f'  {size:8d} {name} {begin:08X} {family} {"y" if small else "n"}')
    lease = 100 * 1024
    print(f'with a {lease}-byte lease the quarter rule admits pools from {4 * (lease + 32)} bytes')


if __name__ == '__main__':
    main()
