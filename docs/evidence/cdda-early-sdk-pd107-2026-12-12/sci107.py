# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 1: the unrolled table initializer (syInt 1.02 and 1.03) and PenPen 870's EXPEVT stub.

For each of the owner's 426 programs, read in place:
  - every candidate of the proposed rule: MOV #64,R6 then MOV.W @(disp,PC),R4 at offset A; its first 0x54
    bytes hashed whole (no hole); the MOV.L at A+4 must load R0 from A+0x56, and that word is the literal
    (the default handler). The pad halfword at A+0x54 is not hashed. Every PC-relative load, MOVA and branch
    in the program that reaches the window's pool (A+0x4C to A+0x59) is listed by kind and target offset, so
    the pad's having no reader can be checked;
  - the early family's other parts as K-UI's finder (src/core/native_sdk_sci_family.inc, early_family())
    reads them: the INTEVT stub, the EXPEVT stub before it (the reviewed fingerprint, or the hash of a
    differing one with the finder's three holes and the halfwords where it differs from the reviewed stub's
    hash-equal reference, named by offset and value), the common handler, the selected handler, the reviewed
    (0x2E) and loop (0x32) initializers, and the default handler at the candidate's literal;
  - whether the proposed rule would give a program a second initializer (today's finder then refuses it).
Prints counts, addresses, offsets, opcodes and SHA-256 values only, never program bytes.

usage: python3 -I sci107.py GAMES_DIR OUT.json"""
import collections, hashlib, json, os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import LOAD, u16, u32, normalized, fingerprints, corpus

FP = fingerprints()
STUB, COMMON, DEFAULT, EVENT = 0x34, 0x14c, 0xc4, 0x2d4
STUB_HOLES, COMMON_HOLE, DEFAULT_HOLES = [0x28, 0x2c, 0x30], [0x148], [0xb8, 0xbc, 0xc0]
HASHED, PAD, LIT = 0x54, 0x54, 0x56


def stubs(b):
    out, i = [], b.find(b'\x09\x00\x09\x00')
    while i >= 0:
        if i % 4 == 0 and i >= STUB and len(b) - i >= 2 * STUB + COMMON and u16(b, i + 0xa) == 0x2f16 \
                and normalized(b, i, STUB, STUB_HOLES) == FP['early_intevt']:
            out.append(i)
        i = b.find(b'\x09\x00\x09\x00', i + 1)
    return out


def candidates(b):
    """MOV #64,R6 then MOV.W @(disp,PC),R4, with the MOV.L at +4 loading R0 from +0x56."""
    out, i = [], b.find(b'\x40\xe6')
    while i >= 0:
        if i % 2 == 0 and len(b) - i >= LIT + 4 and u16(b, i + 2) & 0xff00 == 0x9400:
            op = u16(b, i + 4)
            if op & 0xff00 == 0xd000 and ((LOAD + i + 4 + 4) & ~3) + 4 * (op & 255) - LOAD == i + LIT:
                out.append(i)
        i = b.find(b'\x40\xe6', i + 1)
    return out


def pool_readers(b, at):
    """Every instruction in the program that reaches the window's pool [at+0x4C, at+0x5A)."""
    lo, hi = at + 0x4c, at + 0x5a
    out = []
    for x in range(0, len(b) - 1, 2):
        op = u16(b, x)
        kind = target = None
        if op & 0xf000 == 0x9000:                     # MOV.W @(disp,PC),Rn
            kind, target, width = 'mov.w', x + 4 + 2 * (op & 255), 2
        elif op & 0xf000 == 0xd000:                   # MOV.L @(disp,PC),Rn
            kind, target, width = 'mov.l', ((LOAD + x + 4) & ~3) + 4 * (op & 255) - LOAD, 4
        elif op & 0xff00 == 0xc700:                   # MOVA @(disp,PC),R0
            kind, target, width = 'mova', ((LOAD + x + 4) & ~3) + 4 * (op & 255) - LOAD, 1
        elif op & 0xf000 in (0xa000, 0xb000):         # BRA, BSR
            d = (op & 0xfff) - (0x1000 if op & 0x800 else 0)
            kind, target, width = 'bra/bsr', x + 4 + 2 * d, 2
        elif op & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
            d = (op & 0xff) - (0x100 if op & 0x80 else 0)
            kind, target, width = 'bt/bf', x + 4 + 2 * d, 2
        if kind and target < hi and target + width > lo:
            out.append({'from': '+%x' % (x - at) if 0 <= x - at < 0x200 else '%08x' % (LOAD + x),
                        'kind': kind, 'target': '+%02x' % (target - at)})
    return out


def survey(path, ref_expevt):
    b = open(path, 'rb').read()
    row = {}
    cands = []
    for at in candidates(b):
        cands.append({'at': '%08x' % (LOAD + at), 'mod4': (LOAD + at) % 4,
                      'hash': hashlib.sha256(b[at:at + HASHED]).hexdigest(),
                      'pad': '%04x' % u16(b, at + PAD), 'literal': '%08x' % u32(b, at + LIT),
                      'old_hash': normalized(b, at, 0x5a, [0x56]).hex(), '_at': at})
    row['candidates'] = cands
    s = stubs(b)
    row['stubs'] = len(s)
    if len(s) != 1:
        return row, None
    st = s[0]
    x, c = st - STUB, st + STUB
    event = u32(b, st + 0x28)
    area = event & 0xe0000000
    row['stub'] = '%08x' % (LOAD + st)
    row['event_ok'] = event == (((LOAD + c + EVENT) & 0x1fffffff) | area)
    xh = normalized(b, x, STUB, STUB_HOLES)
    row['expevt'] = xh == FP['early_expevt']
    if not row['expevt']:
        row['expevt_hash'] = xh.hex()
        if ref_expevt is not None:
            row['expevt_differs_at'] = ['+%02x: %04x here, %04x in the reviewed stub' % (o, u16(b, x + o),
                                        u16(ref_expevt, o)) for o in range(0, STUB, 2)
                                        if not any(h <= o < h + 4 for h in STUB_HOLES)
                                        and u16(b, x + o) != u16(ref_expevt, o)]
    row['expevt_fields_ok'] = u32(b, x + 0x28) == event and u32(b, x + 0x2c) == 0 and u32(b, st + 0x2c) == 0 \
        and u32(b, x + 0x30) == u32(b, st + 0x30)
    row['common'] = normalized(b, c, COMMON, COMMON_HOLE) == FP['early_common'] and u32(b, c + 0x148) == event
    selected = u32(b, st + 0x30)
    row['selected_is_common'] = selected == (((LOAD + c) & 0x1fffffff) | area)
    reviewed = loop = 0
    i = b.find(b'\x11\x95\x11\x94')
    while i >= 0:
        if i % 2 == 0 and len(b) - i >= 0x2e and normalized(b, i, 0x2e, [0x2a]) == FP['family_init']:
            reviewed += 1
        i = b.find(b'\x11\x95\x11\x94', i + 1)
    i = b.find(b'\x40\xe5')
    while i >= 0:
        if i % 2 == 0 and i >= 2 and u16(b, i - 2) & 0xff00 == 0x9600 and len(b) - i >= 0x30 \
                and normalized(b, i - 2, 0x32, [0x2e]) == FP['family_init_loop']:
            loop += 1
        i = b.find(b'\x40\xe5', i + 1)
    row['reviewed_initializers'], row['loop_initializers'] = reviewed, loop
    for cd in cands:
        at = cd.pop('_at')
        default = u32(b, at + LIT)
        d = (default & 0x1fffffff) - (LOAD & 0x1fffffff)
        cd['default_ok'] = (default & 0xe0000000) == area and 0 <= d <= len(b) - DEFAULT and not default & 3 and \
            normalized(b, d, DEFAULT, DEFAULT_HOLES) == FP['early_default'] and \
            u32(b, d + 0xb8) == event + 4 and u32(b, d + 0xbc) == event - 8 and u32(b, d + 0xc0) == event - 4
        cd['pool_readers'] = pool_readers(b, at)
    return row, (b[x:x + STUB] if row['expevt'] else None)


if __name__ == '__main__':
    paths, meta = corpus(sys.argv[1])
    order = sorted(paths)
    ref = None
    for k in order:          # the first program whose EXPEVT stub has the reviewed fingerprint (kept in memory)
        r, stub = survey(paths[k], None)
        if stub is not None:
            ref = stub
            break
    out = {}
    for k in order:
        r, _ = survey(paths[k], ref)
        for cd in r['candidates']:
            cd.pop('_at', None)
        out[k] = r
    json.dump(out, open(sys.argv[2], 'w'), indent=1, sort_keys=True)
    # Summary.
    hashes = collections.Counter(cd['hash'] for r in out.values() for cd in r['candidates'])
    print('programs read:', len(out))
    print('candidate windows by hash of the first 0x54 bytes:')
    for h, n in hashes.most_common():
        ids = sorted(k for k, r in out.items() if any(cd['hash'] == h for cd in r['candidates']))
        print('  %s  %d windows in %d programs' % (h, n, len(ids)))
    print('programs with more than one candidate:', sum(len(r['candidates']) > 1 for r in out.values()))
    early = {k: r for k, r in out.items() if r['stubs'] == 1}
    print('programs with the early INTEVT stub:', len(early))
    for k, r in sorted(early.items()):
        un = len(r['candidates'])
        total = r['reviewed_initializers'] + r['loop_initializers'] + un
        print('  %-50s expevt %-5s common %-5s plain %-5s reviewed %d loop %d unrolled %d -> initializers %d%s' % (
            k, r['expevt'], r['common'], r['selected_is_common'], r['reviewed_initializers'],
            r['loop_initializers'], un, total,
            '' if not r['candidates'] else '  default_ok %s pad %s mod4 %s readers %s' % (
                r['candidates'][0]['default_ok'], r['candidates'][0]['pad'], r['candidates'][0]['mod4'],
                sorted({(p['kind'], p['target']) for p in r['candidates'][0]['pool_readers']}))))
    x = collections.Counter(r.get('expevt_hash') for r in early.values() if not r['expevt'])
    print('differing EXPEVT stubs (hash with the three holes):', dict(x))
    for k, r in sorted(early.items()):
        if not r['expevt']:
            print('  %s %s' % (k, r.get('expevt_differs_at')))
