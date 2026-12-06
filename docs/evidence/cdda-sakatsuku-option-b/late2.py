# Option B study (docs/cdda-sakatsuku-option-b.md): which stage code can run after the game's
# original heap initializer has returned, and which stage BSS objects that code names.
#
# Recursive descent over the stage's own disassembly (objdump decodes every halfword, literal
# pools included, so a linear scan reads data as branches). From each root it follows fall-through,
# conditional and unconditional branches with their delay slots, bsr/bsrf calls, jsr/jmp through a
# register loaded from a PC-relative literal, and braf long branches (mov.w offset; braf). Halfwords
# a PC-relative load reads are data, never followed.
#
# Over-approximation, kept on purpose:
#  - every code address a reached instruction loads as a literal is treated as reached
#    (a call through a register, or a function pointer handed on);
#  - a sized data/rodata object named by reached code is scanned for code and BSS addresses.
# Not resolved here (printed for manual review): jsr/jmp through a register loaded from memory,
# and BSS reached only through a pointer stored earlier.
#
# usage: python3 -I late2.py STAGE.nm STAGE.dis ROOT [ROOT...]
import bisect, collections, os, re, struct, sys

nm_path, dis_path, roots = sys.argv[1], sys.argv[2], sys.argv[3:]
syms = []
for line in open(nm_path):
    p = line.split()
    if len(p) == 4:
        syms.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
    elif len(p) == 3:
        syms.append((int(p[0], 16), 0, p[1], p[2]))
by_name = {s[3]: s for s in syms}
bss_begin = by_name['__retail_stage_bss_begin'][0]
bss_end = by_name['__retail_stage_bss_end'][0]
text_lo, text_hi = 0x8ce00000, by_name['__retail_stage_binary_end'][0]
blob = open(dis_path[:-4] + '.bin', 'rb').read()

def norm(v):
    if (v >> 29) not in (0, 4, 5):
        return None
    return (v & 0x1fffffff) | 0x80000000

funcs = sorted((a, a + s, n) for a, s, t, n in syms if t in 'tT' and s)
fstarts = [f[0] for f in funcs]
objs = sorted((a, a + s, n) for a, s, t, n in syms if t in 'bBdDrR' and s)
ostarts = [o[0] for o in objs]

def func_at(a):
    i = bisect.bisect_right(fstarts, a) - 1
    if i >= 0 and funcs[i][0] <= a < funcs[i][1]:
        return funcs[i]
    return None

def fname(a):
    f = func_at(a)
    return '%s+0x%x' % (f[2], a - f[0]) if f else '%08x' % a

def obj_at(a):
    i = bisect.bisect_right(ostarts, a) - 1
    if i >= 0 and objs[i][0] <= a < objs[i][1]:
        return objs[i]
    return None

insn = {}
rx = re.compile(r'^\s*([0-9a-f]{8}):\s+((?:[0-9a-f]{2} )+)\s*\t(\S+)\s*([^!]*?)\s*(?:!\s*(\S+).*)?$')
for line in open(dis_path):
    m = rx.match(line)
    if m:
        insn[int(m.group(1), 16)] = (m.group(3), m.group(4).strip(), m.group(5))

def pcrel(a):
    """(kind, literal address, value) of a PC-relative load at a, else None"""
    mn, ops, com = insn.get(a, ('', '', None))
    if mn in ('mov.l', 'mov.w') and com is not None and re.match(r'^[0-9a-f]{8} <', ops):
        lit = int(ops.split()[0], 16)
        v = int(com, 16)
        if mn == 'mov.w' and v & 0x8000:
            v -= 0x10000
        return mn, lit, v & 0xffffffff
    return None

# halfwords a REACHED PC-relative load reads are data (filled during the descent)
data_hw = set()

def dest(ops):
    return ops.split(',')[-1].strip() if ',' in ops else None

def reg_value(a, reg, window=48):
    """value written to reg by the nearest preceding instruction in address order, if a literal"""
    b = a - 2
    for _ in range(window):
        if b not in insn:
            return None, 'no code'
        mn, ops, com = insn[b]
        if insn[b][0] == '.word':
            return None, 'undecodable before'
        if dest(ops) == reg or (mn in ('mova',) and reg == 'r0'):
            r = pcrel(b)
            if r:
                return r[2], 'literal'
            m = re.match(r'^#(-?\d+),', ops)
            if mn == 'mov' and m:
                return int(m.group(1)) & 0xffffffff, 'immediate'
            if mn == 'mova':
                return int(ops.split()[0], 16), 'mova'
            return None, '%s %s at %08x' % (mn, ops, b)
        b -= 2
    return None, 'window'

reached_insn = set()
reached_funcs = set()
lit_values = collections.defaultdict(set)    # value -> set of insn addresses that load it
indirect = []                                # unresolved jsr/jmp/braf/bsrf
data_reached = []                            # data halfwords the descent ran into
why = {}
todo = []
tried = set()

def add_root(a, src, kind):
    a = norm(a)
    if a is None or not (text_lo <= a < text_hi):
        return
    f = func_at(a)
    key = f[2] if f and f[0] == a else '%08x' % a
    if key not in why:
        why[key] = (src, kind)
    if a not in tried:
        tried.add(a)
        todo.append(a)

def jump(a):
    if a not in tried:
        tried.add(a)
        todo.append(a)

for r in roots:
    add_root(by_name[r][0], 'root', 'root')

DELAY = {'bra', 'bsr', 'braf', 'bsrf', 'jmp', 'jsr', 'rts', 'rte', 'bt.s', 'bf.s', 'bt/s', 'bf/s'}

def note(a):
    r = pcrel(a)
    if r:
        data_hw.add(r[1])
        if r[0] == 'mov.l':
            data_hw.add(r[1] + 2)
            lit_values[r[2]].add(a)
    mn, ops, com = insn[a]
    if mn == 'mova':
        lit_values[int(ops.split()[0], 16)].add(a)

def descend():
    while todo:
        a = todo.pop()
        f = func_at(a)
        if f and f[0] == a:
            reached_funcs.add(f[2])
        while True:
            if a in reached_insn:
                break
            if a in data_hw or a not in insn or insn[a][0] == '.word':
                data_reached.append(a)
                break
            reached_insn.add(a)
            note(a)
            mn, ops, com = insn[a]
            src = fname(a)
            if mn in DELAY:
                b = a + 2
                if b in data_hw or b not in insn or insn[b][0] == '.word':
                    data_reached.append(b)
                elif b not in reached_insn:
                    reached_insn.add(b)
                    note(b)
            if mn == 'bra':
                jump(int(ops.split()[0], 16)); break
            if mn == 'bsr':
                add_root(int(ops.split()[0], 16), src, 'bsr'); a += 4; continue
            if mn in ('bt', 'bf'):
                jump(int(ops.split()[0], 16)); a += 2; continue
            if mn in ('bt.s', 'bf.s', 'bt/s', 'bf/s'):
                jump(int(ops.split()[0], 16)); a += 4; continue
            if mn in ('rts', 'rte'):
                break
            if mn in ('jsr', 'jmp'):
                reg = ops.strip().lstrip('@')
                v, how = reg_value(a, reg)
                if v is not None:
                    add_root(v, src, mn)
                else:
                    indirect.append((a, src, mn, ops, how))
                if mn == 'jsr':
                    a += 4; continue
                break
            if mn in ('braf', 'bsrf'):
                reg = ops.strip()
                v, how = reg_value(a, reg)
                if v is not None:
                    t = (a + 4 + v) & 0xffffffff
                    if mn == 'braf':
                        jump(t); break
                    add_root(t, src, 'bsrf'); a += 4; continue
                indirect.append((a, src, mn, ops, how))
                if mn == 'bsrf':
                    a += 4; continue
                break
            a += 2

bss_refs = collections.defaultdict(set)
data_refs = collections.defaultdict(set)
odd = set()
scanned = set()
done_values = set()
while True:
    descend()
    fresh = [v for v in list(lit_values) if v not in done_values]
    if not fresh:
        # sites may have grown for values already handled; refresh the BSS attribution
        break
    for v in fresh:
        done_values.add(v)
        n = norm(v)
        if n is None:
            continue
        if bss_begin <= n < bss_end:
            continue
        if text_lo <= n < text_hi:
            f = func_at(n)
            if f and f[0] == n:
                add_root(n, fname(sorted(lit_values[v])[0]).split('+')[0], 'literal')
            else:
                o = obj_at(n)
                if o and o[2] not in scanned:
                    scanned.add(o[2])
                    for x in range(o[0], o[1] - 3, 4):
                        off = x - text_lo
                        if 0 <= off and off + 4 <= len(blob):
                            w = struct.unpack_from('<I', blob, off)[0]
                            m = norm(w)
                            if m and bss_begin <= m < bss_end:
                                oo = obj_at(m)
                                bss_refs[oo[2] if oo else '%08x' % m].add('table ' + o[2])
                            elif m and text_lo <= m < text_hi:
                                ff = func_at(m)
                                if ff and ff[0] == m:
                                    add_root(m, 'table ' + o[2], 'table')
for v, sites in lit_values.items():
    n = norm(v)
    if n is None:
        continue
    who = {fname(s).split('+')[0] for s in sites}
    if bss_begin <= n < bss_end:
        o = obj_at(n)
        if o is None:
            odd.add((n, tuple(sorted(who))))
        bss_refs[o[2] if o else '%08x' % n] |= who
    elif text_lo <= n < text_hi:
        f = func_at(n)
        if not (f and f[0] == n):
            o = obj_at(n)
            if o:
                data_refs[o[2]] |= who

size = {n: e - a for a, e, n in objs}
addr = {n: a for a, e, n in objs}
print('roots:', ' '.join(roots))
print('reached functions (entered at their symbol): %d; instructions: %d' % (len(reached_funcs), len(reached_insn)))
print('functions with any reached instruction: %d' % len({func_at(a)[2] for a in reached_insn if func_at(a)}))
print('BSS objects named by reached code: %d' % len(bss_refs))
tot = 0
for n in sorted(bss_refs, key=lambda k: addr.get(k, int(k, 16) if re.match('^[0-9a-f]{8}$', k) else 0)):
    s = size.get(n, 0); tot += s
    who = sorted(bss_refs[n])
    print('  %08x %6x %-34s %s' % (addr.get(n, 0), s, n, ', '.join(who[:5]) + (' +%d' % (len(who) - 5) if len(who) > 5 else '')))
print('total bytes: 0x%x (%d)' % (tot, tot))
early = [(a, e, n) for a, e, n in objs if bss_begin <= a < bss_end and n not in bss_refs]
print('BSS objects NOT named by reached code: %d, 0x%x bytes' % (len(early), sum(e - a for a, e, n in early)))
for a, e, n in early:
    print('  %08x %6x %s' % (a, e - a, n))
print('data/rodata objects named:', ' '.join(sorted(data_refs)))
print('literal BSS addresses outside any sized object:', ' '.join('%08x(%s)' % (n, ','.join(w)) for n, w in sorted(odd)))
print('unresolved indirect transfers: %d' % len(indirect))
for a, src, mn, ops, how in sorted(set(indirect)):
    print('  %08x %-48s %s %s  [%s]' % (a, src, mn, ops, how))
print('reached instructions that a reached load reads as data: %s' % ' '.join('%08x' % a for a in sorted(reached_insn & data_hw)))
print('descent ran into data or undecodable halfwords at: %d sites' % len(set(data_reached)))
for a in sorted(set(data_reached))[:40]:
    print('  %08x %s' % (a, fname(a)))
print('functions reached:', ' '.join(sorted({func_at(a)[2] for a in reached_insn if func_at(a)})))
for target in os.environ.get('WHY', '').split():
    chain, g = [], target
    while g in why and why[g][0] != 'root' and len(chain) < 40:
        chain.append('%s <-%s- %s' % (g, why[g][1], why[g][0])); g = why[g][0].split('+')[0]
    print('WHY', target, ':', ' | '.join(chain))
