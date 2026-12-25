# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 nesting check (docs/cdda-early-sdk-pd107-spec.md, section 1, condition 1): a static read of the ten
pd 1.07 programs. For each, read in place:
  (a) syInt 1.02/1.03's install routine (the routine that holds the unrolled initializer) and its two arms,
      followed on a register model with R4 = 0x80000000 (nesting) and R4 = 0 (plain);
  (b) the install's caller and where its R4 (mode) and R5 (stack top) come from; the mode cell's file value and
      every store to it the program's PC-relative literals reach;
  (c) the call sites of the routine that stores the mode, of the routine that holds the heap call, and the
      straight-line order of those calls in their common caller.
Prints ids, addresses, hashes, counts and literal values only. No program bytes are written anywhere.

usage: python3 -I nest107.py GAMES_DIR SCI107.json HEAP101.json OUT.json"""
import hashlib, json, os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import LOAD, corpus, fingerprints, normalized, pc_long, pc_word, u16, u32

TEN = ['1107', '1315', '502', '583', '753', '868', '869', '870', '940', '941']
games, sci_path, heap_path, out_path = sys.argv[1:5]
paths, meta = corpus(games)
sci = json.load(open(sci_path))
heap = json.load(open(heap_path))['programs']
fp = fingerprints()
NEST = 0x80000000
# The reviewed install routine (Monaco Grand Prix (US), 752) and syInt 1.05's (CART, 455), 0x84 bytes each,
# read from the same corpus for the side-by-side shape comparison (hashes and halfword offsets only).
# syInt 1.05's install window (docs/cdda-early-sdk-cart-spec.md 3.1); the reviewed one is early_install.
SY105 = '98e0abcc8479b7de6ab82b014916f25116418568c9ccdb8b2b131be0b84fcfe1'
SHAPE_REF = '868'   # the shapes are compared halfword by halfword with PenPen 868's


def h(x):
    return '%08x' % x


class Model:
    """Straight-line SH-4 register model for the few instruction forms these routines use."""

    def __init__(self, b, regs=None):
        self.b, self.r, self.stores, self.t = b, dict(regs or {}), [], None

    def val(self, n):
        return self.r.get(n)

    def step(self, at):
        """Execute the instruction at offset at; return ('branch', target, delayed) or None."""
        b, op = self.b, u16(self.b, at)
        hi, n, m, lo = op >> 12, (op >> 8) & 15, (op >> 4) & 15, op & 15
        if hi == 0xd:
            self.r[n] = u32(b, pc_long(b, at)[1])
        elif hi == 0x9:
            v = u16(b, pc_word(b, at)[1])
            self.r[n] = v - 0x10000 if v & 0x8000 else v
        elif hi == 0xe:
            self.r[n] = (op & 255) - 256 if op & 128 else op & 255
        elif hi == 6 and lo == 3:
            self.r[n] = self.r.get(m)
        elif hi == 6 and lo == 2:
            a = self.r.get(m)
            self.r[n] = ('mem', a) if isinstance(a, int) else None
        elif hi == 2 and lo == 2:
            self.stores.append((at, self.r.get(n), self.r.get(m)))
        elif hi == 1:
            base = self.r.get(n)
            self.stores.append((at, base + 4 * lo if isinstance(base, int) else None, self.r.get(m)))
        elif hi == 3 and lo == 0:
            self.t = self.r.get(n) == self.r.get(m)
        elif hi == 0xa:
            d = op & 0xfff
            return ('branch', at + 4 + 2 * (d - 0x1000 if d & 0x800 else d), True)
        elif hi == 8 and n in (9, 0xb, 0xd, 0xf):
            d = op & 255
            target = at + 4 + 2 * (d - 256 if d & 128 else d)
            taken = self.t if n in (9, 0xd) else (not self.t)
            if self.t is None:
                raise ValueError('condition unknown at %x' % (LOAD + at))
            return ('branch' if taken else 'fall', target, n in (0xd, 0xf))
        elif (op & 0xf0ff) in (0x400b, 0x402b) or op == 0x000b:
            return ('leave', None, True)
        else:
            # Any other instruction that writes Rn: forget it (conservative).
            if hi in (3, 6, 7) or (hi == 4 and lo in (0, 1, 4, 5, 8, 9)) or (hi == 0 and lo in (2, 0xa)):
                self.r[n] = None
        return None


def run(b, start, regs, limit=48, stop=None):
    """Follow one path from start; stop before stop(at) is true, at a call/return, or after limit steps."""
    m, at, path = Model(b, regs), start, []
    for _ in range(limit):
        if stop and stop(at):
            break
        path.append(at)
        try:
            r = m.step(at)
        except ValueError:
            break   # a condition the model does not know: the straight line ends here
        if r is None:
            at += 2
            continue
        kind, target, delayed = r
        if delayed:
            path.append(at + 2)
            m.step(at + 2)
        if kind == 'leave':
            return m, path, at
        at = target if kind == 'branch' else (at + 4 if delayed else at + 2)
    return m, path, at


def refs(b, value):
    """Pool words equal to value, and BSR/BRA instructions that reach it."""
    words = [LOAD + a for a in range(0, len(b) - 3, 4) if u32(b, a) == value]
    br = []
    for a in range(0, len(b) - 1, 2):
        op = u16(b, a)
        if op >> 12 in (0xa, 0xb):
            d = op & 0xfff
            if LOAD + a + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == value:
                br.append(('bsr' if op >> 12 == 0xb else 'bra', LOAD + a))
    return words, br


def loaders(b, word_addr):
    lit = word_addr - LOAD
    return [(a, (u16(b, a) >> 8) & 15) for a in range(max(0, lit - 1024), lit, 2)
            if pc_long(b, a) and pc_long(b, a)[1] == lit]


def call_through(b, word_addr, limit=10):
    """For each MOV.L of the pool word: the JSR/JMP @Rn that uses it (within limit instructions)."""
    out = []
    for a, reg in loaders(b, word_addr):
        for k in range(1, limit):
            op = u16(b, a + 2 * k)
            if op in (0x400b | (reg << 8), 0x402b | (reg << 8)):
                out.append((a, a + 2 * k, 'jsr' if op & 0xff == 0x0b else 'jmp'))
                break
    return out


def regs_at_call(b, jsr_at, back=14):
    """R4, R5 at a call: model the instructions from back halfwords before it, with its delay slot."""
    m = Model(b)
    for a in range(jsr_at - 2 * back, jsr_at, 2):
        try:
            r = m.step(a)
        except ValueError:
            r = None
        if r:
            m = Model(b)   # a branch inside the window: restart after it
    m.step(jsr_at + 2)
    return m.val(4), m.val(5)


def crt0_loops(b, span=0x400):
    """The start-up's byte-clear and byte-copy loops in the first span bytes: (kind, start, end, source)."""
    out = []
    bodies = {(0x2540, 0x7501): ('clear', 5, None), (0x6364, 0x2530, 0x7501): ('copy', 5, 6),
              (0x6254, 0x2420, 0x7401): ('copy', 4, 5)}
    for a in range(0x20, span, 2):
        for body, (kind, dst, src) in bodies.items():
            if tuple(u16(b, a + 2 * i) for i in range(len(body))) != body:
                continue
            m = Model(b)
            for p in range(a - 14, a, 2):
                if u16(b, p) >> 12 not in (0x8, 0xa):
                    m.step(p)
            nxt = u16(b, a + 2 * len(body))
            endcell = m.val((nxt >> 4) & 15) if nxt >> 12 == 6 and nxt & 15 == 2 else None
            d, sv = m.val(dst), m.val(src) if src else None
            if not (isinstance(d, tuple) and isinstance(endcell, int)):
                out.append((kind, None, None, None))
                continue
            rd = lambda x: u32(b, x - LOAD) if isinstance(x, int) and 0 <= x - LOAD <= len(b) - 4 else None
            out.append((kind, rd(d[1]), rd(endcell), rd(sv[1]) if isinstance(sv, tuple) else None))
    return out


def fmt(v):
    if isinstance(v, tuple):
        return '@' + (h(v[1]) if isinstance(v[1], int) else '?')
    return h(v & 0xffffffff) if isinstance(v, int) else '?'


def routine_start_before(b, at, span=0x400):
    """The nearest address at or before at that something calls (a pool word or a BSR names it)."""
    lo = max(0, at - span)
    targets = {}
    for a in range(0, len(b) - 3, 4):
        w = u32(b, a)
        if LOAD + lo <= w <= LOAD + at and not w & 1:
            targets[w] = 1
    for a in range(0, len(b) - 1, 2):
        op = u16(b, a)
        if op >> 12 == 0xb:
            d = op & 0xfff
            t = LOAD + a + 4 + 2 * (d - 0x1000 if d & 0x800 else d)
            if LOAD + lo <= t <= LOAD + at:
                targets[t] = 1
    return max(targets) if targets else None


result = {}
shapes = {}

for k in sorted(paths, key=lambda x: TEN.index(x.split('-')[0]) if x.split('-')[0] in TEN else 99):
    if k.split('-')[0] not in TEN:
        continue
    b = open(paths[k], 'rb').read()
    s = sci[k]
    stub = int(s['stub'], 16)
    init = int(s['candidates'][0]['at'], 16)
    expevt, common = stub - 0x34, stub + 0x34
    nesting, event = common + 0x14c, common + 0x2d4
    tpl_i, tpl_e = stub + 0x30, expevt + 0x30
    rec = {'stub': h(stub), 'unrolled_initializer': h(init), 'common': h(common), 'nesting_handler': h(nesting),
           'event': h(event), 'templates_file': [h(u32(b, tpl_e - LOAD)), h(u32(b, tpl_i - LOAD))]}
    rec['nesting_handler_reviewed_fingerprint'] = (
        normalized(b, nesting - LOAD, 0x180, [0x17c]) == fp['early_nesting'] and
        u32(b, nesting - LOAD + 0x17c) == event)
    # (a) The install routine: MOV.L #0x80000000,Rm then CMP/EQ Rm,R4 within four instructions.
    cands = []
    for a in range(0, len(b) - 12, 2):
        d = pc_long(b, a)
        if not d or d[1] + 4 > len(b) or u32(b, d[1]) != NEST:
            continue
        for j in range(1, 5):
            if u16(b, a + 2 * j) == (0x3000 | (4 << 8) | (d[0] << 4)):
                cands.append((a, a + 2 * j))
    install = None
    for la, ca in cands:
        st = routine_start_before(b, la, 0x80)
        if st is not None and st - LOAD <= la and init - st < 0x400 and init > st:
            install = (st, la, ca)
    rec['nesting_compares_in_program'] = len(cands)
    if not install:
        rec['install'] = None
        result[k] = rec
        continue
    st, la, ca = install
    ins = st - LOAD
    rec['install'] = h(st)
    rec['install_to_initializer'] = '0x%x' % (init - st)
    rec['install_compare_at'] = '+0x%x' % (ca - ins)
    # Its shape up to the initializer. Two passes find the literal pools: the words that MOV.L/MOV.W
    # @(disp,PC) loads name, counting only loads that are not themselves inside a pool word.
    span = init - st
    pool = set()
    for _ in range(2):
        found = set()
        for a in range(0, span, 2):
            if a in pool:
                continue
            d, w = pc_long(b, ins + a), pc_word(b, ins + a)
            if d and ins <= d[1] < ins + span:
                found |= {d[1] - ins, d[1] - ins + 2}
            elif w and ins <= w[1] < ins + span:
                found.add(w[1] - ins)
        pool = found
    o = bytearray(b[ins:ins + span])
    for off in pool:
        o[off:off + 2] = b'\0\0'
    rec['install_pool_halfwords'] = len(pool)
    rec['install_shape_sha256'] = hashlib.sha256(bytes(o)).hexdigest()
    shapes[k] = (bytes(o), b, ins, pool)
    rec['install_0x84_sha256'] = hashlib.sha256(b[ins:ins + 0x84]).hexdigest()
    rec['install_0x84_is_reviewed'] = normalized(b, ins, 0x84, []) == fp['early_install']
    rec['window_at_initializer_minus_15a_is_reviewed'] = (
        init - LOAD >= 0x15a and normalized(b, init - LOAD - 0x15a, 0x84, []) == fp['early_install'])
    # The reviewed and syInt 1.05 install fingerprints (0x84 bytes, no hole) anywhere in the program.
    rec['install_fingerprints_anywhere'] = {
        name: sum(1 for a in range(0, len(b) - 0x84, 2) if hashlib.sha256(b[a:a + 0x84]).digest() == want)
        for name, want in (('reviewed', fp['early_install']), ('syInt 1.05', bytes.fromhex(SY105)))}
    # The role literals: every MOV.L @(disp,PC),Rn up to the first STC VBR, with the role its value names.
    roles = {tpl_i: 'INTEVT template+0x30', tpl_e: 'EXPEVT template+0x30', nesting: 'nesting handler',
             common: 'plain handler', event + 4: 'event+4', event - 4: 'event-4', NEST: '0x80000000'}
    rl, a = [], ins
    while u16(b, a) not in (0x0522, 0x0422, 0x0e22) and a < ins + 0x80:
        d = pc_long(b, a)
        if d:
            v = u32(b, d[1])
            rl.append('+%02x R%d %s' % (a - ins, d[0], roles.get(v, h(v))))
        a += 2
    rec['install_role_loads'] = rl
    # The two arms on the register model, to the end of the template stores (stop at STC VBR).
    stop = lambda a: u16(b, a) == 0x0522 or u16(b, a) == 0x0422
    arms = {}
    for arm, r4 in (('nesting', NEST), ('plain', 0)):
        m, _, _ = run(b, ins, {4: r4, 5: 'R5'}, 80, stop)
        names = {tpl_e: 'EXPEVT template+0x30', tpl_i: 'INTEVT template+0x30', event + 4: 'event+4',
                 event - 4: 'event-4 (saved SP)'}
        vals = {nesting: 'nesting handler', common: 'plain handler', 0: '0', 'R5': 'R5'}
        arms[arm] = sorted('%s <- %s' % (names.get(a, fmt(a)), vals.get(v, fmt(v)))
                           for _, a, v in m.stores if a in names)
    rec['arms'] = arms
    # (b) The install's callers and their R4/R5.
    words, br = refs(b, st)
    rec['install_pool_words'] = [h(x) for x in words]
    rec['install_branches'] = [(x, h(y)) for x, y in br]
    calls = []
    for w in words:
        for la2, ja, kind in call_through(b, w):
            r4, r5 = regs_at_call(b, ja)
            calls.append({'load': h(LOAD + la2), 'call': h(LOAD + ja), 'kind': kind, 'r4': fmt(r4), 'r5': fmt(r5)})
    rec['install_calls'] = calls
    # The routine that calls the install, and who calls that routine.
    for c in calls:
        cr = routine_start_before(b, int(c['load'], 16) - LOAD, 0x40)
        c['in_routine'] = h(cr) if cr else None
        c['routine_called_from'] = [h(x) for x in refs(b, cr)[0]] if cr else []
        c['routine_branched_from'] = [(x, h(y)) for x, y in refs(b, cr)[1]] if cr else []
    # The mode routine's shape, anywhere: MOV.L #0x80000000,R3; MOV.L cell,R2; MOV.L stack,R1; MOV.L R3,@R2;
    # MOV.L cell2,R0; RTS; MOV.L R1,@R0 (literals as holes).
    shape = []
    for a in range(0, len(b) - 14, 2):
        w = [u16(b, a + 2 * i) for i in range(7)]
        if [x & 0xff00 for x in (w[0], w[1], w[2], w[4])] == [0xd300, 0xd200, 0xd100, 0xd000] and \
                w[3] == 0x2232 and w[5] == 0x000b and w[6] == 0x2012:
            lit = lambda i: u32(b, pc_long(b, a + 2 * i)[1])
            shape.append({'at': h(LOAD + a), 'stores': '%s <- %s, %s <- %s' % (h(lit(1)), h(lit(0)), h(lit(4)), h(lit(2)))})
    mode_cells = sorted({c['r4'][1:] for c in calls if c['r4'].startswith('@')})
    for x in shape:
        x['stores_nesting_to_install_mode_cell'] = any(x['stores'].startswith(mc + ' <- 80000000') for mc in mode_cells)
    rec['mode_routine_shape'] = shape
    mode_cells += sorted({c['r5'][1:] for c in calls if c['r5'].startswith('@')})
    rec['mode_cells'] = {}
    for mc in mode_cells:
        cell = int(mc, 16)
        info = {'file_value': h(u32(b, cell - LOAD)) if cell - LOAD + 4 <= len(b) else 'past the file',
                'stores': []}
        # The start-up's clear and copy loops: does any cover the cell, and with what source word.
        cover = []
        for kind, lo, hi, src in crt0_loops(b):
            if lo is None:
                cover.append('%s loop not decoded' % kind)
            elif lo <= cell < hi:
                sw = h(u32(b, src + (cell - lo) - LOAD)) if src and 0 <= src + (cell - lo) - LOAD <= len(b) - 4 else '?'
                cover.append('%s %s..%s covers it%s' % (kind, h(lo), h(hi), (' (source word %s)' % sw) if kind == 'copy' else ''))
            else:
                cover.append('%s %s..%s' % (kind, h(lo), h(hi)))
        info['startup_loops'] = cover
        # Every PC-relative literal naming the cell, or a word up to 60 bytes below it (MOV.L Rm,@(disp,Rn)).
        for base in range(cell - 60, cell + 4, 4):
            for w in refs(b, base)[0]:
                for la3, reg in loaders(b, w):
                    rs = routine_start_before(b, la3, 0x20)
                    m, path, _ = run(b, rs - LOAD if rs else la3, {}, 16)
                    for sa, addr, v in m.stores:
                        if addr == cell:
                            info['stores'].append({'load': h(LOAD + la3), 'store': h(LOAD + sa), 'value': fmt(v),
                                                   'routine': h(routine_start_before(b, la3, 0x40) or 0)})
        uniq = {(x['store']): x for x in info['stores']}
        info['stores'] = [uniq[x] for x in sorted(uniq)]
        rec['mode_cells'][mc] = info
    # (c) Call sites of each storing routine and of the routine holding the heap call.
    heap_rec = heap.get(k, {})
    rec['heap_calls'] = {}
    for slot, sites in heap_rec.get('calls', {}).items():
        for c in sites:
            ja = int(c['jsr'], 16)
            hr = routine_start_before(b, ja - LOAD, 0x200)
            rec['heap_calls'][c['jsr']] = {'routine': h(hr) if hr else None,
                                           'routine_called_from': [h(x) for x in refs(b, hr)[0]] if hr else [],
                                           'routine_branched_from': [(x, h(y)) for x, y in refs(b, hr)[1]] if hr else []}
    for mc, info in rec['mode_cells'].items():
        for st_ in info['stores']:
            r = int(st_['routine'], 16)
            if r:
                st_['routine_called_from'] = [h(x) for x in refs(b, r)[0]]
                st_['routine_branched_from'] = [(x, h(y)) for x, y in refs(b, r)[1]]
    # The order: each call of a mode-storing routine and of the heap routine, and the routine holding it.
    order = []
    targets = sorted({('mode', int(x['routine'], 16)) for i in rec['mode_cells'].values() for x in i['stores']})
    targets += sorted({('heap', int(v['routine'], 16)) for v in rec['heap_calls'].values() if v['routine']})
    for kind, r in targets:
        for w in refs(b, r)[0]:
            for la4, ja, how in call_through(b, w):
                order.append({'what': kind, 'callee': h(r), 'call': h(LOAD + ja), 'how': how,
                              'in_routine': h(routine_start_before(b, la4, 0x200) or 0)})
        for how, at in refs(b, r)[1]:
            order.append({'what': kind, 'callee': h(r), 'call': h(at), 'how': how,
                          'in_routine': h(routine_start_before(b, at - LOAD, 0x200) or 0)})
    for o_ in order:
        same = [x for x in order if x['in_routine'] == o_['in_routine'] and x is not o_ and x['what'] != o_['what']]
        if o_['what'] == 'mode' and same:
            hc = int(same[0]['call'], 16)
            mc_ = int(o_['call'], 16)
            lo, hi = sorted((mc_, hc))
            o_['heap_call_in_same_routine'] = same[0]['call']
            o_['mode_call_first'] = mc_ < hc
            # Conditional branches and calls between the two calls (each named by its address).
            o_['between'] = ['%s %s' % (h(LOAD + a), 'cond' if u16(b, a) >> 12 == 8 else 'call')
                             for a in range(lo - LOAD + 4, hi - LOAD, 2)
                             if (u16(b, a) >> 12 == 8 and (u16(b, a) >> 8) & 15 in (9, 0xb, 0xd, 0xf))
                             or (u16(b, a) & 0xf0ff) == 0x400b]
    rec['call_order'] = order
    result[k] = rec

ro, rb_, ri, rpool = shapes[next(x for x in shapes if x.split('-')[0] == SHAPE_REF)]
for k, (o, b, ins, pool) in shapes.items():
    n = min(len(o), len(ro))
    # Halfwords that differ from 868's outside both programs' literal pools (opcodes of single words).
    result[k]['install_shape_differs_from_868'] = [
        '+%03x %04x/%04x' % (a, u16(b, ins + a), u16(rb_, ri + a)) for a in range(0, n, 2)
        if a not in pool and a not in rpool and u16(b, ins + a) != u16(rb_, ri + a)]
    result[k]['install_pools_same_places_as_868'] = pool == rpool

json.dump(result, open(out_path, 'w'), indent=1, sort_keys=True)
for k, r in result.items():
    print('==', k)
    for f in ('mode_routine_shape', 'install', 'install_to_initializer', 'install_shape_sha256', 'install_0x84_is_reviewed',
              'window_at_initializer_minus_15a_is_reviewed', 'nesting_handler_reviewed_fingerprint',
              'install_0x84_sha256', 'install_fingerprints_anywhere', 'install_role_loads',
              'install_shape_differs_from_868', 'install_pools_same_places_as_868', 'templates_file', 'install_calls', 'mode_cells', 'heap_calls',
              'call_order'):
        print('  %s: %s' % (f, json.dumps(r.get(f))))
    print('  arms: %s' % json.dumps(r.get('arms')))
