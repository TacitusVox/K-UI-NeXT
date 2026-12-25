# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study, question 2: the pd 1.07, 1.09 and 1.09a controller drivers, read in the programs.

For each of the owner's 426 programs, finds the parts of the early controller (Maple) driver that today's
reader attaches to in the pd 1.46/1.50 families:
  - the DMA start routine and its MDST start store (the "submit" window the reader replaces with a jump),
  - the server's call of the consumer through a PC-relative literal (the "completion" slot the reader
    replaces), with the gate before it and the ready after it,
  - the manager cell, the static manager, the TAS lock cell and the driver's entry (where the game passes
    its send and receive buffers: the input of a layout rule).
Prints one JSON row per program (corpus id, addresses, opcodes, counts, hashes of code ranges) and never
any program bytes. Reads the programs in place.

usage: python3 -I driver_survey.py GAMES_DIR OUT.json"""
import hashlib, json, re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import LOAD, u16, u32, corpus

REG_BASE = 0x10ec   # manager offset of the Maple register base in the early pd (0x10f4 in pd 1.46/1.50)
BUSY = 0xfb8        # 1 = no DMA in flight (0xfc0 in pd 1.46/1.50)
PENDING = 0xfd0     # cleared right after the start store (0xfd8 in pd 1.46/1.50)


def pcw(b, at):
    """MOV.W @(disp,PC),Rn at at: (n, value) or None."""
    op = u16(b, at)
    if op & 0xf000 != 0x9000:
        return None
    lit = at + 4 + 2 * (op & 255)
    return ((op >> 8) & 15, u16(b, lit)) if lit + 2 <= len(b) else None


def pcl(b, at):
    """MOV.L @(disp,PC),Rn at at: (n, literal offset, value) or None."""
    op = u16(b, at)
    if op & 0xf000 != 0xd000:
        return None
    lit = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
    return ((op >> 8) & 15, lit, u32(b, lit)) if lit + 4 <= len(b) else None


def h(b, lo, hi):
    return hashlib.sha256(b[lo:hi]).hexdigest()[:16]


def jsr_pairs(b, lo, hi):
    """MOV.L @(disp,PC),Rn then JSR @Rn within [lo, hi): (load offset, jsr offset, literal offset, value)."""
    out = []
    for at in range(lo, hi - 2, 2):
        d = pcl(b, at)
        if d and u16(b, at + 2) == (0x400b | d[0] << 8):
            out.append((at, at + 2, d[1], d[2]))
    return out


def loads_of(b, lit):
    return [at for at in range(max(0, lit - 1024), lit, 2) if (pcl(b, at) or (0, -1))[1] == lit]


def addr(a):
    return '%08x' % a


def windows(b):
    """Every MOV.L @(R0,R3),R2; MOV.L R13,@(24,R2) whose two earlier words are MOV.L @R14,R3 and a MOV.W
    of the register-base offset into R0, in either order."""
    out = []
    i = b.find(b'\x3e\x02\xd6\x12')
    while i >= 0:
        if i % 2 == 0 and i >= 4:
            a, c = u16(b, i - 4), u16(b, i - 2)
            order = None
            if a == 0x63e2 and pcw(b, i - 2) == (0, REG_BASE):
                order = 'load-first'
            elif c == 0x63e2 and pcw(b, i - 4) == (0, REG_BASE):
                order = 'offset-first'
            if order:
                out.append((i - 4, order))
        i = b.find(b'\x3e\x02\xd6\x12', i + 1)
    return out


def routine(b, at):
    """The DMA start routine around a window: its checks before the window, start, manager cell, lock cell."""
    lo = max(0, at - 0xc0)
    words = [u16(b, x) for x in range(lo, at, 2)]
    need = [0x8801, 0xe0fd, 0x5326, 0x23d8, 0xe0ff, 0x401b, 0xe0fe]
    pos, k = [], 0
    for x, w in zip(range(lo, at, 2), words):
        if k < len(need) and w == need[k]:
            pos.append(x)
            k += 1
    r = {'checks': k == len(need)}
    if k < len(need):
        return r
    start = None
    for x in range(pos[0], max(0, pos[0] - 0x40), -2):
        if u16(b, x) == 0x2fe6:
            start = x
            break
    if start is None:
        return r
    cell = None
    for x in range(start, start + 0x10, 2):
        d = pcl(b, x)
        if d and d[0] == 14:
            cell = d[2]
            break
    busy = any(pcw(b, x) == (0, BUSY) for x in range(start, pos[0], 2))
    lock = None
    t = pos[5]
    if u16(b, t - 2) == 0x6032:
        d = pcl(b, t - 4)
        if d and d[0] == 3:
            lock = d[2]
    end = b.find(b'\x0b\x00\xf6\x6e', at)
    while end >= 0 and end % 2:
        end = b.find(b'\x0b\x00\xf6\x6e', end + 1)
    r.update(start=start, cell=cell, busy=busy, lock=lock, end=end + 4 if end >= 0 else None,
             hash=h(b, start, end + 4) if end >= 0 and end - start < 0x200 else None)
    return r


SERVER = re.compile(rb'\x11\x4c.\x8f\x00\xed.\xd2\x0b\x42\x09\x00', re.S)


def servers(b):
    """CMP/PZ R12; BF/S; MOV #0,R13; MOV.L @(disp,PC),R2; JSR @R2; NOP: the early server's consumer call."""
    out = []
    for m in SERVER.finditer(b):
        at = m.start()
        if at % 2:
            continue
        load = pcl(b, at + 6)
        before = jsr_pairs(b, max(0, at - 0x40), at)
        after = jsr_pairs(b, at + 12, at + 12 + 0x60)
        reg = [pcl(b, x)[2] for x in range(at + 12, at + 12 + 0x60, 2) if pcl(b, x)]
        start = at
        while start > 0 and u16(b, start - 4) != 0x000b:   # the word after the previous RTS and its delay slot
            start -= 2
        out.append({'call': at + 8, 'slot': load[1], 'consumer': load[2],
                    'entry': start, 'entry_to_call': at + 8 - start if start is not None else None,
                    'entry_hash': h(b, start, at + 12) if start is not None else None,
                    'gate': before[-1][3] if before else None, 'gate_slot': before[-1][2] if before else None,
                    'ready': after[0][3] if after else None, 'ready_slot': after[0][2] if after else None,
                    'registers': 0xa05f810c in reg and 0xa05f80dc in reg,
                    'hash': h(b, max(0, at - 0x2a), at + 12)})
    return out


def server_callers(b, entry, routine):
    """The BSRs to the server entry; for each, whether it reads the Holly error status (0xA05F6908) in the
    0xA0 bytes before it and calls the DMA start routine through a literal right after its delay slot (the
    interrupt-level caller), or neither (an API caller)."""
    out = []
    for at in range(0, len(b) - 1, 2):
        op = u16(b, at)
        if op & 0xf000 != 0xb000:
            continue
        d = op & 0xfff
        if d & 0x800:
            d -= 0x1000
        if at + 4 + 2 * d != entry:
            continue
        status = any(pcl(b, x) and pcl(b, x)[2] == 0xa05f6908 for x in range(max(0, at - 0xa0), at, 2))
        nxt = pcl(b, at + 4)
        restart = bool(nxt) and nxt[2] == routine and (u16(b, at + 6) & 0xf0ff) == 0x400b
        out.append((status, restart))
    return out


def entry(b, cell):
    """The driver's entry: it stores the static manager in the cell and the game's two buffers at
    manager+0xfbc (R4) and manager+0xfc0 (R6)."""
    static = (cell - 0x10f4) & 0xffffffff
    lits = [at for at in range(0, len(b) - 3, 4) if u32(b, at) == static]
    found = []
    for lit in lits:
        for ld in loads_of(b, lit):
            seg = [u16(b, x) for x in range(ld, ld + 0x30, 2)]
            fbc = any(pcw(b, x) == (0, 0xfbc) for x in range(ld - 8, ld + 0x30, 2))
            if fbc and 0x0246 in seg and 0x0366 in seg:
                start = None
                for x in range(ld, max(0, ld - 0x20), -2):
                    if u16(b, x) == 0x2fe6:
                        start = x
                        break
                found.append(start)
    return static, len(lits), found


def writer(b, j, reg):
    """How Rreg gets its value in the 0x30 bytes before the JSR at j (its delay slot included)."""
    for x in range(j + 2, max(0, j - 0x30), -2):
        w = u16(b, x)
        if (w >> 8 & 15) != reg:
            continue
        top = w & 0xf000
        if top == 0xd000:
            return 'literal %08x' % pcl(b, x)[2]
        if top == 0x9000:
            return 'word %04x' % pcw(b, x)[1]
        if top == 0xe000:
            return 'immediate %d' % ((w & 255) - 256 * ((w & 128) > 0))
        if top == 0x6000 and w & 15 == 3:
            return 'r%d' % (w >> 4 & 15)
        if top in (0x6000, 0x7000, 0x5000, 0x3000) or (top == 0x4000 and (w & 0xff) in (0x00, 0x01, 0x08, 0x09, 0x18, 0x19, 0x28, 0x29, 0x20, 0x21, 0x24, 0x25)) \
                or (top == 0x0000 and (w & 15) in (0xc, 0xd, 0xe, 0xa, 0x9, 0x2)):
            return 'other %04x' % w
    return 'unset'


def prologue(w):
    return w == 0x4f22 or (w & 0xff0f) == 0x2f06


def function_start(b, j):
    """The first prologue word (STS.L PR,@-R15 or MOV.L Rm,@-R15) after the last RTS and its delay slot
    before j that has one; a reading aid for naming the caller, not a proof."""
    x = j
    while x > max(0, j - 0x400):
        r = x - 2
        while r > 0 and u16(b, r) != 0x000b:
            r -= 2
        cand = [y for y in range(r + 4, j + 2, 2) if prologue(u16(b, y))]
        if cand:
            return cand[0]
        x = r
    return None


def callers(b, target, regs=(4, 5, 6, 7)):
    """Each JSR through a literal holding target, and how its argument registers are set before it."""
    out = []
    for lit in range(0, len(b) - 3, 4):
        if u32(b, lit) != target:
            continue
        for ld in loads_of(b, lit):
            n = u16(b, ld) >> 8 & 15
            j = None
            for x in range(ld + 2, ld + 0x30, 2):
                if u16(b, x) == (0x400b | n << 8):
                    j = x
                    break
            if j is None:
                continue
            row = {'jsr': addr(LOAD + j)}
            for reg in regs:
                row['r%d' % reg] = writer(b, j, reg)
            start = function_start(b, j)
            row['function'] = addr(LOAD + start) if start is not None else None
            out.append(row)
    return out


def survey(path):
    b = open(path, 'rb').read()
    row = {'bytes': len(b)}
    ws = windows(b)
    row['windows'] = []
    for at, order in ws:
        r = routine(b, at)
        nxt = [u16(b, at + 8), u16(b, at + 10)]
        w = {'submit': addr(LOAD + at), 'order': order, 'aligned4': (LOAD + at) % 4 == 0,
             'after': ['%04x' % x for x in nxt],
             'pending_next': any(pcw(b, x) == (0, PENDING) for x in (at + 8, at + 12)),
             'zero_r5': 0xe500 in nxt or u16(b, at + 12) == 0xe500,
             'checks': r['checks']}
        if r.get('start') is not None:
            w.update(routine=addr(LOAD + r['start']), cell=addr(r['cell']) if r['cell'] else None,
                     busy=r['busy'], lock=addr(r['lock']) if r['lock'] else None, routine_hash=r['hash'])
            if r['lock'] and 0 <= (r['lock'] & 0x1fffffff) - (LOAD & 0x1fffffff) < len(b) - 4:
                w['lock_initial'] = addr(u32(b, (r['lock'] & 0x1fffffff) - (LOAD & 0x1fffffff)))
        row['windows'].append(w)
    row['servers'] = []
    for s in servers(b):
        sl = s['slot']
        s2 = {k: (addr(v) if isinstance(v, int) and not isinstance(v, bool) and
                  k not in ('slot', 'gate_slot', 'ready_slot', 'call', 'entry', 'entry_to_call') else v)
              for k, v in s.items()}
        s2['call'] = addr(LOAD + s['call'])
        s2['entry'] = addr(LOAD + s['entry']) if s['entry'] is not None else None
        s2['slot'] = addr(LOAD + sl)
        s2['gate_slot'] = addr(LOAD + s['gate_slot']) if s['gate_slot'] is not None else None
        s2['ready_slot'] = addr(LOAD + s['ready_slot']) if s['ready_slot'] is not None else None
        s2['slot_loads'] = len(loads_of(b, sl))
        s2['consumer_words'] = sum(1 for x in range(0, len(b) - 3, 4) if u32(b, x) == s['consumer'])
        if s['gate_slot'] is not None:
            s2['gate_minus_slot'] = s['gate_slot'] - sl
        if s['ready_slot'] is not None:
            s2['ready_minus_slot'] = s['ready_slot'] - sl
        for k in ('gate', 'consumer', 'ready'):
            v = s[k]
            if v and 0 <= (v & 0x1fffffff) - (LOAD & 0x1fffffff) < len(b) - 0x20:
                o = (v & 0x1fffffff) - (LOAD & 0x1fffffff)
                s2[k + '_hash'] = h(b, o, o + 0x20)
        row['servers'].append(s2)
    if len(row['servers']) == 1 and len(row['windows']) == 1 and row['windows'][0].get('routine'):
        sc = server_callers(b, int(row['servers'][0]['entry'], 16) - LOAD, int(row['windows'][0]['routine'], 16))
        row['server_bsr_callers'] = len(sc)
        row['server_irq_callers'] = sum(1 for x in sc if x == (True, True))
        row['server_other_status_callers'] = sum(1 for x in sc if x[0] and x != (True, True))
    cells = {w.get('cell') for w in row['windows'] if w.get('cell')}
    if len(cells) == 1:
        cell = int(cells.pop(), 16)
        static, nlit, found = entry(b, cell)
        row['static'] = addr(static)
        row['static_literals'] = nlit
        row['entries'] = [addr(LOAD + x) if x is not None else None for x in found]
        found = [x for x in found if x is not None]
        if len(found) == 1:
            row['entry_callers'] = callers(b, LOAD + found[0])
            fs = {c['function'] for c in row['entry_callers']}
            if len(fs) == 1 and None not in fs:
                wrapper = int(fs.pop(), 16)
                row['wrapper'] = addr(wrapper)
                row['wrapper_callers'] = callers(b, wrapper)
                fs = {c['function'] for c in row['wrapper_callers']}
                if len(fs) == 1 and None not in fs:
                    api = int(fs.pop(), 16)
                    row['api'] = addr(api)
                    row['api_callers'] = callers(b, api)
    return row


if __name__ == '__main__':
    paths, meta = corpus(sys.argv[1])
    out = {}
    for k in sorted(paths):
        out[k] = survey(paths[k])
    json.dump(out, open(sys.argv[2], 'w'), indent=1, sort_keys=True)
