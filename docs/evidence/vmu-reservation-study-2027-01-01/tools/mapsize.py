# SPDX-License-Identifier: GPL-3.0-only
"""Attribute a GNU ld link map's bytes to object files and input sections.
Usage: mapsize.py MAP [--objects] [--top N] [--section PREFIX] [--json OUT]
Reads only a link map produced by a scratch build."""
import sys, re, json, collections, os
path = sys.argv[1]
args = sys.argv[2:]
top = int(args[args.index('--top') + 1]) if '--top' in args else 40
lines = open(path, errors='replace').read().split('\n')
start = next(i for i, l in enumerate(lines) if l.startswith('Linker script and memory map'))
rows = []
out_sec = None
i = start
pat_full = re.compile(r'^ (\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$')
pat_name = re.compile(r'^ (\S+)$')
pat_cont = re.compile(r'^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$')
pat_out = re.compile(r'^(\.[A-Za-z0-9_.]+)\s*(0x[0-9a-f]+\s+0x[0-9a-f]+)?')
pat_fill = re.compile(r'^ \*fill\*\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)')
while i < len(lines):
    l = lines[i]
    m = pat_out.match(l)
    if m and not l.startswith(' '):
        out_sec = m.group(1)
    m = pat_fill.match(l)
    if m:
        rows.append((out_sec, '*fill*', int(m.group(1), 16), int(m.group(2), 16), '*fill*'))
        i += 1; continue
    m = pat_full.match(l)
    if m and not m.group(1).startswith('*'):
        rows.append((out_sec, m.group(1), int(m.group(2), 16), int(m.group(3), 16), m.group(4).strip()))
        i += 1; continue
    m = pat_name.match(l)
    if m and i + 1 < len(lines):
        m2 = pat_cont.match(lines[i + 1])
        if m2:
            rows.append((out_sec, m.group(1), int(m2.group(1), 16), int(m2.group(2), 16), m2.group(3).strip()))
            i += 2; continue
    i += 1
def short(o):
    o = o.split('(')[-1].rstrip(')') if '(' in o and o.endswith(')') else o
    return os.path.basename(o)
keep = tuple(args[args.index('--keep') + 1].split(',')) if '--keep' in args else ('.text', '.rodata', '.data', '.bss', '.stack', '.vmu_native_worker_exports', '.immutable_align', '.image_align')
rows = [r for r in rows if r[0] and r[0].startswith(keep) and r[3] > 0 and not r[0].startswith('.debug')]
tot = collections.Counter(); obj = collections.defaultdict(collections.Counter)
for sec, name, addr, size, o in rows:
    tot[sec] += size; obj[short(o)][sec] += size
print('output sections:', dict(tot), 'sum', sum(tot.values()))
secs = sorted(tot)
print('%-34s' % 'object' + ''.join('%10s' % s[:9] for s in secs) + '%10s' % 'total')
for o, c in sorted(obj.items(), key=lambda kv: -sum(kv[1].values())):
    print('%-34s' % o[:34] + ''.join('%10d' % c[s] for s in secs) + '%10d' % sum(c.values()))
if '--objects' not in args:
    pref = args[args.index('--section') + 1] if '--section' in args else None
    print('\nlargest input sections:')
    for sec, name, addr, size, o in sorted(rows, key=lambda r: -r[3])[:top]:
        if pref and not sec.startswith(pref): continue
        print('%7d  %-10s %-58s %s' % (size, sec, name[:58], short(o)))
if '--json' in args:
    json.dump([{'out': a, 'in': b, 'addr': c, 'size': d, 'object': short(e)} for a, b, c, d, e in rows], open(args[args.index('--json') + 1], 'w'))
