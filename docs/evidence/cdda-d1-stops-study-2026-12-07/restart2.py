#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: B2_CORPUS=... python3 -I restart2.py REPO STOPS_JSON OUT_JSON
Stop, then the system start again (Speed Devils' mode change, Shin Honkaku Hanafuda's reset path): a function F
that, in its own code, calls a function reaching the SDK's finish routine and later calls the system start or a
function that calls it (up to two levels), with no return (rts) or tail jump (jmp) between the two calls. A hit is boot_only when F is
the one route to the start and is itself called from one place: the program's own start-up, run once. The system start is the function holding the record's heap-initializer
call (call_at) or its root call (lay_call). A function is found by walking back from a call to the nearest
'sts.l pr,@-r15' and over the pushes before it, then back to a called entry up to 0x20 bytes before that. Addresses and counts only."""
import sys, os, json, bisect
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
repo, prev, out = sys.argv[1:4]
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus, sh
PREV = json.load(open(prev))
PATHS = {k: g['path'] for k, g in corpus.load().items()}
def calls_of(img):
    """(site, target, kind): a literal loaded then called (jsr/jmp) within 24 instructions, or a bsr."""
    loads = img.loads()
    out = []
    for lit, users in loads.items():
        if not img.inside(lit, 4): continue
        v = img.w(lit)
        if v >> 29 not in (0, 4, 5) or not img.inside(v): continue
        t = img.base + sh.phys(v) - sh.phys(img.base)
        for pc, rn in users:
            a = pc + 2
            for _ in range(24):
                if not img.inside(a): break
                op = img.h(a)
                if op in (0x400b | rn << 8, 0x402b | rn << 8):
                    out.append((a, t, 'jsr' if op & 0xf0 == 0 else 'jmp')); break
                if sh.control(op) or sh.writes(op, rn): break
                a += 2
    for t, users in img.branches().items():
        for pc, k in users:
            if k == 'bsr' and img.inside(t): out.append((pc, t, 'bsr'))
    return out
def heads(img):
    prs = [img.base + 2 * i for i, op in enumerate(img.hw) if op == 0x4f22]
    cache = {}
    def head(a, limit=0x2000):
        j = bisect.bisect_left(prs, a) - 1
        if j < 0 or a - prs[j] > limit: return None
        p = prs[j]
        if p in cache: return cache[p]
        q = p
        while q - 2 >= img.base:
            op = img.h(q - 2)
            if (op & 0xff0f) == 0x2f06 or (op & 0xff0f) == 0xff0b: q -= 2
            else: break
        cache[p] = q
        return q
    return head
def one(k):
    p = PREV[k]; a = p['addr']
    if not a.get('extent') or not p.get('finish') or not (a.get('call_at') or a.get('lay_call')): return k, None
    img = sh.Image(PATHS[k], a['extent'])
    raw = heads(img)
    calls = calls_of(img)
    targets = sorted({t for _, t, _ in calls})
    def head(x):
        """The function holding x: its frame head, snapped back to a called entry up to 0x20 bytes before it (an
        entry may test or load before it saves PR)."""
        h = raw(x)
        if h is None: return None
        j = bisect.bisect_right(targets, h) - 1
        if j >= 0 and h - targets[j] <= 0x20 and targets[j] <= x: return targets[j]
        return h
    fn_of = {}
    by_target, by_fn = {}, {}
    for site, t, kind in calls:
        f = head(site)
        by_target.setdefault(t, []).append((site, f, kind))
        if f is not None: by_fn.setdefault(f, []).append((site, t, kind))
    # functions reaching the finish (1 = calls it), through calls assigned by head()
    reach = {f: 0 for f in p['finish']}
    frontier = list(p['finish'])
    while frontier:
        f = frontier.pop(0)
        d = reach[f]
        if d >= 6: continue
        for site, m, kind in by_target.get(f, []):
            if m is not None and m not in reach: reach[m] = d + 1; frontier.append(m)
    starts = {}
    for name in ('call_at', 'lay_call'):
        s = a.get(name)
        f = head(s) if s else None
        if f is not None: starts[f] = (starts.get(f, '') + ('heap' if name == 'call_at' else 'root') + ' ').strip()
    level = {f: 0 for f in starts}
    frontier = list(starts)
    while frontier:
        f = frontier.pop(0)
        if level[f] >= 2: continue
        for site, m, kind in by_target.get(f, []):
            if m is not None and m not in level: level[m] = level[f] + 1; frontier.append(m)
    hits = []
    for F in set(level) | {m for f in level for _, m, _ in by_target.get(f, []) if m is not None}:
        own = sorted(by_fn.get(F, []))
        for i, (site, t, kind) in enumerate(own):
            if t not in level or t == F: continue
            before = [(s, u) for s, u, kk in own[:i] if u in reach and u not in level and u != F and reach[u] <= 4]
            # the stop and the start in one body: no return (rts) or tail jump (jmp) between them
            before = [(s, u) for s, u in before if not any(img.h(x) == 0x000b or (img.h(x) & 0xf0ff) == 0x402b
                                                         for x in range(s + 2, site, 2))]
            if before:
                s, u = before[-1]
                # Boot or restart: another route to the start that does not pass through F (W is the start and
                # the functions between it and F's call), or F itself called from more than one place or
                # through a pointer. With neither, F is the program's one way to its start: its start-up.
                W = {x for x in level if level[x] <= level[t]}
                other = sorted({c for x in W for _, c, _ in by_target.get(x, []) if c is not None and c not in W and c != F})
                f_sites = len(by_target.get(F, []))
                f_words = len([r for r in sh.refs(img, F) if r['kind'] in ('word', 'load')])
                hits.append(dict(function=F, start_call=site, start_target=t, start_level=level[t],
                                 stop_call=s, stop_target=u, stop_depth=reach[u], other_routes=other,
                                 f_sites=f_sites, f_words=f_words,
                                 boot_only=not other and f_sites <= 1 and not f_words))
    # A start that skips its heap call on a later run (Speed Devils): a conditional branch or bra in the start,
    # before the heap call, whose target lies past it.
    guards = []
    f = head(a['call_at']) if a.get('call_at') else None
    if f is not None:
        for x in range(f, a['call_at'], 2):
            op = img.h(x)
            if op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                d = op & 0xff
                d = d - 0x100 if d & 0x80 else d
                if x + 4 + 2 * d > a['call_at']: guards.append(x)
            elif op >> 12 == 0xa:
                d = op & 0xfff
                d = d - 0x1000 if d & 0x800 else d
                if x + 4 + 2 * d > a['call_at']: guards.append(x)
    return k, dict(starts={'%08X' % f: v for f, v in starts.items()}, start_set=len(level), reach=len(reach),
                   heap_guards=['%08X' % g for g in guards],
                   start_sites={'%08X' % f: len(by_target.get(f, [])) for f in starts}, hits=hits)
if __name__ == '__main__':
    with Pool(4) as pool: rows = dict(pool.map(one, sorted(PREV)))
    json.dump(rows, open(out, 'w'), indent=0, sort_keys=True)
    print(len(rows), 'programs', sum(1 for r in rows.values() if r and r['hits']), 'with hits')
