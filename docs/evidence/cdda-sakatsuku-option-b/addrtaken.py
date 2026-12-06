# Option B study: stage functions whose address is taken (loaded as a literal by real stage code, or
# stored in a stage data/rodata object) but which the installer-path descent did not reach.
# Such a function can only run late through an indirect call; each is listed for manual review.
# usage: python3 -I addrtaken.py STAGE.nm STAGE.dis FUNCTIONS (a file with a late2.py "functions reached:" line)
import re, sys, struct, subprocess, collections
nm, dis, late = sys.argv[1], sys.argv[2], sys.argv[3]
# descend from every function symbol (the whole stage) with late2's machinery
import os
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'late2.py')).read()
names = [l.split()[3] for l in open(nm) if len(l.split()) == 4 and l.split()[2] in 'tT' and int(l.split()[1], 16)]
g = {'__name__': 'x'}
sys.argv = ['late2.py', nm, dis] + names
import io, contextlib
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    exec(compile(src, 'late2.py', 'exec'), g)
lit_values, func_at, objs, text_lo, text_hi, blob, norm = g['lit_values'], g['func_at'], g['objs'], g['text_lo'], g['text_hi'], g['blob'], g['norm']
taken = collections.defaultdict(set)
for v, sites in lit_values.items():
    n = norm(v)
    if n and text_lo <= n < text_hi:
        f = func_at(n)
        if f and f[0] == n:
            for s in sites:
                ff = func_at(s)
                taken[f[2]].add('literal in ' + (ff[2] if ff else '%08x' % s))
for a, e, name in objs:
    if text_lo <= a < text_hi:
        for x in range(a, e - 3, 4):
            off = x - text_lo
            if 0 <= off and off + 4 <= len(blob):
                w = struct.unpack_from('<I', blob, off)[0]
                n = norm(w)
                if n and text_lo <= n < text_hi:
                    f = func_at(n)
                    if f and f[0] == n:
                        taken[f[2]].add('table ' + name)
reached = set()
for line in open(late):
    if line.startswith('functions reached:'):
        reached = set(line.split(':', 1)[1].split())
print('address-taken stage functions: %d; reached by the installer descent: %d' % (len(taken), len(set(taken) & reached)))
print('address-taken, NOT reached (could only run late through an indirect call):')
for f in sorted(set(taken) - reached):
    print('  %-48s %s' % (f, ', '.join(sorted(taken[f])[:4]) + (' +%d' % (len(taken[f]) - 4) if len(taken[f]) > 4 else '')))
