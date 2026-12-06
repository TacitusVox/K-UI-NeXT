# Option B study: stage function addresses that stage code hands on as values (stores to memory,
# passes as an argument or copies), rather than calling at once. Only such a function (or one in a
# data table) can later run through a pointer that late code loads from memory.
# usage: python3 -I handed.py STAGE.nm STAGE.dis FUNCTIONS (a file with a late2.py "functions reached:" line)
import sys, re, io, contextlib, collections
nm, dis, late = sys.argv[1], sys.argv[2], sys.argv[3]
names = [l.split()[3] for l in open(nm) if len(l.split()) == 4 and l.split()[2] in 'tT' and int(l.split()[1], 16)]
import os
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'late2.py')).read()
g = {'__name__': 'x'}
sys.argv = ['late2.py', nm, dis] + names
with contextlib.redirect_stdout(io.StringIO()):
    exec(compile(src, 'late2.py', 'exec'), g)
insn, reached, func_at, pcrel, norm, text_lo, text_hi = g['insn'], g['reached_insn'], g['func_at'], g['pcrel'], g['norm'], g['text_lo'], g['text_hi']
late_funcs = set()
for line in open(late):
    if line.startswith('functions reached:'):
        late_funcs = set(line.split(':', 1)[1].split())
def dest(ops):
    return ops.split(',')[-1].strip() if ',' in ops else None
def srcreg(ops):
    return ops.split(',')[0].strip() if ',' in ops else None
uses = collections.defaultdict(set)
for b in sorted(reached):
    r = pcrel(b)
    if not r or r[0] != 'mov.l':
        continue
    n = norm(r[2])
    if not n or not (text_lo <= n < text_hi):
        continue
    f = func_at(n)
    if not f or f[0] != n:
        continue
    reg = dest(insn[b][1])
    site = func_at(b)[2] if func_at(b) else '%08x' % b
    c = b + 2
    for _ in range(40):
        if c not in reached:
            break
        m, o, cm = insn[c]
        if m in ('jsr', 'jmp') and o.strip() == '@' + reg:
            uses[f[2]].add('call in ' + site)
            break
        if srcreg(o) == reg and m in ('mov.l', 'mov', 'mov.w', 'mov.b'):
            uses[f[2]].add('%s %s in %s' % (m, o, site))
            if m == 'mov' and dest(o) in ('r4', 'r5', 'r6', 'r7'):
                pass
        if dest(o) == reg and not (srcreg(o) == reg):
            break
        if m in ('rts', 'bra', 'jmp', 'braf'):
            break
        c += 2
handed = {f: u for f, u in uses.items() if any(not x.startswith('call') for x in u)}
print('stage functions whose address stage code hands on as a value: %d' % len(handed))
for f in sorted(handed):
    tag = 'LATE' if f in late_funcs else 'early-only'
    print('  %-48s %-10s %s' % (f, tag, '; '.join(sorted(x for x in handed[f] if not x.startswith('call')))[:220]))
