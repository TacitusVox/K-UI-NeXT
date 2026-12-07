#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: B2_CORPUS=... python3 -I starts.py REPO STOPS_JSON OUT_JSON
The system start run again: for each program, the function that holds the proven heap-initializer call (call_at)
and the one that holds the record's root call (lay_call), found by walking back to the nearest 'sts.l pr,@-r15'
and over the register pushes before it; then every route to that function (sh.refs) and the function holding each
route. A start reached from more than one place may run again in play (Speed Devils' mode change, Sengoku Turb's
movie end). Addresses and counts only."""
import sys, os, json
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
repo, prev, out = sys.argv[1:4]
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus, sh
PREV = json.load(open(prev))
PATHS = {}
def head(img, a, limit=0x2000):
    """Nearest preceding sts.l pr,@-r15 (0x4f22), then back over pushes mov.l Rm,@-r15 (0x2fm6) and
    fmov FRm,@-r15 (0xffmb)."""
    p = a - 2
    while p >= img.base and a - p <= limit:
        if img.h(p) == 0x4f22: break
        p -= 2
    else:
        return None
    if p < img.base or img.h(p) != 0x4f22: return None
    while p - 2 >= img.base:
        op = img.h(p - 2)
        if (op & 0xff0f) == 0x2f06 or (op & 0xff0f) == 0xff0b: p -= 2
        else: break
    return p
def callers(img, f):
    rows = []
    for r in sh.refs(img, f):
        if r['kind'] not in ('jsr', 'jmp', 'bsr', 'bra'): 
            rows.append(dict(kind=r['kind'], at=r.get('at'), fn=None)); continue
        rows.append(dict(kind=r['kind'], at=r['at'], fn=head(img, r['at'])))
    return rows
def one(k):
    r = PREV[k]; a = r['addr']
    if not a.get('extent'): return k, None
    img = sh.Image(PATHS[k], a['extent'])
    res = {}
    for name in ('call_at', 'lay_call'):
        s = a.get(name)
        if not s: continue
        f = head(img, s)
        if f is None: res[name] = dict(site=s, fn=None); continue
        cs = callers(img, f)
        res[name] = dict(site=s, fn=f, callers=cs,
                         sites=len([c for c in cs if c['kind'] in ('jsr', 'jmp', 'bsr', 'bra')]),
                         functions=len({c['fn'] for c in cs if c['kind'] in ('jsr', 'jmp', 'bsr', 'bra')}),
                         words=len([c for c in cs if c['kind'] in ('word', 'load')]))
    return k, res
PATHS.update({k: g['path'] for k, g in corpus.load().items()})
if __name__ == '__main__':
    with Pool(4) as p:
        res = dict(p.map(one, sorted(PREV)))
    json.dump(res, open(out, 'w'), indent=1, sort_keys=True)
