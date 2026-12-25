# SPDX-License-Identifier: GPL-3.0-only
# Cleopatra Fortune study: the parts of the pd 2.02 controller driver, taken from program 156 at reviewed
# addresses with every PC-relative long literal as a hole, looked for in all programs of the corpus.
# Prints ids, counts and addresses only. usage: B2_CORPUS=... python3 -I pd202.py
import json, os, re, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
LOAD = 0x8c010000
PARTS = [  # name, first, end (in program 156)
    ('dma start', 0x8c029db8, 0x8c02a03e), ('submit window', 0x8c029f32, 0x8c029f3e),
    ('gate', 0x8c02a04c, 0x8c02a0ac), ('ready', 0x8c02a0bc, 0x8c02a0d4), ('consumer', 0x8c02a0d8, 0x8c02a176),
    ('initializer', 0x8c029834, 0x8c02998c), ('second initializer', 0x8c02998c, 0x8c029c3e),
    ('constructor', 0x8c02a5d0, 0x8c02a8f2), ('server', 0x8c01b4d4, 0x8c01b6fc),
    ('wrapper', 0x8c01b05c, 0x8c01b0c4), ('api', 0x8c01264c, 0x8c012718),
    ('v-blank handler', 0x8c01ac60, 0x8c01ad40),
    ('timer code', 0x8c014158, 0x8c014316), ('exit pair', 0x8c0137bc, 0x8c01382c),
    ('start routine to the pd call', 0x8c03b4a4, 0x8c03b4fc)]


def u16(b, a): return struct.unpack_from('<H', b, a)[0]


def holes(b, first, end):
    """Offsets (from first) of the 4-byte literals inside the range that the range or its neighbours load."""
    out = set()
    for a in range(max(0, first - 0x200), end, 2):
        op = u16(b, a)
        if op >> 12 == 0xd:
            lit = ((a + 4) & ~3) + 4 * (op & 255)
            if first <= lit < end: out.add(lit - first)
    return sorted(out)


def pattern(b, first, end):
    h = holes(b, first, end); out = b''; at = 0
    for x in h:
        out += re.escape(b[first + at:first + x]) + b'.{4}'; at = x + 4
    return re.compile(out + re.escape(b[first + at:end]), re.S), len(h)


def main():
    programs = corpus.load(); ids = sorted(programs, key=lambda i: int(i.split('-')[0]))
    base = open(programs[[i for i in ids if i.startswith('156-')][0]]['path'], 'rb').read()
    pats = [(n, *pattern(base, a - LOAD, e - LOAD), (e - a)) for n, a, e in PARTS]
    for n, p, h, size in pats: print(f'{n}: {size} bytes, {h} literal holes')
    have = 0
    for i in ids:
        b = open(programs[i]['path'], 'rb').read(); row = []; any_ = False
        for n, p, h, size in pats:
            hits = [m.start() for m in p.finditer(b) if m.start() % 2 == 0]
            any_ = any_ or bool(hits); row.append(f'{n} ' + (','.join('%08X' % (LOAD + x) for x in hits) or '-'))
        version = re.search(rb'pd Ver 2\.02 ', b) is not None
        if any_ or version: have += 1; print(i.split('-')[0], 'pd 2.02 string', 'yes' if version else 'no', '|', '; '.join(row))
    print('programs read', len(ids), 'with any part or the version string', have)


main()
