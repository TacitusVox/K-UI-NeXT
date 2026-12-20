# SPDX-License-Identifier: GPL-3.0-only
"""Which game call paths give the stack pointer on each Standard-route page?

A recursive-descent walk from the main loop (8C806BC0) decodes only reachable
code, tracks the bytes pushed at every call site, and resolves jsr/jmp
targets from PC-relative literals held in registers. The gdFs interface stubs
(8C8C5800-8C8C5D00) jump through the interface table. A chain ends at a call
of driver+64 (the exec wrapper, which pushes PR once more before the GD
vector). Page SP = 8C00F400 - (bytes pushed at that call + 4).
Limits: calls through function pointers the walk cannot resolve (the overlay
at 8C020000, callbacks, interrupt handlers) are not followed.
usage: python3 -I -B sg2_chains.py BUNDLE"""
import collections, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sg2common as C  # noqa: E402

def s8(v): return v - 256 if v & 0x80 else v
def s12(v): return v - 4096 if v & 0x800 else v
PUSH4 = {0x4F22, 0x4F12, 0x4F02, 0x4F52, 0x4F62, 0x4F03, 0x4F13, 0x4F23, 0x4F33, 0x4F43}
POP4 = {0x4F26, 0x4F16, 0x4F06, 0x4F56, 0x4F66, 0x4F07, 0x4F17, 0x4F27, 0x4F37, 0x4F47}

def sp_effect(op):
    n = (op >> 8) & 15
    if (op & 0xF00F) == 0x2006 and n == 15: return 4
    if (op & 0xF00F) == 0x2005 and n == 15: return 2
    if (op & 0xF00F) == 0x2004 and n == 15: return 1
    if op in PUSH4 or (op & 0xFF0F) == 0xFF0B: return 4
    if (op & 0xF0FF) == 0x60F6 and n != 15: return -4
    if (op & 0xF0FF) == 0x60F5: return -2
    if (op & 0xF0FF) == 0x60F4: return -1
    if op in POP4 or (op & 0xF0FF) == 0xF0F9: return -4
    if (op & 0xFF00) == 0x7F00: return -s8(op & 0xFF)
    if op == 0x6FE3: return 'fp'
    return 0

def regs_after(img, op, at, regs):
    n = (op >> 8) & 15; m = (op >> 4) & 15
    regs = dict(regs)
    if (op & 0xF000) == 0xD000:
        a = ((at + 4) & ~3) + (op & 0xFF) * 4
        if img.base <= a < img.base + img.size - 3: regs[n] = C.word(img, a)
        else: regs.pop(n, None)
    elif (op & 0xF00F) == 0x6003:
        if m in regs: regs[n] = regs[m]
        else: regs.pop(n, None)
    elif (op & 0xF000) in (0x5000, 0x6000, 0x7000, 0x9000, 0xE000) or \
         (op & 0xF00F) in (0x0002, 0x000A, 0x000C, 0x000D, 0x000E, 0x0029, 0x2009, 0x200A, 0x200B, 0x200D, 0x200E, 0x200F) or \
         ((op & 0xF000) == 0x3000 and (op & 0xF) not in (0, 2, 3, 6, 7)) or \
         (op & 0xF0FF) in (0x4000, 0x4001, 0x4004, 0x4005, 0x4008, 0x4009, 0x4018, 0x4019, 0x4020, 0x4021, 0x4024, 0x4025, 0x4028, 0x4029):
        regs.pop(n, None)
    elif (op & 0xFF00) in (0xC400, 0xC500, 0xC600, 0xC700, 0xC900, 0xCA00, 0xCB00):
        regs.pop(0, None)
    return regs

def decode(img, entry, known):
    sites = []; seen = {}
    work = [(entry, 0, {}, None)]
    lo, hi = img.base, img.base + img.size
    def step(op, at, d, regs, fp):
        e = sp_effect(op)
        if e == 'fp': d = fp if fp is not None else d
        else: d += e
        if op == 0x6EF3: fp = d
        return d, regs_after(img, op, at, regs), fp
    while work:
        pc, d, regs, fp = work.pop()
        while lo <= pc < hi - 1 and pc not in seen:
            seen[pc] = d
            op = img.h16(pc); n = (op >> 8) & 15
            if op in (0x000B, 0x002B): break
            if (op & 0xFF00) in (0x8900, 0x8B00):
                work.append((pc + 4 + s8(op & 0xFF) * 2, d, regs, fp)); pc += 2; continue
            if (op & 0xFF00) in (0x8D00, 0x8F00):
                d, regs, fp = step(img.h16(pc + 2), pc + 2, d, regs, fp)
                work.append((pc + 4 + s8(op & 0xFF) * 2, d, regs, fp)); pc += 4; continue
            if op >> 12 == 0xA:
                t = pc + 4 + s12(op & 0xFFF) * 2
                d, regs, fp = step(img.h16(pc + 2), pc + 2, d, regs, fp)
                if t in known and t != entry: sites.append((pc, 'bra', t, d)); break
                pc = t; continue
            if op >> 12 == 0xB or (op & 0xF0FF) in (0x400B, 0x402B):
                t = pc + 4 + s12(op & 0xFFF) * 2 if op >> 12 == 0xB else regs.get(n)
                kind = 'bsr' if op >> 12 == 0xB else ('jsr' if (op & 0xF0FF) == 0x400B else 'jmp')
                d, regs, fp = step(img.h16(pc + 2), pc + 2, d, regs, fp)
                sites.append((pc, kind, t, d))
                if kind == 'jmp': break
                for k in range(8): regs.pop(k, None)
                pc += 4; continue
            if (op & 0xF0FF) == 0x0023: break
            d, regs, fp = step(op, pc, d, regs, fp)
            pc += 2
    return sites

def build(img, roots):
    fns = {}; q = collections.deque(roots); known = set(roots)
    while q:
        f = q.popleft()
        if f in fns: continue
        fns[f] = decode(img, f, known)
        for (s, k, t, d) in fns[f]:
            if t and img.base <= t < img.base + img.size and t not in known:
                known.add(t); q.append(t)
    return fns

NAMES = {
 'J': {0x8C8C5484: 'DMA read request', 0x8C8C53AC: 'PIO read request', 0x8C8C49D0: 'server',
       0x8C8C50FC: 'wait', 0x8C8C57D2: 'stop', 0x8C8C531E: 'gdFsRead', 0x8C8C51F4: 'gdFsClose',
       0x8C8C4ACC: '+88 status', 0x8C8C4B9C: '+92 play', 0x8C8C4DA0: '+100', 0x8C861A20: 'LOGO',
       0x8C85E5D8: 'logo loader', 0x8C860200: 'MODE2', 0x8C866C00: 'BOOT', 0x8C861D76: 'MODE2.sub3',
       0x8C862254: 'MODE2.sub7', 0x8C861E60: 'MODE2.sub6', 0x8C85D782: 'sound init', 0x8C866280: 'per-frame'},
 'T': {0x8C8C5384: 'DMA read request', 0x8C8C52AC: 'PIO read request', 0x8C8C48D0: 'server',
       0x8C8C4FFC: 'wait', 0x8C8C56D2: 'stop', 0x8C8C521E: 'gdFsRead', 0x8C8C50F4: 'gdFsClose',
       0x8C8C49CC: '+88 status', 0x8C8C4A9C: '+92 play', 0x8C8C4CA0: '+100', 0x8C861940: 'LOGO',
       0x8C85E538: 'logo loader', 0x8C860160: 'MODE2', 0x8C861D72: 'MODE2.sub3',
       0x8C862274: 'MODE2.sub7', 0x8C861E80: 'MODE2.sub6', 0x8C85D6E2: 'sound init?'},
}

def classify(which, path, cmd):
    """How the last exec call relates to a pending read, and whether it fits the page:
    CMD = the last GD request accepted, REJECT 0 = no request refused since."""
    nm = NAMES[which]; f = [x for (x, e) in path]
    last = nm.get(f[-1], '%08X' % f[-1])
    if last in ('+88 status', '+92 play', '+100'):
        return 'issues its own GD request first', False
    if last == 'DMA read request':
        return 'the read request\'s own exec (DMA)', cmd == 0x11
    if last == 'PIO read request':
        return 'the read request\'s own exec (PIO)', cmd == 0x10
    names = [nm.get(x, '') for x in f]
    if 'stop' in names:
        after = names[names.index('stop') + 1:]
        if 'wait' in after:
            return 'gdFsClose/stop after its abort (FN 8 cancels the pending read)', False
        if 'logo loader' in names:
            # the overlay goes to 8C020000 (32-byte aligned): gdFsRead takes its DMA request
            return 'stop before its abort, waiting on the logo overlay\'s DMA read', cmd == 0x11
        return 'stop before its abort, waiting on a pending read', True
    if 'gdFsRead' in names and 'wait' in names:
        return 'gdFsRead\'s wait on its own read', True
    return 'other', True

corpus = sys.argv[1]
pages = (('J', 0x8C00F328, 0x11), ('T', 0x8C00F340, 0x10))
for which, page_sp, cmd in pages:
    img = C.load(corpus, which)
    IF = C.iface_table(img)
    iface = [C.word(img, IF + 4 * k) for k in range(40)]
    iface = [x for x in iface if 0x8C8C0000 <= x < 0x8C8E0000]
    fns = build(img, [0x8C806BC0] + iface)
    def stub_target(f):
        for k in range(10):
            op = img.h16(f + 2 * k)
            if (op & 0xFF00) == 0x5000 and ((op >> 4) & 15) == 14: return C.word(img, IF + (op & 15) * 4)
            if (op & 0xFF00) == 0xE000 and ((op >> 8) & 15) == 0 and (img.h16(f + 2 * k + 2) & 0xF00F) == 0x000E:
                return C.word(img, IF + (op & 0xFF))
        return None
    for f in list(fns):
        if 0x8C8C5800 <= f < 0x8C8C5D00:
            t = stub_target(f)
            if t and t not in fns: fns.update({k: v for k, v in build(img, [t]).items() if k not in fns})
    D = 0x8C00F400 - page_sp
    def succ(st):
        f, e = st
        for (s, k, t, d) in fns.get(f, []):
            if t is None and k == 'jmp' and 0x8C8C5800 <= f < 0x8C8C5D00: t = stub_target(f)
            if t is None or t not in fns: continue
            yield (t, e + d)
    S0 = (0x8C806BC0, 4)  # 8C804EAC pushed PR before calling the main loop
    fw = {S0}; q = collections.deque([S0]); E = collections.defaultdict(set)
    while q:
        st = q.popleft()
        for n in succ(st):
            if n[1] > D: continue
            E[st].add(n)
            if n not in fw: fw.add(n); q.append(n)
    def is_exec(s): return any(img.h16(s - 2 * b) == 0xE040 for b in range(1, 6))
    goal = {st for st in fw for (s, k, t, d) in fns[st[0]] if k == 'jsr' and t is None and is_exec(s) and st[1] + d + 4 == D}
    R = collections.defaultdict(set)
    for x, ys in E.items():
        for y in ys: R[y].add(x)
    good = set(goal); q = collections.deque(goal)
    while q:
        st = q.popleft()
        for p in R[st]:
            if p not in good: good.add(p); q.append(p)
    out = []; stack = [(S0, [S0])]
    while stack and len(out) < 200:
        st, path = stack.pop()
        if st in goal: out.append(path)
        for n in sorted(E[st], reverse=True):
            if n in good and n not in path: stack.append((n, path + [n]))
    main_sites = sorted(set(d for (s, k, t, d) in fns[0x8C806BC0] if k in ('jsr', 'bsr')))
    print('== %s page: SP %08X, CMD %02X, REJECT 0 -> bytes pushed below 8C00F400 at the hook: %d' % (which, page_sp, cmd, D))
    print('functions decoded %d; reachable (function, depth) states %d; main loop call-site depths %s' % (
        len(fns), len(fw), main_sites))
    print('chains: %d (cap 200)' % len(out))
    fit = collections.Counter()
    for p in out:
        why, ok = classify(which, p, cmd)
        fit[ok] += 1
        nm = NAMES[which]
        print('  [%s] %s' % ('fits' if ok else 'no  ', why))
        print('      ' + ' > '.join('%08X%s' % (f, '(' + nm[f] + ')' if f in nm else '') for (f, e) in p))
    print('fits the page: %d; does not: %d' % (fit[True], fit[False]))
    print()
