#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 103: two builds' object files, section by section.

usage: compare_objects.py A.o B.o --tools DIR

For each loaded section (code, constants, data) of two unlinked objects:
its bytes and its relocations (place, kind, symbol, addend). Unlinked code
holds no final address, so equal bytes and equal relocations are the same
code. Debug sections are not compared. Prints the sections that differ, with
the differing instructions of each.
"""
import argparse
import subprocess
import sys


def run(tools, tool, *args):
    return subprocess.run([tools + '/sh-elf-' + tool, *args], check=True, capture_output=True, text=True).stdout


def sections(tools, path):
    out = {}
    for line in run(tools, 'readelf', '-SW', path).splitlines():
        line = line.strip()
        if not line.startswith('['):
            continue
        parts = line[line.index(']') + 1:].split()
        if len(parts) < 7 or parts[1] not in ('PROGBITS', 'NOBITS'):
            continue
        name, kind, flags = parts[0], parts[1], parts[6] if len(parts) > 6 else ''
        if 'A' not in flags:
            continue
        out[name] = dict(kind=kind, size=int(parts[4], 16), flags=flags)
    return out


def contents(tools, path, name, kind):
    if kind == 'NOBITS':
        return ''
    text = run(tools, 'objdump', '-s', '-j', name, path)
    return '\n'.join(line.split('  ')[0] for line in text.splitlines() if line.startswith(' '))


def relocations(tools, path):
    out, current = {}, None
    for line in run(tools, 'readelf', '-rW', path).splitlines():
        if line.startswith('Relocation section'):
            current = line.split("'")[1]
            current = current[5:] if current.startswith('.rela') else current[4:]
            out[current] = []
        elif current and line[:1] in '0123456789abcdef' and len(line.split()) >= 5:
            p = line.split()
            out[current].append((p[0], p[2], ' '.join(p[4:])))
    return out


def disassembly(tools, path, name):
    text = run(tools, 'objdump', '-dr', '-j', name, path)
    return [line.split('\t', 1)[1].strip() if '\t' in line else line.strip()
            for line in text.splitlines() if line.startswith(' ') or line.startswith('\t')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('a')
    parser.add_argument('b')
    parser.add_argument('--tools', required=True)
    args = parser.parse_args()
    sa, sb = sections(args.tools, args.a), sections(args.tools, args.b)
    ra, rb = relocations(args.tools, args.a), relocations(args.tools, args.b)
    print('loaded sections: %d and %d' % (len(sa), len(sb)))
    for name in sorted(set(sa) - set(sb)):
        print('only in the first: %s (%d bytes)' % (name, sa[name]['size']))
    for name in sorted(set(sb) - set(sa)):
        print('only in the second: %s (%d bytes)' % (name, sb[name]['size']))
    same = 0
    for name in sorted(set(sa) & set(sb)):
        ca, cb = contents(args.tools, args.a, name, sa[name]['kind']), contents(args.tools, args.b, name, sb[name]['kind'])
        if sa[name] == sb[name] and ca == cb and ra.get(name, []) == rb.get(name, []):
            same += 1
            continue
        print('DIFFERS: %s, %d and %d bytes' % (name, sa[name]['size'], sb[name]['size']))
        if 'X' in sa[name]['flags']:
            da, db = disassembly(args.tools, args.a, name), disassembly(args.tools, args.b, name)
            import difflib
            for line in difflib.unified_diff(da, db, 'first', 'second', lineterm='', n=0):
                print('    ' + line)
    print('equal in bytes and relocations: %d sections' % same)


if __name__ == '__main__':
    sys.exit(main())
