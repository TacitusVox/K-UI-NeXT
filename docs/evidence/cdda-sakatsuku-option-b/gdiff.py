# Option B study (docs/cdda-sakatsuku-option-b.md): where Sakatsuku 2's program differs from
# Sakatsuku 1's, and whether any differing byte lies in an instruction, or a literal word, that
# gdescent.py reaches before the heap call on either disc. Prints addresses and counts only.
# usage: python3 -I gdiff.py PROG1 DIS1 PROG2 DIS2 STOP ROOT...
import contextlib, hashlib, io, os, sys
p1, d1, p2, d2, stop, roots = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5], sys.argv[6:]
a, b = open(p1, 'rb').read(), open(p2, 'rb').read()
print('program 1: %d bytes, sha256 %s' % (len(a), hashlib.sha256(a).hexdigest()))
print('program 2: %d bytes, sha256 %s' % (len(b), hashlib.sha256(b).hexdigest()))
diff = [0x8c010000 + i for i in range(min(len(a), len(b))) if a[i] != b[i]]
runs, s, p = [], None, None
for x in diff:
    if s is None:
        s = p = x
    elif x - p > 64:
        runs.append((s, p)); s = p = x
    else:
        p = x
if s is not None:
    runs.append((s, p))
print('differing bytes: %d, in %d runs (gaps of 64 bytes or less merged), first %08x, last %08x' % (len(diff), len(runs), diff[0], diff[-1]))
print('runs below 8C159000:', ' '.join('%08x..%08x' % (x, y + 1) for x, y in runs if x < 0x8c159000))
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gdescent.py')).read()
dset = set(diff)
for name, dis in (('1', d1), ('2', d2)):
    sys.argv = ['gdescent.py', dis, stop] + roots
    g = {'__name__': 'gdescent'}
    with contextlib.redirect_stdout(io.StringIO()):
        exec(compile(src, 'gdescent.py', 'exec'), g)
    reached, lits, insn = g['reached'], g['lits'], g['insn']
    code = set()
    for x in reached:
        code.update((x, x + 1))
    words = set()
    for v, sites in lits.items():
        for site in sites:
            la = int(insn[site][1].split(',')[0], 16)
            words.update(range(la, la + 4))
    print('disc %s: %d instructions reached before the heap call; differing bytes inside them %d, inside the literal words they load %d'
          % (name, len(reached), len(code & dset), len(words & dset)))
