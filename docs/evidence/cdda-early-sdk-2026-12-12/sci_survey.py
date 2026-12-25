# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study, question 2: the early syInt card-interrupt table, read in the programs.

For each of the owner's 426 programs: the early interrupt family's parts as K-UI's finder
(src/core/native_sdk_sci_family.inc, early_family()) reads them, with the reviewed fingerprints read from that
file: the INTEVT stub, the EXPEVT stub before it, the common handler after it, the handler both stubs name,
and the table initializer. Where the reviewed initializer is absent, two other initializer shapes are looked
for: "loop" (syInt 1.05: one store per pass) and "unrolled" (syInt 1.02 and 1.03: three stores per pass).
Each candidate's window is hashed as the finder hashes its own, with the default handler's literal as the one
hole; its literal is decoded, and the default handler there is checked against the reviewed fingerprint with
its three event-relative words. Prints counts, addresses, opcodes and SHA-256 values only, never program bytes.

usage: python3 -I sci_survey.py GAMES_DIR OUT.json"""
import hashlib, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import LOAD, u16, u32, normalized, fingerprints, corpus

FP = fingerprints()
STUB, COMMON, DEFAULT, EVENT = 0x34, 0x14c, 0xc4, 0x2d4
STUB_HOLES, COMMON_HOLE, DEFAULT_HOLES = [0x28, 0x2c, 0x30], [0x148], [0xb8, 0xbc, 0xc0]
# The two shapes: window bytes, the literal's place in it, where its MOV.L is and which register it loads.
SHAPES = {'loop': dict(bytes=0x32, hole=0x2e, load=8, reg=14),
          'unrolled': dict(bytes=0x5a, hole=0x56, load=4, reg=0)}


def stubs(b):
    out, i = [], b.find(b'\x09\x00\x09\x00')
    while i >= 0:
        if i % 4 == 0 and i >= STUB and len(b) - i >= 2 * STUB + COMMON and u16(b, i + 0xa) == 0x2f16 \
                and normalized(b, i, STUB, STUB_HOLES) == FP['early_intevt']:
            out.append(i)
        i = b.find(b'\x09\x00\x09\x00', i + 1)
    return out


def literal_of(b, at, reg):
    op = u16(b, at)
    if op & 0xff00 != 0xd000 | reg << 8:
        return None
    return ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD


def shape_candidates(b, name):
    """Window starts whose first words are those of the shape (a cheap filter before hashing)."""
    out = []
    if name == 'loop':      # MOV.W @(disp,PC),R6 then MOV #64,R5
        i = b.find(b'\x40\xe5')
        while i >= 0:
            if i % 2 == 0 and i >= 2 and u16(b, i - 2) & 0xff00 == 0x9600:
                out.append(i - 2)
            i = b.find(b'\x40\xe5', i + 1)
    else:                   # MOV #64,R6 then MOV.W @(disp,PC),R4
        i = b.find(b'\x40\xe6')
        while i >= 0:
            if i % 2 == 0 and len(b) - i > 4 and u16(b, i + 2) & 0xff00 == 0x9400:
                out.append(i)
            i = b.find(b'\x40\xe6', i + 1)
    return out


def survey(path, ref):
    b = open(path, 'rb').read()
    row = {'stubs': 0}
    s = stubs(b)
    row['stubs'] = len(s)
    shapes = {}
    for name, sh in SHAPES.items():
        hits = []
        for at in shape_candidates(b, name):
            if len(b) - at < sh['bytes']:
                continue
            lit = literal_of(b, at + sh['load'], sh['reg'])
            if lit != at + sh['hole']:
                continue
            hits.append((at, normalized(b, at, sh['bytes'], [sh['hole']]).hex()))
        shapes[name] = hits
    if len(s) != 1:
        row['shapes'] = {k: len(v) for k, v in shapes.items()}
        return row, None
    st = s[0]
    x, c = st - STUB, st + STUB
    event = u32(b, st + 0x28)
    area = event & 0xe0000000
    row['stub'] = '%08x' % (LOAD + st)
    row['event_ok'] = event == (((LOAD + c + EVENT) & 0x1fffffff) | area)
    row['expevt'] = normalized(b, x, STUB, STUB_HOLES) == FP['early_expevt']
    if not row['expevt']:
        row['expevt_hash'] = normalized(b, x, STUB, STUB_HOLES).hex()
        if ref is not None:
            row['expevt_differs_at'] = ['+%02x: %04x here, %04x in the reference' % (o, u16(b, x + o), u16(ref, o))
                                        for o in range(0, STUB, 2) if o not in (0x28, 0x2a, 0x2c, 0x2e, 0x30, 0x32)
                                        and u16(b, x + o) != u16(ref, o)]
    row['common'] = normalized(b, c, COMMON, COMMON_HOLE) == FP['early_common'] and u32(b, c + 0x148) == event
    selected = u32(b, st + 0x30)
    common = ((LOAD + c) & 0x1fffffff) | area
    row['selected_is_common'] = selected == common and u32(b, x + 0x30) == selected
    reviewed = 0
    i = b.find(b'\x11\x95\x11\x94')
    while i >= 0:
        if i % 2 == 0 and normalized(b, i, 0x2e, [0x2a]) == FP['family_init']:
            reviewed += 1
        i = b.find(b'\x11\x95\x11\x94', i + 1)
    row['reviewed_initializers'] = reviewed
    row['shapes'] = {}
    for name, hits in shapes.items():
        out = []
        for at, hsh in hits:
            sh = SHAPES[name]
            default = u32(b, at + sh['hole'])
            d = (default & 0x1fffffff) - (LOAD & 0x1fffffff)
            ok = (default & 0xe0000000) == area and 0 <= d <= len(b) - DEFAULT and not default & 3 and \
                normalized(b, d, DEFAULT, DEFAULT_HOLES) == FP['early_default'] and \
                u32(b, d + 0xb8) == event + 4 and u32(b, d + 0xbc) == event - 8 and u32(b, d + 0xc0) == event - 4
            out.append({'at': '%08x' % (LOAD + at), 'hash': hsh, 'default': '%08x' % default, 'default_ok': ok})
        row['shapes'][name] = out
    return row, (b[x:x + STUB] if row['expevt'] else None)


if __name__ == '__main__':
    paths, meta = corpus(sys.argv[1])
    out, ref = {}, None
    order = sorted(paths)
    # The reference EXPEVT stub is the first program's whose stub matches the reviewed fingerprint; it is kept
    # in memory only, to name the halfwords where a differing stub differs.
    for k in order:
        r, stub = survey(paths[k], None)
        if stub is not None:
            ref = stub
            break
    for k in order:
        out[k], _ = survey(paths[k], ref)
    json.dump(out, open(sys.argv[2], 'w'), indent=1, sort_keys=True)
