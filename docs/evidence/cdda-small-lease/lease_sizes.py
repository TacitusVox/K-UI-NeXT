#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CD music reader's lease, part by part, from one build's link maps.

Usage: python3 -I lease_sizes.py BUILD_DIR [NM]

BUILD_DIR holds native-worker.map/.elf and native-ra-aux.map/.elf (the
CD music recipe's build directory). NM is sh-elf-nm; without it the
symbol rows are left out. Only sections in the linked output count:
the maps' discarded input sections are skipped.
"""
import collections
import re
import subprocess
import sys


def linked_sizes(path):
    text = open(path, errors='replace').read()
    lines = text[text.find('Linker script and memory map'):].splitlines()
    sizes = collections.Counter()
    for i, line in enumerate(lines):
        m = re.match(r'^ \.(text|rodata|data|bss)\S*\s*(0x[0-9a-f]+)?\s*(0x[0-9a-f]+)?\s*(\S+)?', line)
        if not m:
            continue
        section, address, size, obj = m.groups()
        if address is None and i + 1 < len(lines):
            m2 = re.match(r'^\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+)', lines[i + 1])
            if m2:
                address, size, obj = m2.groups()
        if size and obj:
            name = re.sub(r'\.o\)?$', '', obj.split('/')[-1])
            sizes[(section, name)] += int(size, 16)
    return sizes


def symbols(nm, elf, kinds, least):
    out = subprocess.run([nm, '-S', '--size-sort', elf], capture_output=True, text=True, check=True).stdout
    rows = []
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in kinds and int(parts[1], 16) >= least:
            rows.append((int(parts[1], 16), parts[3]))
    return sorted(rows, reverse=True)


def main():
    build = sys.argv[1]
    nm = sys.argv[2] if len(sys.argv) > 2 else None
    for image in ('native-worker', 'native-ra-aux'):
        sizes = linked_sizes(f'{build}/{image}.map')
        print(f'== {image}')
        for section in ('text', 'rodata', 'data', 'bss'):
            rows = sorted(((n, o) for (s, o), n in sizes.items() if s == section), reverse=True)
            print(f'{section} {sum(n for n, _ in rows)}')
            for n, o in rows:
                if n >= 100:
                    print(f'  {n:6d} {o}')
        if nm:
            print('data and bss symbols of 128 bytes or more')
            for n, s in symbols(nm, f'{build}/{image}.elf', 'bBdD', 128):
                if n < 1 << 20:
                    print(f'  {n:6d} {s}')
            print('code symbols of 300 bytes or more')
            for n, s in symbols(nm, f'{build}/{image}.elf', 'tT', 300):
                print(f'  {n:6d} {s}')


if __name__ == '__main__':
    main()
