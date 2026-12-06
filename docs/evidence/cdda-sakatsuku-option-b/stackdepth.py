# Option B study: the deepest stage stack the installer path can use, from GCC's -fstack-usage
# frames (all 'static' in this build) over the descent's call graph; prologue scan for asm/libgcc.
# Over-approximation: every code address a function loads as a literal counts as a call from it.
# usage: python3 -I stackdepth.py STAGE.nm STAGE.dis STAGE-SU ROOT...
import sys, re, io, contextlib, collections, functools
nm, dis, sufile, roots = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
import os
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'late2.py')).read()
g = {'__name__': 'x'}
sys.argv = ['late2.py', nm, dis] + roots
with contextlib.redirect_stdout(io.StringIO()):
    exec(compile(src, 'late2.py', 'exec'), g)
insn, reached, func_at, pcrel, norm, text_lo, text_hi, reg_value = (g[k] for k in
    ('insn', 'reached_insn', 'func_at', 'pcrel', 'norm', 'text_lo', 'text_hi', 'reg_value'))
def key(n):
    n = n.lstrip('_')
    return re.sub(r'\.\d+', '', n)
su = {}
for line in open(sufile):
    p = line.rstrip('\n').split('\t')
    if len(p) >= 2:
        su.setdefault(key(p[0]), []).append(int(p[1]))
edges = collections.defaultdict(set)
for a in reached:
    f = func_at(a)
    if not f:
        continue
    mn, ops, com = insn[a]
    tgt = None
    if mn == 'bsr':
        tgt = int(ops.split()[0], 16)
    elif mn in ('jsr', 'jmp'):
        v, how = reg_value(a, ops.strip().lstrip('@'))
        tgt = v
    elif mn in ('bsrf', 'braf'):
        v, how = reg_value(a, ops.strip())
        if v is not None:
            tgt = (a + 4 + v) & 0xffffffff
    elif mn in ('bra', 'bt', 'bf', 'bt.s', 'bf.s'):
        tgt = int(ops.split()[0], 16)
    r = pcrel(a)
    lits = [r[2]] if r and r[0] == 'mov.l' else []
    for t in ([tgt] if tgt is not None else []) + lits:
        n = norm(t)
        if n and text_lo <= n < text_hi:
            h = func_at(n)
            if h and h[2] != f[2] and (h[0] == n or mn in ('bra', 'bt', 'bf', 'bt.s', 'bf.s', 'braf', 'jmp')):
                edges[f[2]].add(h[2])
def prologue(fn):
    f = [x for x in g['funcs'] if x[2] == fn][0]
    total, a = 0, f[0]
    while a < f[1] and a < f[0] + 80:
        mn, ops, com = insn.get(a, ('', '', None))
        if re.match(r'^(mov\.l|sts\.l|fmov\.s|stc\.l)$', mn) and ops.endswith('@-r15'):
            total += 4
        elif mn == 'fmov' and ops.endswith('@-r15'):
            total += 8
        elif mn == 'add' and ops.endswith(',r15'):
            m = re.match(r'#(-?\d+),r15', ops)
            if m and int(m.group(1)) < 0:
                total -= int(m.group(1))
        elif mn == 'sub' and ops.endswith(',r15'):
            total += 99999  # large frame: flag
        a += 2
    return total
frames, how = {}, {}
for fn in {x for e in edges.values() for x in e} | set(edges) | {func_at(a)[2] for a in reached if func_at(a)}:
    k = key(fn)
    if k in su and len(set(su[k])) == 1:
        frames[fn], how[fn] = su[k][0], 'su'
    elif k in su:
        frames[fn], how[fn] = max(su[k]), 'su-max'
    else:
        frames[fn], how[fn] = prologue(fn), 'prologue'
sys.setrecursionlimit(10000)
onstack = set()
@functools.lru_cache(None)
def depth(fn):
    if fn in onstack:
        return (0, ['CYCLE ' + fn])
    onstack.add(fn)
    best = (0, [])
    for c in edges.get(fn, ()):
        d = depth(c)
        if d[0] > best[0]:
            best = d
    onstack.discard(fn)
    return (frames.get(fn, 0) + best[0], [fn] + best[1])
for r in roots:
    d, path = depth(r)
    print('root %s: deepest chain %d bytes' % (r, d))
    for p in path:
        print('   %6d %-8s %s' % (frames.get(p, 0), how.get(p, '?'), p))
print('functions sized by prologue scan (no .su entry):')
for fn in sorted(f for f in how if how[f] == 'prologue'):
    print('   %6d %s' % (frames[fn], fn))
