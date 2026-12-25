#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CD music study of SCI2 (docs/cdda-sci2-study.md): the bytes of each
executable section of a linked ELF, attributed to source files by the DWARF
line table (each address range to the file of the row that starts it). The
reader's parts are linked with LTO, so a function inlined from another file
counts under that file. Needs sh-elf-objdump and sh-elf-readelf on PATH.
usage: python3 -I attribute.py ELF [ELF...]"""
import collections
import re
import subprocess
import sys


def sections(elf):
    out = subprocess.run(['sh-elf-readelf', '-SW', elf], capture_output=True, text=True, check=True).stdout
    found = []
    for line in out.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*)', line)
        if m and 'X' in m.group(4) and int(m.group(3), 16):
            found.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
    return found


def rows(elf):
    out = subprocess.run(['sh-elf-objdump', '--dwarf=decodedline', elf], capture_output=True, text=True).stdout
    path, found = '?', []
    for line in out.splitlines():
        if line.endswith(':') and ('/' in line or line.startswith('<')):
            path = line[:-1]
            continue
        p = line.split()
        if len(p) >= 3 and p[2].startswith('0x'):
            try:
                found.append((int(p[2], 16), path))
            except ValueError:
                pass
    found.sort()
    return found


def main():
    for elf in sys.argv[1:]:
        secs, table = sections(elf), rows(elf)
        bytes_by = collections.Counter()
        for name, start, size in secs:
            end = start + size
            inside = [r for r in table if start <= r[0] < end]
            if not inside or inside[0][0] > start:
                bytes_by['(no line row)'] += (inside[0][0] if inside else end) - start
            for i, (addr, path) in enumerate(inside):
                nxt = inside[i + 1][0] if i + 1 < len(inside) else end
                bytes_by[path] += nxt - addr
        total = sum(s for _, _, s in secs)
        print('== %s: executable sections %s, %d bytes' % (elf, ', '.join('%s %d' % (n, s) for n, _, s in secs), total))
        for path, n in bytes_by.most_common():
            print('   %7d  %5.1f%%  %s' % (n, 100.0 * n / total, path))


if __name__ == '__main__':
    main()
