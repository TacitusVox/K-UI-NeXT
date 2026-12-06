# Option B study: the game code that runs BEFORE its heap initializer call, by recursive descent
# from the calls the game makes before it (crt0 and the two callers are read by hand: README). Lists every literal the reached
# code loads that names RAM from 8CD00000 to 8D000000 (any alias), and any jsr/jmp through a
# register not tied to a literal (listed, not followed). Reads the game's disassembly in place.
# Prints addresses and the kind of each unresolved site only, never the game's bytes or operands.
# usage: python3 -I gdescent.py GAME.dis STOP_ADDRESS ROOT...
import re, sys, collections
dis, stop, roots = sys.argv[1], int(sys.argv[2], 16), [int(r, 16) for r in sys.argv[3:]]
insn = {}
rx = re.compile(r'^\s*([0-9a-f]{8}):\s+((?:[0-9a-f]{2} )+)\s*\t(\S+)\s*([^!]*?)\s*(?:!\s*(\S+).*)?$')
for line in open(dis):
    m = rx.match(line)
    if m:
        insn[int(m.group(1), 16)] = (m.group(3), m.group(4).strip(), m.group(5))
def pcrel(a):
    mn, ops, com = insn.get(a, ('', '', None))
    if mn in ('mov.l', 'mov.w') and com is not None and re.match(r'^0x[0-9a-f]{8},', ops):
        v = int(com, 16)
        if mn == 'mov.w' and v & 0x8000:
            v -= 0x10000
        return mn, int(ops.split(',')[0], 16), v & 0xffffffff
    return None
def dest(ops):
    return ops.split(',')[-1].strip() if ',' in ops else None
def target(ops):
    return int(ops.split()[0].rstrip(','), 16)
def reg_value(a, reg, window=48):
    b = a - 2
    for _ in range(window):
        if b not in insn or insn[b][0] == '.word':
            return None
        mn, ops, com = insn[b]
        if dest(ops) == reg:
            r = pcrel(b)
            if r:
                return r[2]
            return None
        b -= 2
    return None
DELAY = {'bra', 'bsr', 'braf', 'bsrf', 'jmp', 'jsr', 'rts', 'rte', 'bt.s', 'bf.s', 'bt/s', 'bf/s'}
reached, tried, todo, lits, unresolved, calls = set(), set(), [], collections.defaultdict(set), [], set()
def go(a):
    a = (a & 0x1fffffff) | 0x80000000
    if a not in tried and 0x8c010000 <= a < 0x8c2e0000:
        tried.add(a); todo.append(a)
for r in roots:
    go(r); calls.add(r)
while todo:
    a = todo.pop()
    while True:
        if a in reached or a == stop:
            break
        if a not in insn or insn[a][0] == '.word':
            unresolved.append((a, 'ran into data'))
            break
        reached.add(a)
        mn, ops, com = insn[a]
        for x in (a, a + 2) if mn in DELAY else (a,):
            r = pcrel(x)
            if r and r[0] == 'mov.l':
                lits[r[2]].add(x)
            if x != a and x in insn:
                reached.add(x)
        if mn == 'bra':
            go(target(ops)); break
        if mn == 'bsr':
            t = target(ops); calls.add(t); go(t); a += 4; continue
        if mn in ('bt', 'bf'):
            go(target(ops)); a += 2; continue
        if mn in ('bt.s', 'bf.s', 'bt/s', 'bf/s'):
            go(target(ops)); a += 4; continue
        if mn in ('rts', 'rte'):
            break
        if mn in ('jsr', 'jmp'):
            v = reg_value(a, ops.strip().lstrip('@'))
            if v is not None:
                calls.add((v & 0x1fffffff) | 0x80000000); go(v)
            else:
                unresolved.append((a, '%s through a register' % mn))
            if mn == 'jsr':
                a += 4; continue
            break
        if mn in ('braf', 'bsrf'):
            v = reg_value(a, ops.strip())
            if v is not None:
                t = (a + 4 + v) & 0xffffffff
                if mn == 'braf':
                    go(t); break
                calls.add(t); go(t); a += 4; continue
            unresolved.append((a, '%s through a register' % mn))
            if mn == 'bsrf':
                a += 4; continue
            break
        a += 2
    # code addresses loaded as literals count as reached (callbacks)
    if not todo:
        for v in list(lits):
            n = (v & 0x1fffffff) | 0x80000000
            if (v >> 29) in (4, 5) and 0x8c010000 <= n < 0x8c2e0000 and n not in tried and n in insn and insn[n][0] != '.word':
                # only if it looks like a function start (preceded by rts/nop/pool) is unknown: take all
                calls.add(n); go(n)
print('roots:', ' '.join('%08x' % r for r in roots), 'stop at %08x' % stop)
print('instructions reached: %d; call targets: %d' % (len(reached), len(calls)))
hi = sorted((v, s) for v, s in lits.items() if (v >> 29) in (0, 4, 5) and 0x0cd00000 <= (v & 0x1fffffff) < 0x0d000000)
print('literals naming 8CD00000..8D000000 (any alias): %d' % len(hi))
for v, s in hi:
    print('   %08x loaded at %s' % (v, ' '.join('%08x' % x for x in sorted(s))))
print('unresolved: %d' % len(unresolved))
for a, why in unresolved:
    print('   %08x %s' % (a, why))
