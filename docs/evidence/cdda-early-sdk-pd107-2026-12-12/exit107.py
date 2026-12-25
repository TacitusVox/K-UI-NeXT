# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 4: the exits of the pd 1.07 programs, which today's exit check does not know.

The exit pair read in PenPen TriIcelon (J, 868), syBt before 1.04: two routines that call the firmware's
system-call vector (8C0000E0) and return, where pd 1.09's early pair jumps:
  first  (18 bytes): STS.L PR,@-R15; MOV.L vector,R2; MOV.L @R2,R3; MOV #1,R4; JSR @R3; NOP; LDS.L; RTS; NOP
  second (24 bytes, 18 after the first): STS.L PR; MOV.L cleanup,R3; JSR @R3; NOP; MOV.L vector,R3;
         MOV.L @R3,R0; MOV #2,R4; JSR @R0; NOP; LDS.L; RTS; NOP
For each of the 426 programs, read in place: every place both match (the three MOV.L displacements are holes,
their registers fixed); the literals they load; the alignment of each routine; a census of every MOV.L in the
program whose literal is the system-call vector (8C0000E0) or the boot entry (8C008300), as today's exit check
counts them; the halfwords after the pair up to the pool; and every branch, BSR or image word that reaches into
the two 12-byte windows the reader would patch (bytes 2 to 11 of each routine).
Prints counts, addresses, opcodes and SHA-256 values only, never program bytes.

usage: python3 -I exit107.py GAMES_DIR OUT.json"""
import collections, hashlib, json, os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import LOAD, u16, u32, phys, corpus

FIRST = [(0, 0x4f22, 0xffff), (2, 0xd200, 0xff00), (4, 0x6322, 0xffff), (6, 0xe401, 0xffff), (8, 0x430b, 0xffff),
         (10, 0x0009, 0xffff), (12, 0x4f26, 0xffff), (14, 0x000b, 0xffff), (16, 0x0009, 0xffff)]
SECOND = [(0, 0x4f22, 0xffff), (2, 0xd300, 0xff00), (4, 0x430b, 0xffff), (6, 0x0009, 0xffff), (8, 0xd300, 0xff00),
          (10, 0x6032, 0xffff), (12, 0xe402, 0xffff), (14, 0x400b, 0xffff), (16, 0x0009, 0xffff),
          (18, 0x4f26, 0xffff), (20, 0x000b, 0xffff), (22, 0x0009, 0xffff)]
DISTANCE = 18
VECTOR, BOOT = 0x0c0000e0, 0x0c008300


def fits(b, at, words):
    return at + 2 * len(words) <= len(b) and all(u16(b, at + o) & m == v for o, v, m in words)


def literal(b, at):
    op = u16(b, at)
    lit = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
    return lit, (u32(b, lit) if 0 <= lit <= len(b) - 4 else None)


def census(b):
    """Every MOV.L @(disp,PC),Rn whose literal is the system-call vector or the boot entry."""
    out = collections.defaultdict(list)
    for at in range(0, len(b) - 1, 2):
        op = u16(b, at)
        if op & 0xf000 != 0xd000:
            continue
        lit = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
        if 0 <= lit <= len(b) - 4:
            v = u32(b, lit)
            if v >> 29 in (0, 4, 5) and phys(v) in (VECTOR, BOOT):
                out['%08x' % phys(v)].append(at)
    return out


def into(b, lo, hi):
    """Branches (BRA/BSR/BT/BF and their delayed forms) and 4-aligned image words that reach [lo, hi)."""
    hits = []
    for x in range(0, len(b) - 1, 2):
        op = u16(b, x)
        if op >> 12 in (0xa, 0xb):
            t = x + 4 + 2 * (((op & 0xfff) ^ 0x800) - 0x800)
        elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
            t = x + 4 + 2 * (((op & 0xff) ^ 0x80) - 0x80)
        else:
            t = None
        if t is not None and lo <= t < hi:
            hits.append(('branch', '%08x' % (LOAD + x), '+%x' % (t - lo + 2)))
    for x in range(0, len(b) - 3, 4):
        v = u32(b, x)
        if v >> 29 in (4, 5, 0) and lo <= phys(v) - phys(LOAD) < hi:
            hits.append(('word', '%08x' % (LOAD + x), '+%x' % (phys(v) - phys(LOAD) - lo + 2)))
    return hits


def main():
    games, out = sys.argv[1:3]
    paths, meta = corpus(games)
    rows = {}
    for k in sorted(paths):
        b = open(paths[k], 'rb').read()
        pairs = []
        i = b.find(b'\x22\x4f')
        while i >= 0:
            if i % 2 == 0 and fits(b, i, FIRST) and fits(b, i + DISTANCE, SECOND):
                pairs.append(i)
            i = b.find(b'\x22\x4f', i + 1)
        if not pairs:
            continue
        c = census(b)
        r = {'pairs': ['%08x' % (LOAD + p) for p in pairs], 'census': {v: ['%08x' % (LOAD + a) for a in ats]
                                                                         for v, ats in sorted(c.items())}}
        p = pairs[0]
        v1 = literal(b, p + 2)
        cl = literal(b, p + DISTANCE + 2)
        v2 = literal(b, p + DISTANCE + 8)
        r['first'] = '%08x' % (LOAD + p)
        r['second'] = '%08x' % (LOAD + p + DISTANCE)
        r['first_mod4'], r['second_mod4'] = (LOAD + p) % 4, (LOAD + p + DISTANCE) % 4
        r['vector_literal'] = '%08x' % (v1[1] or 0)
        r['vector_shared'] = v1[0] == v2[0] and v1[1] is not None and phys(v1[1]) == VECTOR
        r['cleanup'] = '%08x' % (cl[1] or 0)
        r['pool_after_pair'] = '+%x' % (v1[0] - p)
        r['between'] = ['%04x' % u16(b, x) for x in range(p + DISTANCE + 24, v1[0], 2)]
        r['vector_loads_only_in_pair'] = sorted(c.get('%08x' % VECTOR, [])) == sorted([p + 2, p + DISTANCE + 8])
        r['boot_loads'] = len(c.get('%08x' % BOOT, []))
        r['into_windows'] = into(b, p + 2, p + 12) + into(b, p + DISTANCE + 2, p + DISTANCE + 12)
        r['pair_sha256'] = hashlib.sha256(bytes(
            b[x] if not (x - p in (2, 3) or x - p - DISTANCE in (2, 3, 8, 9)) else 0
            for x in range(p, p + DISTANCE + 24))).hexdigest()
        rows[k] = r
    json.dump(rows, open(out, 'w'), indent=1, sort_keys=True)
    print('programs with the pd 1.07 exit pair: %d' % len(rows))
    shapes = collections.Counter((len(r['pairs']), r['first_mod4'], r['second_mod4'], r['vector_shared'],
                                  r['vector_loads_only_in_pair'], r['boot_loads'], r['pool_after_pair'],
                                  tuple(r['between']), len(r['into_windows']), r['pair_sha256'][:16])
                                 for r in rows.values())
    print('(pairs, first mod 4, second mod 4, one shared vector literal, vector loads only in the pair, boot loads, '
          'pool offset, halfwords between, reaches into a window, pair SHA-256/16 with the three holes)')
    for s, n in shapes.most_common():
        print('  %2d %s' % (n, s))
    for k, r in sorted(rows.items()):
        print('  %-52s first %s second %s cleanup %s vector loads %s into %s' % (
            k, r['first'], r['second'], r['cleanup'], r['census'].get('%08x' % VECTOR), r['into_windows']))


main()
