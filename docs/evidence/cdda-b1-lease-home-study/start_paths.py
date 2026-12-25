#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""start_paths.py NAME=PATH@ADDRESS ...: how a program reaches the routine
that holds ADDRESS (hex; here the borrowed hardware-init call's load). Read in
place (python3 -I); prints addresses only, never program bytes.

From that routine, three levels up: each MOV.L load of a routine's address and
each BSR to it, and the routine around each such site; with any BRA that lands
on a calling site (an edge back into the start-up). Then the MOV.W loads of
the soft-reset button mask 0x0606. A routine is taken to start at the last
entry point at or below a site, an entry point being any BSR target or any
code address a PC-relative MOV.L loads (a heuristic: a routine reached only
through a table or a computed jump has no entry point of its own and is
merged into the one before it)."""
import bisect
import struct
import sys

BASE = 0x8C010000


def h16(b, a):
    return struct.unpack_from('<H', b, a - BASE)[0]


def h32(b, a):
    return struct.unpack_from('<I', b, a - BASE)[0]


def disp12(op):
    d = op & 0xFFF
    return d - 0x1000 if d & 0x800 else d


def entries(b, ops, end):
    """Where routines start, as far as callers show: every BSR target and
    every even in-image value a PC-relative MOV.L loads."""
    found = set()
    for a, op in ops:
        if op >> 12 == 0xB:
            t = a + 4 + 2 * disp12(op)
            if BASE <= t < end:
                found.add(t)
        elif op >> 12 == 0xD:
            lit = ((a + 4) & ~3) + 4 * (op & 0xFF)
            if lit + 4 <= end:
                v = h32(b, lit)
                if not v & 1 and BASE <= v < end:
                    found.add(v)
    return sorted(found)


def routine_of(points, at):
    """The routine around at: the last entry point at or below it."""
    i = bisect.bisect_right(points, at)
    return points[i - 1] if i else BASE


def sites(b, ops, end, target):
    """MOV.L loads of target's address, and BSRs to it."""
    found = []
    for a, op in ops:
        if op >> 12 == 0xD:
            lit = ((a + 4) & ~3) + 4 * (op & 0xFF)
            if lit + 4 <= end and h32(b, lit) == target:
                found.append(('load', a))
        elif op >> 12 == 0xB and a + 4 + 2 * disp12(op) == target:
            found.append(('bsr', a))
    return found


def walk(b, ops, end, points, routine, depth, indent):
    if depth == 0:
        return
    for kind, at in sites(b, ops, end, routine):
        up = routine_of(points, at)
        edges = [a for a, op in ops if op >> 12 == 0xA and a + 4 + 2 * disp12(op) == at]
        print('%s%s at %08X, in routine %08X%s' % (indent, kind, at, up,
              '; BRA onto it from ' + ' '.join('%08X' % e for e in edges) if edges else ''))
        if up != routine:
            walk(b, ops, end, points, up, depth - 1, indent + '  ')


def main():
    for arg in sys.argv[1:]:
        name, rest = arg.split('=', 1)
        path, at = rest.rsplit('@', 1)
        at = int(at, 16)
        b = open(path, 'rb').read()
        end = BASE + len(b)
        ops = [(a, h16(b, a)) for a in range(BASE, end - 1, 2)]
        points = entries(b, ops, end)
        routine = routine_of(points, at)
        print('== %s: %d bytes; the call at %08X is in routine %08X' % (name, len(b), at, routine))
        walk(b, ops, end, points, routine, 3, '  ')
        masks = [a for a, op in ops if op >> 12 == 0x9 and
                 (a + 4 + 2 * (op & 0xFF)) + 2 <= end and h16(b, a + 4 + 2 * (op & 0xFF)) == 0x0606]
        print('  MOV.W loads of the button mask 0606: %s' % (' '.join('%08X' % a for a in masks) or 'none'))


if __name__ == '__main__':
    main()
