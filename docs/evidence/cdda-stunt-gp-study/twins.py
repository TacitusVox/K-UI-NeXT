# SPDX-License-Identifier: GPL-3.0-only
# twins.py EVIDENCE_DIR: which discs the owner has already heard carry the same
# SDK and sound-library code as Stunt GP, routine by routine. Each routine is
# compared as its bytes with every literal pool word left out, so only its code
# must match. Prints addresses, lengths and disc numbers only.
# usage: B2_CORPUS=CORPUS python3 -I twins.py REPO/docs/evidence
import os, struct, sys, importlib.util
EV = sys.argv[1]
def mod(name, path):
    s = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
corpus = mod('corpus', os.path.join(EV, 'cdda-b2-study-2026-12-05', 'corpus.py'))
st = mod('standing', os.path.join(EV, 'cdda-per-game-triage', 'standing.py'))
rows = corpus.load(); BASE = 0x8c010000
by = {v['id'].split('-')[0]: v for v in rows.values()}
me = open(by['1252']['path'], 'rb').read()
PIECES = [
 ('heap: syMalloc init 8C0B428C', 0x8c0b428c, 0x8c0b42e6),
 ('heap: allocate 8C0B436E', 0x8c0b436e, 0x8c0b4428),
 ('heap: release 8C0B443C', 0x8c0b443c, 0x8c0b44c0),
 ('controllers: upper init 8C0B3704', 0x8c0b3704, 0x8c0b3740),
 ('controllers: wrapper 8C0BA4DC', 0x8c0ba4dc, 0x8c0ba520),
 ('controllers: submit 8C0CA16C', 0x8c0ca16c, 0x8c0ca1c0),
 ('exit pair 8C0B66F0', 0x8c0b66f0, 0x8c0b6730),
 ('disc: gdFs read 8C0B2BD6', 0x8c0b2bd6, 0x8c0b2c40),
 ('disc: play tracks 8C0B2448', 0x8c0b2448, 0x8c0b252e),
 ('disc: release/resume 8C0B27B2', 0x8c0b27b2, 0x8c0b2854),
 ('disc: position 8C0B28D2', 0x8c0b28d2, 0x8c0b299a),
 ("disc: ask for the drive's status 8C0B2378", 0x8c0b2378, 0x8c0b2408),
 ('disc: the server on the vertical sync 8C0B19A8', 0x8c0b19a8, 0x8c0b19f0),
 ('disc: command layer 8C0B8936', 0x8c0b8936, 0x8c0b8a38),
 ('disc: check status 8C0B87FA', 0x8c0b87fa, 0x8c0b88b2),
 ('sound: acDigiOpen 8C0819D6', 0x8c0819d6, 0x8c081a80),
 ('sound: play 8C081518', 0x8c081518, 0x8c0815c0),
 ('sound: install driver 8C082F3E', 0x8c082f3e, 0x8c083000),
 ('sound: CD volume 8C082750', 0x8c082750, 0x8c0827c8),
 ('sound: interrupt init 8C082A36', 0x8c082a36, 0x8c082ad0),
 ("sound: the driver's event interrupt 8C05F624", 0x8c05f624, 0x8c05f7ca),
 ("sound: its DMA suspend and resume 8C083C38", 0x8c083c38, 0x8c083cb4),
]
def runs(a, b):
    # maximal runs of halfwords in [a,b) that are not literal words named by a load in the span
    lit = set()
    for p in range(a - 0x420, b, 2):
        w = struct.unpack_from('<H', me, p - BASE)[0]
        if w >> 12 == 0xd:
            t = ((p + 4) & ~3) + 4 * (w & 255); lit.update((t, t + 2))
        elif w >> 12 == 0x9:
            lit.add(p + 4 + 2 * (w & 255))
        elif w >> 8 == 0xc7:
            lit.add(((p + 4) & ~3) + 4 * (w & 255))
    out = []; cur = None
    for p in range(a, b, 2):
        if p in lit:
            if cur: out.append((cur, p)); cur = None
        elif cur is None: cur = p
    if cur: out.append((cur, b))
    return [r for r in out if r[1] - r[0] >= 16]
def pat(a, b):
    return me[a - BASE:b - BASE]
progs = {}
for i in sorted(st.HEARD | st.EVIDENCE):
    r = by.get(i)
    if r:
        try: progs[i] = open(r['path'], 'rb').read()
        except OSError: pass
print('programs read: %d (discs the owner has heard with CD music, or copies of them)' % len(progs))
for name, a, b in PIECES:
    rs = runs(a, b); hits = []
    for i, d in progs.items():
        pos = d.find(pat(*rs[0])) if rs else -1
        ok = False
        while pos >= 0:
            if all(d[pos + (x - rs[0][0]):pos + (y - rs[0][0])] == pat(x, y) for x, y in rs): ok = True; break
            pos = d.find(pat(*rs[0]), pos + 2)
        if ok: hits.append(i)
    print('%-46s %3d bytes compared: %2d discs %s' % (name, sum(y - x for x, y in rs), len(hits), ' '.join(hits)))
