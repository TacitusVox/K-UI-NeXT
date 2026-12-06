# Option B study (docs/cdda-sakatsuku-option-b.md): for each buffer B1 moves above the live end,
# the stage functions that name it (a PC-relative literal or mova inside the buffer), whether the
# descent of steps 3 and 5 reached each of them, and every place the stage takes that function's
# address (a literal anywhere in the code, or a word of a sized data object). A function nobody
# takes the address of can run only through a direct call, which the descent follows.
# usage: python3 -I buffers.py STAGE.nm STAGE.dis STEPS35-FUNCTIONS BUFFER...
import bisect, re, struct, sys
nm_path, dis_path, fn_path, buffers = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
syms = []
for line in open(nm_path):
    p = line.split()
    if len(p) == 4:
        syms.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
by_name = {s[3]: s for s in syms}
funcs = sorted((a, a + s, n) for a, s, t, n in syms if t in 'tT' and s)
fstarts = [f[0] for f in funcs]
objs = sorted((a, a + s, n) for a, s, t, n in syms if t in 'bBdDrR' and s)
ostarts = [o[0] for o in objs]
def at(table, starts, a):
    i = bisect.bisect_right(starts, a) - 1
    return table[i] if i >= 0 and table[i][0] <= a < table[i][1] else None
norm = lambda v: (v & 0x1fffffff) | 0x80000000 if (v >> 29) in (0, 4, 5) else None
reached = set()
for line in open(fn_path):
    if line.startswith('functions reached:'):
        reached = set(line.split(':', 1)[1].split())
blob = open(dis_path[:-4] + '.bin', 'rb').read()
loads = []            # (site, value)
rx = re.compile(r'^\s*([0-9a-f]{8}):\s+(?:[0-9a-f]{2} )+\s*\t(\S+)\s*([^!]*?)\s*(?:!\s*(\S+).*)?$')
for line in open(dis_path):
    m = rx.match(line)
    if not m:
        continue
    a, mn, ops, com = int(m.group(1), 16), m.group(2), m.group(3).strip(), m.group(4)
    if mn == 'mov.l' and com and re.match(r'^[0-9a-f]{8} <', ops):
        loads.append((a, int(com, 16)))
    elif mn == 'mova':
        loads.append((a, int(ops.split()[0], 16)))
words = []            # (data object, value) for words of sized data objects inside the image
for a, e, n in objs:
    if a < 0x8ce00000 + len(blob) and by_name[n][2] in 'dDrR':
        for x in range(a, e - 3, 4):
            words.append((n, struct.unpack_from('<I', blob, x - 0x8ce00000)[0]))
for b in buffers:
    ba, bs = by_name[b][0], by_name[b][1]
    namers = sorted({at(funcs, fstarts, s)[2] for s, v in loads
                     if norm(v) is not None and ba <= norm(v) < ba + bs and at(funcs, fstarts, s)})
    print('%s %08x..%08x (%d bytes): named by %d functions' % (b, ba, ba + bs, bs, len(namers)))
    for f in namers:
        fa = by_name[f][0]
        takers = sorted({'literal in ' + at(funcs, fstarts, s)[2] for s, v in loads
                         if norm(v) == fa and at(funcs, fstarts, s)} |
                        {'word of ' + n for n, v in words if norm(v) == fa})
        print('  %-44s %-13s address taken: %s' % (f, 'REACHED' if f in reached else 'not reached',
                                                      ', '.join(takers) if takers else 'nowhere'))
