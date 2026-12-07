#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: B2_CORPUS=... python3 -I reinit.py REPO STOPS_JSON OUT_JSON
The SDK routine Heisei Mahjong, Spec Ops and Marionette Handler share: call a routine, recompute the pool from a
cell (the end of the program) to 0x8D000000, then jump (a tail call) into the heap initializer. Its exact
instructions, every copy in each startup program, its callers, and whether its target is K-UI's proved heap
initializer. Addresses and counts only."""
import sys, os, json, re
repo, prev, out = sys.argv[1:4]
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus, sh
PREV = json.load(open(prev))
# from the pool load to the tail jump; '.' bytes are PC-relative displacements, checked through their literals
CORE = re.compile(rb'\x22\x65.\xd2\x39\x25.\xd3.\xd1\x32\x60\xe0\xe3\x1b\x25\x2b\x20\x39\x20\x03\x64\x08\x35\x20\x74'
                  rb'\x02\x2f\xe0\x75\x04\x7f.\xd3\x2b\x43\x26\x4f', re.S)
def lit(img, pc):
    return ((pc + 4) & ~3) + 4 * (img.h(pc) & 255)
c = corpus.load()
rows = {}
for i, g in sorted(c.items()):
    p = PREV.get(i)
    n = p['addr']['extent'] if p else os.path.getsize(g['path'])
    img = sh.Image(g['path'], n)
    hits = []
    for m in CORE.finditer(img.b):
        if m.start() % 2: continue
        core = img.base + m.start()
        # the head: sts.l pr; add #-4,r15; mov.l @(d,PC),Rn; jsr @Rn; nop   (10 bytes before the core's two loads)
        e = core - 0x0e
        ok = img.inside(e, 14) and img.h(e) == 0x4f22 and img.h(e + 2) == 0x7ffc and (img.h(e + 4) & 0xf000) == 0xd000 \
            and img.h(e + 6) == (0x400b | (img.h(e + 4) & 0x0f00)) and img.h(e + 8) == 0x0009
        cell = img.w(lit(img, core - 4)) if img.inside(core - 4) else None          # mov.l cell,r2 before the core
        vals = dict(e0=img.w(lit(img, core - 2)), m80=img.w(lit(img, core + 2)), cell2=img.w(lit(img, core + 6)),
                    d00=img.w(lit(img, core + 8)), init=img.w(lit(img, core + 0x20)))
        good = ok and vals['e0'] == 0xe0000000 and vals['m80'] == 0x80000000 and vals['d00'] == 0x0d000000 and \
            cell == vals['cell2'] and (img.h(core - 4) & 0xff00) == 0xd200 and (img.h(core - 2) & 0xff00) == 0xd300
        finish = img.w(lit(img, e + 4)) if ok else None
        finish_rts = bool(finish) and img.inside(finish, 4) and img.h(finish) == 0x000b and img.h(finish + 2) == 0x0009
        callers = [(r['kind'], r.get('at')) for r in sh.refs(img, e)] if ok else []
        cellv = img.w(cell) if cell and img.inside(cell, 4) else None
        hits.append(dict(entry=e, head=ok, exact=good, cell=cell, cell_value=cellv, init=vals['init'], finish=finish,
                         finish_is_rts=finish_rts, callers=[x for x in callers if x[0] in ('jsr', 'jmp', 'bsr', 'bra')],
                         pointers=[x for x in callers if x[0] in ('load', 'word')]))
    if hits:
        a = p['addr'] if p else {}
        rows[i] = dict(title=g['title'], region=g['region'], heap=a.get('heap'), heap_init=a.get('heap_init'),
                       pool=a.get('pool'), pool_bytes=a.get('pool_bytes'), hits=hits)
json.dump(rows, open(out, 'w'), indent=0, sort_keys=True)
print(len(rows), 'programs carry the routine')
