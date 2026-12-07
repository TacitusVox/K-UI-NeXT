#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: B2_CORPUS=... python3 -I stops.py REPO STOPS_ADDR OUT_JSON
For every startup program of the corpus (read in place): the routes into the heap initializer other than the
record's own start (the second heap start), and the controller driver's SDK finish routine, its callers, and how
many routes reach the driver's start-up again (the driver restart). Stores addresses and counts only."""
import sys, os, json, subprocess, re, bisect
from multiprocessing import Pool
repo, exe, out = sys.argv[1:4]
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus, sh
# src/loader/vmu_native_controller_shutdown.inc, controller_shutdown_source(), without its family test.
BODY = [0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x4f22,0xdd00,0x4d0b,0x0009,0xdb00,0x6903,0xde00,0xda00,0xa007,0xec01,
        0x4d0b,0x0009,0x6503,0x4b0b,0x6493,0x30a7,0x8905,0x9000,0x62e2,0x032e,0x5136,0x21c8,0x8bf2,
        0x9000,0xe400,0x62e2,0x032e,0x1346,0x63e2,0x023e,0x1245,0x63e2,0x023e,0x1244,0x63e2,0xd100,0x023e,0x9000,0x0216,
        0x9000,0x63e2,0xd100,0x023e,0x9000,0x0216,0x9000,0x63e2,0xd100,0x023e,0x4d0b,0x1211,
        0x9a00,0xa007,0x6903,0x4d0b,0x0009,0x6503,0x4b0b,0x6493,0x30a7,0x8905,0x9000,0x62e2,0x032e,0x5136,0x21c8,0x8bf2,
        0x4f26,0xe000,0x69f6,0x6af6,0x6bf6,0x6cf6,0x6df6,0x000b,0x6ef6]
LONGS = [14, 20, 24, 26, 82, 94, 106]
WORDS = [(46, 0x10f4), (58, 0x10f4), (86, 0x008c), (90, 0x10f4), (98, 0x0080), (102, 0x10f4), (114, 0x4268), (134, 0x10f4)]
def lit(img, pc, width):
    op = img.h(pc)
    return ((pc + 4) & ~3) + 4 * (op & 255) if width == 4 else pc + 4 + 2 * (op & 255)
def finish_ok(img, entry, manager):
    if not img.inside(entry, 2 * len(BODY)): return False
    for i, e in enumerate(BODY):
        v = img.h(entry + 2 * i)
        if (e & 0xf000) in (0xd000, 0x9000):
            if v & 0xff00 != e: return False
        elif v != e: return False
    timers = []
    for i, off in enumerate(LONGS):
        a = lit(img, entry + off, 4)
        if not img.inside(a, 4): return False
        v = img.w(a)
        if i < 2: timers.append(v)
        elif v != [manager, 100000, 0x6155404f, 0xc3500000, 0x0cff0000][i - 2]: return False
    for off, val in WORDS:
        a = lit(img, entry + off, 2)
        if not img.inside(a, 2) or img.h(a) != val: return False
    T, D = [0xd200, 0xe0ff, 0x6322, 0x000b, 0x3038], [0x6053, 0x000b, 0x3048]
    if not img.inside(timers[0], 10) or not img.inside(timers[1], 6): return False
    for i in range(5):
        v = img.h(timers[0] + 2 * i)
        if (i and v != T[i]) or (not i and v & 0xff00 != T[i]): return False
    for i in range(3):
        if img.h(timers[1] + 2 * i) != D[i]: return False
    a = lit(img, timers[0], 4)
    return img.inside(a, 4) and img.w(a) == 0xffd8000c
HEAD = re.compile(rb'\xe6\x2f\xd6\x2f\xc6\x2f\xb6\x2f\xa6\x2f\x96\x2f\x22\x4f.\xdd\x0b\x4d\x09\x00.\xdb\x03\x69.\xde.\xda'
                  rb'\x07\xa0\x01\xec', re.S)
CALLS = ('jsr', 'jmp', 'bsr', 'bra')
def summary(rs):
    k = {}
    for r in rs: k[r['kind']] = k.get(r['kind'], 0) + 1
    return k
def one(item):
    i, g = item
    run = subprocess.run([exe, g['path']], capture_output=True, text=True)
    if run.returncode != 0: return i, None
    a = json.loads(run.stdout)
    img = sh.Image(g['path'], a['extent'])
    row = dict(addr=a)
    ent = None
    def enclosing(x):
        nonlocal ent
        if ent is None: ent = sh.entries(img)
        j = bisect.bisect_right(ent, x) - 1
        return ent[j] if j >= 0 else None
    def callers(f):
        return [r for r in sh.refs(img, f) if r['kind'] in CALLS]
    # The second heap start: every route into the initializer but the record's (or the heap proof's) own start.
    if a['heap'] == 1:
        hs = []
        for t in sorted({a['heap_init'], a['heap_target']}):
            for r in sh.refs(img, t):
                if a.get('heap_slot') and r['literal'] == a['heap_slot'] and r['kind'] in ('jsr', 'jmp', 'load'):
                    if r['at'] == a.get('call_at') or r['kind'] != 'jsr' or not a.get('call_at'): continue
                if r['kind'] in ('bsr', 'bra') and r['at'] == a.get('call_at'): continue
                r = dict(r, target=t)
                if r['kind'] in CALLS: r['function'] = enclosing(r['at'])
                hs.append(r)
        row['heap_other'] = hs
        row['heap_other_kinds'] = summary(hs)
    # The driver: its SDK finish routine (the reader's own proof, any family) and every route to it.
    if a['driver'] == 1:
        fin = []
        e = a['consumer'] + 0xa2
        if finish_ok(img, e, a['manager']): fin.append(e)
        for m in HEAD.finditer(img.b):
            x = img.base + m.start()
            if x not in fin and m.start() % 2 == 0 and finish_ok(img, x, a['manager']): fin.append(x)
        row['finish'] = fin
        row['finish_at_consumer'] = bool(fin) and fin[0] == e
        chain, seen, frontier = [], set(), []
        for f in fin:
            for r in sh.refs(img, f):
                if r['kind'] in CALLS:
                    fn = enclosing(r['at']); r = dict(r, function=fn, depth=1, callee=f); chain.append(r)
                    if fn is not None and fn not in seen: seen.add(fn); frontier.append((fn, 1))
                else: chain.append(dict(r, depth=1, callee=f))
        while frontier:
            fn, dep = frontier.pop(0)
            if dep >= 8: continue
            for r in sh.refs(img, fn):
                rr = dict(r, depth=dep + 1, callee=fn)
                if r['kind'] in CALLS:
                    up = enclosing(r['at']); rr['function'] = up
                    if up is not None and up not in seen: seen.add(up); frontier.append((up, dep + 1))
                chain.append(rr)
        row['finish_chain'] = chain
        row['finish_calls'] = sum(1 for r in chain if r['depth'] == 1 and r['kind'] in CALLS)
        row['finish_refs'] = sum(1 for r in chain if r['depth'] == 1)
        # The driver's start-up: its init, the layout's wrapper, and the function holding the root call.
        row['init_refs'] = summary(sh.refs(img, a['drv_init']))
        if a['layout']:
            row['wrapper_refs'] = summary(sh.refs(img, a['lay_wrapper']))
            root_fn = enclosing(a['lay_call'])
            row['root_function'] = root_fn
            row['root_function_calls'] = [dict(r, function=enclosing(r['at'])) for r in callers(root_fn)] if root_fn else []
    return i, row
if __name__ == '__main__':
    c = corpus.load()
    with Pool(4) as p: rows = dict(p.map(one, sorted(c.items())))
    for i in rows:
        if rows[i] is not None:
            rows[i].update(title=c[i]['title'], region=c[i]['region'], product=c[i]['product'])
    json.dump(rows, open(out, 'w'), indent=0, sort_keys=True)
    print(len(rows), 'programs;', sum(1 for r in rows.values() if r is None), 'unread')
