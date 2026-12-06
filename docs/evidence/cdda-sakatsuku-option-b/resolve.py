# Option B study (docs/cdda-sakatsuku-option-b.md): for every indirect call or jump that the
# descent in late2.py could not resolve within its 48-instruction window, walk back in address
# order to the start of the function and name the last instruction that wrote the register:
#   literal F   - a PC-relative literal holding stage function F (late2.py already counts every
#                 code address a reached instruction loads as reached, so F is in the late set);
#   memory ...  - a load from memory: the target is a pointer stored earlier (reviewed by source);
#   argument/copy - mov from another register (followed one step where possible).
# usage: python3 -I resolve.py STAGE.nm STAGE.dis ROOT [ROOT...]
import sys, io, re, contextlib, os
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, 'late2.py')).read()
g = {'__name__': 'late2'}
with contextlib.redirect_stdout(io.StringIO()):
    exec(compile(src, 'late2.py', 'exec'), g)
insn, func_at, pcrel, data_hw, indirect, fname = g['insn'], g['func_at'], g['pcrel'], g['data_hw'], g['indirect'], g['fname']
reached_funcs = {func_at(a)[2] for a in g['reached_insn'] if func_at(a)}

def dest(ops):
    return ops.split(',')[-1].strip() if ',' in ops else None

def epilogue_pop(b):
    """mov.l @r15+,rN followed by rts within 12 instructions: another path's epilogue"""
    c = b + 2
    for _ in range(12):
        if c not in insn:
            return False
        if insn[c][0] == 'rts':
            return True
        if not (insn[c][0] in ('mov.l', 'lds.l', 'add', 'mov') or insn[c][0].startswith('fmov')):
            return False
        c += 2
    return False

def spill_store(a, lo, off):
    """last mov.l rY,@(off,r15) (or @r15 for off 0) before a: (address, rY)"""
    b = a - 2
    want = '@r15' if off == 0 else '@(%d,r15)' % off
    while b >= lo:
        if b in insn and b not in data_hw and insn[b][0] == 'mov.l':
            ops = insn[b][1]
            if ',' in ops and ops.split(',', 1)[1].strip() == want and re.match(r'^r\d+$', ops.split(',')[0].strip()):
                return b, ops.split(',')[0].strip()
        b -= 2
    return None

def walk(a, reg, depth=0):
    f = func_at(a)
    lo = f[0] if f else a - 0x400
    b = a - 2
    while b >= lo:
        if b in insn and b not in data_hw and insn[b][0] != '.word':
            mn, ops, com = insn[b]
            if mn == 'mov.l' and ops.startswith('@r15+,') and dest(ops) == reg and epilogue_pop(b):
                b -= 2; continue
            m = re.match(r'^@\((\d+),r15\),(r\d+)$', ops) or re.match(r'^@r15,(r\d+)$', ops)
            if mn == 'mov.l' and m and dest(ops) == reg and depth < 4:
                off = int(m.group(1)) if m.re.groups == 2 else 0
                st = spill_store(b, lo, off)
                if st:
                    return 'stack slot %d stored at %08x from %s <- %s' % (off, st[0], st[1], walk(st[0], st[1], depth + 1))
            if dest(ops) == reg and mn not in ('cmp/eq', 'cmp/hs', 'cmp/ge', 'cmp/hi', 'cmp/gt', 'tst'):
                r = pcrel(b)
                if r and r[0] == 'mov.l':
                    t = g['norm'](r[2])
                    tf = func_at(t) if t else None
                    if tf and tf[0] == t:
                        return 'literal %s (%s)' % (tf[2], 'in late set' if tf[2] in reached_funcs else 'NOT in late set')
                    return 'literal %08x' % r[2]
                if mn == 'mov' and re.match(r'^r\d+,', ops) and depth < 3:
                    return 'copy of %s at %08x <- %s' % (ops.split(',')[0], b, walk(b, ops.split(',')[0], depth + 1))
                return 'memory/other: %s %s at %08x' % (mn, ops, b)
        b -= 2
    return 'not written in this function (argument %s)' % reg

rows = []
for a, s, mn, ops, how in sorted(set(indirect)):
    reg = ops.strip().lstrip('@')
    rows.append((a, s, mn, ops, walk(a, reg)))
print('roots:', ' '.join(sys.argv[3:]))
print('unresolved indirect transfers in late2.py: %d' % len(rows))
kinds = {}
for r in rows:
    k = r[4].split()[0]
    kinds[k] = kinds.get(k, 0) + 1
print('by the last write to the register:', ', '.join('%s %d' % kv for kv in sorted(kinds.items())))
for a, s, mn, ops, res in rows:
    print('  %08x %-46s %s %-5s %s' % (a, s, mn, ops, res))
