#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TMU2 reload count: which startup programs read TMU2's count and start TMU2
in live code without writing its reload register TCOR2 in live code.

usage: python3 -I -B tmu2_count.py BUNDLE GAMES_JSON > tmu2-count.txt

BUNDLE is the unpacked CD-audio bundle of 20 November 2026 (library.json and
games/<slug>/). GAMES_JSON is docs/evidence/cd-audio-corpus-2026-11-20/games.json
(region, product, audio tracks). Each program is the boot file library.json
names (boot_path), loaded at 8C010000, read in place and never copied. The
output is addresses, classes, counts and names only.

Method, per program:
1. Accesses. Every aligned 32-bit word naming a TMU register (FFD800xx, or the
   1FD800xx alias) loaded by a PC-relative `mov.l @(disp,PC),Rn`, and every
   `mov #-40,Rn; shll16 Rn` (Rn = FFD80000). From each, Rn is followed through
   up to 32 straight-line instructions (a call drops r0-r7; an rts/jmp ends the
   walk after its delay slot), including base-plus-displacement forms. Kept:
   reads of TCNT2, writes of TCOR2, and byte writes of TSTR with the value's
   bit 2 when the value is visible (a constant, or TSTR read back and changed
   by `or #imm` / `and #imm`).
2. Live or dead, by two rules. The routine of an access runs back from it to
   the instruction after the previous rts/rte/jmp delay slot, and forward to
   the next one. References into a routine: a 32-bit word (aligned, or at a
   2-byte offset; 8C/AC/0C alias) equal to an address in it, or a
   bsr/bra/bt/bf from another routine. A branch decoded inside a literal pool
   (a halfword some PC-relative mov.l/mov.w reads) is not a reference.
   - referenced: the routine has at least one reference (or holds 8C010000).
   - reachable: a backward search over references reaches a root. A word that
     no `mov.l @(disp,PC)` loads is a data pointer and is a root; a loaded
     word is live when its loading routine is; the routine holding 8C010000
     is a root. The search stops at 4000 routines (then: undecided).
   The class is taken under both rules. When they disagree the program is U.
   Per access: L reachable, r referenced only, d neither, ? undecided.
3. Class: A no live TCNT2 read; B live TCNT2 read and live TCOR2 write;
   C live TCNT2 read, live TSTR write setting bit 2, no live TCOR2 write;
   D live TCNT2 read, no live start seen, no live TCOR2 write;
   W Windows CE; U not settled (reason given).
A CD music disc has four or more high-density audio tracks (games.json),
as in docs/cdda-coverage-plan.md."""
import bisect
import hashlib
import json
import os
import struct
import sys

import numpy as np

sys.dont_write_bytecode = True
BASE = 0x8C010000
M32 = 0xFFFFFFFF
TSTR, TCOR2, TCNT2 = 0xFFD80004, 0xFFD80020, 0xFFD80024


def s8(v):
    return v - 0x100 if v & 0x80 else v


def s12(v):
    return v - 0x1000 if v & 0x800 else v


def tmu(word):
    if (word & 0xFFFFFFC0) == 0xFFD80000 or (word & 0xFFFFFFC0) == 0x1FD80000:
        return 0xFFD80000 | (word & 0x3F)
    return None


class Prog:
    def __init__(self, data):
        self.data = data
        self.n = len(data)
        n2 = self.n // 2
        self.hw = np.frombuffer(data[:n2 * 2], dtype='<u2')
        # 32-bit words at every 2-byte offset (aligned and halfword phase)
        n4 = (self.n - 2) // 2
        lo = self.hw[:n4].astype(np.uint32)
        hi = self.hw[1:n4 + 1].astype(np.uint32)
        words = lo | (hi << 16)
        self.words = words  # index i = word at byte offset 2*i
        top = words >> 29
        norm = words & 0x1FFFFFFF
        ok = (top == 0) | (top == 4) | (top == 5)
        idx = np.nonzero(ok & (norm >= (BASE & 0x1FFFFFFF)) & (norm < ((BASE & 0x1FFFFFFF) + self.n)))[0]
        order = np.argsort(norm[idx], kind='stable')
        self.ref_vals = (norm[idx][order]).astype(np.int64)
        self.ref_offs = (idx[order] * 2).astype(np.int64)
        # PC-relative long loads: word offset -> loader pcs
        op = self.hw.astype(np.int64)
        pcs = np.arange(len(op), dtype=np.int64) * 2 + BASE
        d = np.nonzero((op >> 12) == 0xD)[0]
        tgt = ((pcs[d] + 4) & ~3) + 4 * (op[d] & 0xFF) - BASE
        self.loaders = {}
        for t, p in zip(tgt.tolist(), pcs[d].tolist()):
            self.loaders.setdefault(t, []).append(p)
        # literal pools: halfwords read by a PC-relative mov.l or mov.w (not decoded as branches)
        pool = np.zeros(len(op) + 2, dtype=bool)
        tl = tgt[(tgt >= 0) & (tgt < self.n - 3)] // 2
        pool[tl] = True
        pool[tl + 1] = True
        wv = np.nonzero((op >> 12) == 0x9)[0]
        tw = (pcs[wv] + 4 + 2 * (op[wv] & 0xFF) - BASE) // 2
        pool[tw[tw < len(op)]] = True
        self.pool = pool
        # branches: bra/bsr (A/B), bt/bf/bt.s/bf.s (89, 8B, 8D, 8F), outside literal pools
        br = []
        ab = np.nonzero((((op >> 12) == 0xA) | ((op >> 12) == 0xB)) & ~pool[:len(op)])[0]
        for i in ab.tolist():
            pc = BASE + 2 * i
            br.append((pc + 4 + 2 * s12(int(op[i]) & 0xFFF), pc))
        cb = np.nonzero(np.isin(op >> 8, [0x89, 0x8B, 0x8D, 0x8F]) & ~pool[:len(op)])[0]
        for i in cb.tolist():
            pc = BASE + 2 * i
            br.append((pc + 4 + 2 * s8(int(op[i]) & 0xFF), pc))
        br.sort()
        self.br_t = [t for t, _ in br]
        self.br_s = [s for _, s in br]
        # routine ends: rts, rte, jmp @Rn
        ends = np.nonzero((op == 0x000B) | (op == 0x002B) | ((op & 0xF0FF) == 0x402B))[0]
        self.ends = (ends * 2 + BASE).tolist()

    def h(self, at):
        off = at - BASE
        if off < 0 or off + 2 > self.n:
            return None
        return int(self.hw[off // 2])

    def w(self, at):
        off = at - BASE
        if off < 0 or off + 4 > self.n or off & 1:
            return None
        return int(self.words[off // 2])

    def routine(self, pc):
        i = bisect.bisect_left(self.ends, pc)
        start = self.ends[i - 1] + 4 if i > 0 else BASE
        if start > pc:  # pc is the delay slot of the rts/jmp just before it
            start = self.ends[i - 2] + 4 if i > 1 else BASE
            return start, pc
        end = self.ends[i] + 2 if i < len(self.ends) else BASE + self.n - 2
        return start, end

    def preds(self, start, end):
        """References into [start, end]: ('root', at) or ('code', pc)."""
        out = []
        lo = bisect.bisect_left(self.ref_vals, start & 0x1FFFFFFF)
        hi = bisect.bisect_right(self.ref_vals, end & 0x1FFFFFFF)
        for k in range(lo, hi):
            off = int(self.ref_offs[k])
            at = BASE + off
            if start <= at <= end:
                continue  # inside the routine itself (its own pool)
            ld = self.loaders.get(off) if off % 4 == 0 else None
            if not ld:
                out.append(('root', at))
            else:
                for p in ld:
                    out.append(('code', p))
        a = bisect.bisect_left(self.br_t, start)
        b = bisect.bisect_right(self.br_t, end)
        for k in range(a, b):
            s = self.br_s[k]
            if not (start <= s <= end):
                out.append(('code', s))
        return out

    def live(self, pc, cache):
        """(True, chain) / (False, None) / (None, 'undecided'). The chain names
        the root, then each referencing instruction down to the access."""
        first = self.routine(pc)
        if first in cache:
            return cache[first]
        seen = {first[0]: None}  # routine start -> (parent routine start, referencing pc)
        queue = [first]
        qi = 0
        result = (False, None)

        def chain(st, root):
            hops = [root]
            while seen[st] is not None:
                parent, via = seen[st]
                hops.append('%08X' % via)
                st = parent
            return '>'.join(hops)

        while qi < len(queue):
            st, en = queue[qi]
            qi += 1
            if st <= BASE <= en:
                result = (True, chain(st, 'entry'))
                break
            if len(seen) > 4000:
                result = (None, 'undecided')
                break
            found = None
            for kind, at in self.preds(st, en):
                if kind == 'root':
                    found = chain(st, 'word@%08X' % at)
                    break
                r = self.routine(at)
                if r[0] not in seen:
                    seen[r[0]] = (st, at)
                    queue.append(r)
            if found:
                result = (True, found)
                break
        cache[first] = result
        return result


def follow(p, start, tracked):
    """Straight-line walk from `start` with tracked = {reg: TMU address}.
    Returns [(pc, 'read'/'write', width, address or None, bits or None)]."""
    const, tread = {}, {}  # tread: reg -> (bits forced on, bits forced off) after a TSTR read
    out = []
    pc, steps, stop = start, 0, False
    while tracked and steps < 32:
        op = p.h(pc)
        if op is None:
            break
        steps += 1
        n, m, top, low = op >> 8 & 15, op >> 4 & 15, op >> 12, op & 15

        def val(r):
            if r in const:
                return ('const', const[r])
            if r in tread:
                return ('tstr', tread[r])
            return None

        def wr(r, value=None):
            tracked.pop(r, None)
            tread.pop(r, None)
            if value is None:
                const.pop(r, None)
            else:
                const[r] = value & M32

        def acc(kind, width, addr, src=None, dst=None):
            out.append((pc, kind, width, addr, val(src) if kind == 'write' else None))
            if kind == 'read' and dst is not None:
                wr(dst)
                if addr == TSTR:
                    tread[dst] = (0, 0)

        if top == 0x2 and low in (0, 1, 2) and n in tracked:
            acc('write', (1, 2, 4)[low], tracked[n], src=m)
        elif top == 0x6 and low in (0, 1, 2, 4, 5, 6) and m in tracked:
            a = tracked[m]
            if low >= 4 and m != n:
                tracked[m] = (a + (1, 2, 4)[low % 4]) & M32
            acc('read', (1, 2, 4)[low % 4], a, dst=n)
            top = -1
        elif top == 0x1 and n in tracked:
            acc('write', 4, (tracked[n] + 4 * low) & M32, src=m)
        elif top == 0x5 and m in tracked:
            acc('read', 4, (tracked[m] + 4 * low) & M32, dst=n)
            top = -1
        elif op >> 8 in (0x80, 0x81) and m in tracked:
            wd = 1 if op >> 8 == 0x80 else 2
            acc('write', wd, (tracked[m] + wd * low) & M32, src=0)
        elif op >> 8 in (0x84, 0x85) and m in tracked:
            wd = 1 if op >> 8 == 0x84 else 2
            acc('read', wd, (tracked[m] + wd * low) & M32, dst=0)
            top = -1
        elif top == 0x0 and low in (4, 5, 6) and n in tracked:
            acc('write', (1, 2, 4)[low - 4], None, src=m)
        elif top == 0x0 and low in (0xC, 0xD, 0xE) and m in tracked:
            acc('read', (1, 2, 4)[low - 0xC], None, dst=n)
            top = -1

        # register updates
        if top == -1:
            pass
        elif top == 0x7:
            if n in tracked:
                tracked[n] = (tracked[n] + s8(op & 0xFF)) & M32
            if n in const:
                const[n] = (const[n] + s8(op & 0xFF)) & M32
            tread.pop(n, None)
        elif top == 0xE:
            wr(n, s8(op & 0xFF))
        elif top == 0xD:
            wr(n, p.w(((pc + 4) & ~3) + 4 * (op & 0xFF)))
        elif top == 0x9:
            v = p.h(pc + 4 + 2 * (op & 0xFF))
            wr(n, None if v is None else (v - 0x10000 if v & 0x8000 else v))
        elif op >> 8 == 0xCB:  # or #imm,r0
            imm = op & 0xFF
            if 0 in const:
                const[0] |= imm
            elif 0 in tread:
                on, off = tread[0]
                tread[0] = (on | imm, off & ~imm)
        elif op >> 8 == 0xC9:  # and #imm,r0
            imm = op & 0xFF
            if 0 in const:
                const[0] &= imm
            elif 0 in tread:
                on, off = tread[0]
                tread[0] = (on & imm, off | (~imm & 0xFF))
            tracked.pop(0, None)
        elif top == 0x2 and low == 0xB:  # or Rm,Rn
            if n in const and m in const:
                const[n] |= const[m]
            elif n in tread and m in const:
                on, off = tread[n]
                tread[n] = (on | const[m], off & ~const[m])
            else:
                wr(n)
        elif top == 0x6 and low == 3:
            if m in tracked:
                tracked[n] = tracked[m]
                const.pop(n, None)
                tread.pop(n, None)
            elif m in tread:
                wr(n)
                tread[n] = tread[m]
            else:
                wr(n, const.get(m))
        elif top == 0x6 and low == 0xB:
            wr(n, None if m not in const else -const[m])
        elif top == 0x6 and low == 0xC:  # extu.b keeps the low byte
            if m in tread:
                t = tread[m]
                wr(n)
                tread[n] = t
            else:
                wr(n, None if m not in const else const[m] & 0xFF)
        elif top in (0x6, 0x5):
            wr(n)
        elif top == 0x3 and low not in (0, 2, 3, 6, 7):
            wr(n)
        elif top == 0x2 and low in (9, 0xA, 0xD):
            wr(n)
        elif top == 0x2 and low in (4, 5, 6):
            if n in tracked:
                tracked[n] = (tracked[n] - (1, 2, 4)[low - 4]) & M32
        elif top == 0x4:
            sub = op & 0xFF
            if sub in (0x0B, 0x2B, 0x11, 0x15, 0x1B) or low in (0xA, 0xE):
                pass
            elif low in (0x2, 0x3):
                if n in tracked:
                    tracked[n] = (tracked[n] - 4) & M32
            elif low in (0x6, 0x7):
                if n in tracked:
                    tracked[n] = (tracked[n] + 4) & M32
            else:
                wr(n)
        elif top == 0x0 and low in (0x2, 0xA) or op & 0xF0FF == 0x0029:
            wr(n)
        elif op >> 8 in (0xC4, 0xC5, 0xC6, 0xC7, 0xCA):
            wr(0)
        elif top == 0xF and low in (0x9, 0xB):
            tracked.pop(m if low == 0x9 else n, None)

        if stop:
            break
        if op in (0x000B, 0x002B) or top == 0xA or (top == 0x4 and op & 0xFF == 0x2B) \
                or (top == 0x0 and op & 0xFF == 0x23):
            stop = True
        elif top == 0xB or (top == 0x4 and op & 0xFF == 0x0B) or (top == 0x0 and op & 0xFF == 0x03):
            slot = p.h(pc + 2)
            pc += 2
            if slot is not None:
                sn, sm, st, sl = slot >> 8 & 15, slot >> 4 & 15, slot >> 12, slot & 15
                if st == 0x2 and sl in (0, 1, 2) and sn in tracked:
                    out.append((pc, 'write', (1, 2, 4)[sl], tracked[sn], val(sm)))
            for r in range(8):
                tracked.pop(r, None)
                const.pop(r, None)
                tread.pop(r, None)
        pc += 2
    return out


def accesses(p):
    lits = {}
    aligned = p.words[0::2]
    for i in np.nonzero(((aligned & 0xFFFFFFC0) == 0xFFD80000) | ((aligned & 0xFFFFFFC0) == 0x1FD80000))[0].tolist():
        lits[i * 4] = tmu(int(aligned[i]))
    starts = []
    for off, reg in lits.items():
        for pc in p.loaders.get(off, []):
            starts.append((pc, p.h(pc) >> 8 & 15, reg))
    op = p.hw.astype(np.int64)
    for i in np.nonzero((op & 0xF0FF) == 0xE0D8)[0].tolist():
        r = int(op[i]) >> 8 & 15
        for k in range(1, 5):
            if i + k < len(op) and int(op[i + k]) == (0x4028 | r << 8):
                starts.append((BASE + 2 * (i + k), r, 0xFFD80000))
                break
    out = []
    for pc, r, reg in sorted(set(starts)):
        for a in follow(p, pc + 2, {r: reg}):
            out.append(a)
    return sorted(set(out))


def classify(p):
    acc = accesses(p)
    cache = {}
    rd, wcor, start, unk, other_w, idx = [], [], [], [], [], []
    for pc, kind, width, addr, v in acc:
        if addr is None:
            idx.append(pc)
        elif addr == TCNT2 and kind == 'read':
            rd.append(pc)
        elif addr == TCOR2 and kind == 'write':
            wcor.append(pc)
        elif addr == TSTR and kind == 'write':
            if v is None:
                unk.append(pc)
            elif v[0] == 'const':
                (start if v[1] & 4 else other_w).append(pc)
            else:
                on, off = v[1]
                if on & 4:
                    start.append(pc)
                elif off & 4:
                    other_w.append(pc)
                else:
                    other_w.append(pc)  # written back without setting bit 2
    groups = {'R': rd, 'Wc': wcor, 'S': start, 'Uk': unk, 'Ix': idx}
    marks = {}
    for pc in set(rd + wcor + start + unk + idx):
        st, en = p.routine(pc)
        ref = bool(p.preds(st, en)) or st <= BASE <= en
        ok, why = p.live(pc, cache)
        marks[pc] = (ref, ok, why)

    def decide(mode):
        def lv(name):
            if mode == 'ref':
                return [pc for pc in groups[name] if marks[pc][0]], []
            return ([pc for pc in groups[name] if marks[pc][1]],
                    [pc for pc in groups[name] if marks[pc][1] is None])
        R, Wc, S, Uk, Ix = (lv(k) for k in ('R', 'Wc', 'S', 'Uk', 'Ix'))
        if not R[0]:
            return ('U', 'TCNT2 read liveness undecided') if R[1] else ('A', '')
        if Wc[0]:
            return 'B', ''
        if Wc[1]:
            return 'U', 'TCOR2 write liveness undecided'
        if Ix[0]:
            return 'U', 'live indexed TMU access (register not visible)'
        if S[0]:
            return 'C', ''
        if Uk[0] or S[1] or Uk[1]:
            return 'U', 'live TSTR write with bit 2 not visible'
        return 'D', ''

    ref_cls, ref_why = decide('ref')
    reach_cls, reach_why = decide('reach')
    if ref_cls == reach_cls:
        cls, why = ref_cls, ref_why or reach_why
    else:
        cls, why = 'U', 'referenced-only gives %s, reachable gives %s' % (ref_cls, reach_cls)

    def fmt(name, key):
        parts = []
        for pc in sorted(groups[key]):
            ref, ok, _ = marks[pc]
            parts.append('%08X:%s' % (pc, 'L' if ok else '?' if ok is None else 'r' if ref else 'd'))
        return '%s[%s]' % (name, ' '.join(parts) or '-')
    detail = ' '.join([fmt('TCNT2-read', 'R'), fmt('TCOR2-write', 'Wc'), fmt('TSTR-start', 'S'),
                       fmt('TSTR-unknown', 'Uk'), fmt('indexed', 'Ix')])
    chains = [marks[pc][2] for pc in sorted(rd) if marks[pc][1]]
    if chains:
        detail += ' chain ' + chains[0]
    return cls, why, ref_cls, reach_cls, detail


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    bundle, games_json = argv
    lib = json.load(open(os.path.join(bundle, 'library.json')))
    games = {g['id']: g for g in json.load(open(games_json))}
    rows = [g for g in lib['games'] if g['status'] == 'bundled']
    counts, cd_counts, lists = {}, {}, {}
    sha_ok = 0
    whys = {}
    print('# One line per program: class, CD music disc (4+ high-density audio tracks), region, product, title,')
    print('# then the accesses that decided it: TCNT2 reads, TCOR2 writes, TSTR writes setting bit 2, TSTR writes with')
    print('# a value not visible; each live/dead/undecided. Live reads name the first root reached.')
    for g in sorted(rows, key=lambda g: g['slug']):
        slug = g['slug']
        meta = games[slug]
        cd = meta['hd_audio_tracks'] >= 4
        if g.get('windows_ce'):
            cls, why, extra = 'W', 'Windows CE', ''
        else:
            data = open(os.path.join(bundle, 'games', slug, *g['boot_path'].split('/')), 'rb').read()
            sha_ok += hashlib.sha256(data).hexdigest() == meta['program_sha256']
            p = Prog(data)
            cls, why, rc, xc, extra = classify(p)
            extra = 'ref %s reach %s %s' % (rc, xc, extra)
        counts[cls] = counts.get(cls, 0) + 1
        if cd:
            cd_counts[cls] = cd_counts.get(cls, 0) + 1
        lists.setdefault(cls, []).append((meta['title'], meta['region'], meta['product'], cd, slug))
        whys[slug] = why
        print('%s %s %-2s %-14s %-40s %s%s' % (cls, 'CD' if cd else '--', meta['region'], meta['product'],
                                             meta['title'][:40], extra, (' (%s)' % why) if why else ''))
    print()
    print('# Counts')
    for c in 'ABCDWU':
        print('%s all %3d  CD music %3d' % (c, counts.get(c, 0), cd_counts.get(c, 0)))
    print('total all %d  CD music %d' % (sum(counts.values()), sum(cd_counts.values())))
    print('programs whose SHA-256 matches games.json program_sha256: %d' % sha_ok)
    for c in 'BCDU':
        print('\n# Class %s' % c)
        for t, r, pr, cd, slug in sorted(lists.get(c, [])):
            print('  %s %-2s %-14s %-40s %s%s' % ('CD' if cd else '--', r, pr, t[:40], slug.split('-')[0],
                                                 (' (%s)' % whys[slug]) if c == 'U' else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
