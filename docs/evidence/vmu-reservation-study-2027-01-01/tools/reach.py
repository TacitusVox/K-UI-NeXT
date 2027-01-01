# SPDX-License-Identifier: GPL-3.0-only
"""Split a linked worker's code into what its run-time entries can reach and
what only the one-time arming entry reaches, from the object files'
relocations (virtual VMU reservation study, 1 January 2027).
Usage: reach.py MAP_JSON BUILD_DIR COLD_ROOT[,COLD_ROOT...] [--list]"""
import sys, os, json, subprocess, re, collections
mapjson, build, cold = sys.argv[1], sys.argv[2], sys.argv[3].split(',')
rows = json.load(open(mapjson))
objs = sorted({r['object'] for r in rows if r['object'].endswith('.o')})
paths = {}
for root, _, files in os.walk(build):
    for f in files:
        if f in objs and f not in paths: paths[f] = os.path.join(root, f)
size = {}      # (obj, section) -> bytes in the link
for r in rows:
    if r['object'] != '*fill*': size[(r['object'], r['in'])] = size.get((r['object'], r['in']), 0) + r['size']
defs = {}      # symbol -> (obj, section)
secs_of = collections.defaultdict(dict)   # obj -> index -> name
edges = collections.defaultdict(set)      # (obj, section) -> set of symbols or (obj, section)
for o in objs:
    p = paths.get(o)
    if not p: continue
    out = subprocess.run(['sh-elf-readelf', '-S', '-W', p], capture_output=True, text=True).stdout
    for m in re.finditer(r'\[\s*(\d+)\]\s+(\S+)\s+(\S+)', out):
        secs_of[o][int(m.group(1))] = m.group(2)
    out = subprocess.run(['sh-elf-readelf', '-s', '-W', p], capture_output=True, text=True).stdout
    local_secsym = {}
    for l in out.split('\n'):
        f = l.split()
        if len(f) >= 7 and f[0].rstrip(':').isdigit():
            typ, bind, ndx = f[3], f[4], f[6]
            name = f[7] if len(f) > 7 else ''
            if ndx.isdigit():
                sec = secs_of[o].get(int(ndx))
                if typ == 'SECTION': local_secsym[f[0].rstrip(':')] = sec
                elif name and sec:
                    if bind == 'LOCAL': defs[(o, name)] = (o, sec)
                    else: defs[name] = (o, sec)
    out = subprocess.run(['sh-elf-readelf', '-r', '-W', p], capture_output=True, text=True).stdout
    cur = None
    for l in out.split('\n'):
        m = re.match(r"Relocation section '\.rela(\S+)'", l)
        if m: cur = m.group(1); continue
        f = l.split()
        if cur and len(f) >= 5 and re.match(r'^[0-9a-f]{8}$', f[0]):
            sym = f[4]
            if sym.startswith('.'):    # section symbol: same object
                edges[(o, cur)].add((o, sym))
            else:
                edges[(o, cur)].add(('sym', o, sym))
def resolve(e):
    if e[0] == 'sym':
        _, o, s = e
        return defs.get((o, s)) or defs.get(s)
    return e
def reach(roots):
    seen = set(); todo = []
    for r in roots:
        d = defs.get(r)
        if d: todo.append(d)
    while todo:
        n = todo.pop()
        if n in seen: continue
        seen.add(n)
        for e in edges.get(n, ()):
            d = resolve(e)
            if d and d not in seen: todo.append(d)
    return seen
# run-time roots: everything the export table and hook stubs name, except the cold roots
hot_roots = set()
for o in objs:
    if o.endswith('_exports.o') or o.endswith('_hooks.o'):
        for (oo, sec), es in edges.items():
            if oo == o:
                for e in es:
                    if e[0] == 'sym' and e[2] not in cold: hot_roots.add(e[2])
        if o.endswith('_hooks.o'):
            for k, d in defs.items():
                if isinstance(k, str) and d[0] == o: hot_roots.add(k)
hot = reach(sorted(hot_roots)); allr = reach(sorted(hot_roots) + cold)
def total(nodes, pref):
    return sum(v for k, v in size.items() if k in nodes and k[1].startswith(pref))
linked_text = sum(v for k, v in size.items() if k[1].startswith('.text'))
linked_ro = sum(v for k, v in size.items() if k[1].startswith('.rodata'))
linked_bss = sum(v for k, v in size.items() if k[1].startswith('.bss') or k[1].startswith('.data'))
coldonly = allr - hot
print('text: linked %d, run-time reachable %d, arming only %d, unreached %d' % (linked_text, total(hot, '.text'), total(coldonly, '.text'), linked_text - total(allr, '.text')))
print('rodata: linked %d, run-time %d, arming only %d' % (linked_ro, total(hot, '.rodata'), total(coldonly, '.rodata')))
print('data+bss: linked %d, run-time %d, arming only %d' % (linked_bss, total(hot, '.bss') + total(hot, '.data'), total(coldonly, '.bss') + total(coldonly, '.data')))
if '--list' in sys.argv:
    per = collections.Counter()
    for k in coldonly:
        if k in size and k[1].startswith('.text'): per[k] = size[k]
    print('arming-only code:')
    for k, v in per.most_common(45): print('  %6d %-26s %s' % (v, k[0], k[1]))
    un = [(v, k) for k, v in size.items() if k not in allr and k[1].startswith('.text')]
    print('not reached from any root:', sorted(un, reverse=True)[:12])
if '--why' in sys.argv:
    target = defs.get(sys.argv[sys.argv.index('--why') + 1])
    prev = {}; todo = collections.deque()
    for r in sorted(hot_roots):
        d = defs.get(r)
        if d and d not in prev: prev[d] = ('ROOT', r); todo.append(d)
    while todo:
        n = todo.popleft()
        if n == target: break
        for e in edges.get(n, ()):
            d = resolve(e)
            if d and d not in prev: prev[d] = n; todo.append(d)
    n = target; path = []
    while n in prev and prev[n][0] != 'ROOT': path.append(n); n = prev[n]
    path.append(n); path.append(prev.get(n))
    print('path:', ' <- '.join(str(p) for p in path))
