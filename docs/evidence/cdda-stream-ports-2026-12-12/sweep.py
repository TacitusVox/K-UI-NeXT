# SPDX-License-Identifier: GPL-3.0-only
"""References to an address, and the constants at each call of a routine,
in an SH-4 program loaded at 0x8C010000.

refs(d, target): every PC-relative long load whose literal is target, and
every BSR, BRA, BT or BF to it, as (pc, kind).

sweep(d, target, lo, hi): one pass in address order from lo to hi. It keeps
what each general register holds where that is a constant, and at every
call of target (JSR or JMP through a register that holds it, BSR or BRA to
it) reports r4 to r7 after the delay slot, as text:

  1c      the constant, set since the last branch target was passed
  1c?     the constant, set before a branch target: another path may differ
  -@ADDR  not a constant; ADDR is the last instruction that wrote it

A word a PC-relative load reads is a literal, not an instruction, and is
passed over. The pass does not follow branches: a value marked ? or - is
read by eye (port_bounds.py holds what bounds each one).
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4dis import dis  # noqa: E402

BASE = 0x8C010000


def refs(d, target):
    out = []
    n = len(d)
    for at in range(0, n - 1, 2):
        op = struct.unpack_from('<H', d, at)[0]
        pc = BASE + at
        if op & 0xf000 == 0xd000:            # mov.l @(disp,PC),Rn
            lit = (pc & ~3) + 4 + (op & 0xff) * 4
            o = lit - BASE
            if 0 <= o <= n - 4 and struct.unpack_from('<I', d, o)[0] == target:
                out.append((pc, 'mov.l lit@%08x,r%d' % (lit, op >> 8 & 15)))
        elif op & 0xf000 in (0xb000, 0xa000):  # bsr / bra
            disp = op & 0xfff
            if disp & 0x800: disp -= 0x1000
            if pc + 4 + disp * 2 == target:
                out.append((pc, 'bsr' if op & 0xf000 == 0xb000 else 'bra'))
        elif op & 0xf000 == 0x8000 and (op >> 8 & 15) in (9, 11, 13, 15):  # bt/bf/bt.s/bf.s
            disp = op & 0xff
            if disp & 0x80: disp -= 0x100
            if pc + 4 + disp * 2 == target:
                out.append((pc, 'bcond'))
    return out


def sweep(d, target, lo, hi, show=(4, 5, 6, 7)):
    # pass 1: branch targets
    labels = set()
    lit = set()
    def mark(at):
        op = struct.unpack_from('<H', d, at - BASE)[0]
        if op >> 12 == 0xd:
            a = (at & ~3) + 4 + (op & 0xff) * 4; lit.add(a); lit.add(a + 2)
        elif op >> 12 == 0x9:
            lit.add(at + 4 + (op & 0xff) * 2)
        elif op >> 8 == 0xc7:
            a = (at & ~3) + 4 + (op & 0xff) * 4; lit.add(a); lit.add(a + 2)
    at = lo
    while at < hi:
        if at in lit:
            at += 2; continue
        mark(at)
        text, info = dis(d, at)
        for k in ('br', 'bra'):
            if k in info: labels.add(info[k])
        at += 2
    val = {}; sure = {}; where = {}
    def reset():
        val.clear(); sure.clear(); where.clear()
    def apply(pc, info):
        if 'set' in info:
            n, v = info['set']; val[n] = v; sure[n] = True; where[n] = pc
        elif 'copy' in info:
            n, m = info['copy']; val[n] = val.get(m); sure[n] = sure.get(m, False); where[n] = pc
        elif 'add' in info:
            n, k = info['add']
            if val.get(n) is not None: val[n] = (val[n] + k) & 0xffffffff
            where[n] = pc
        elif 'ext' in info:
            n, m, low = info['ext']; v = val.get(m)
            if v is not None:
                if low == 12: v &= 0xff
                elif low == 13: v &= 0xffff
                elif low == 14: v = (v & 0xff) - 256 & 0xffffffff if v & 0x80 else v & 0xff
                elif low == 15: v = (v & 0xffff) - 65536 & 0xffffffff if v & 0x8000 else v & 0xffff
            val[n] = v; sure[n] = sure.get(m, False); where[n] = pc
        elif 'shl' in info:
            n, k = info['shl']
            if val.get(n) is not None: val[n] = (val[n] << k) & 0xffffffff
            where[n] = pc
        elif 'addr' in info:
            n, m = info['addr']
            if val.get(n) is not None and val.get(m) is not None: val[n] = (val[n] + val[m]) & 0xffffffff
            else: val[n] = None
            where[n] = pc
        if 'kill' in info:
            n = info['kill']; val[n] = None; where[n] = pc
        if 'kill2' in info:
            n = info['kill2']; val[n] = None; where[n] = pc
    out = []
    at = lo
    while at < hi:
        if at in lit:
            at += 2; continue
        if at in labels:
            for k in list(sure): sure[k] = False
        text, info = dis(d, at)
        call = None
        if 'jsr' in info or 'jmp' in info:
            r = info.get('jsr', info.get('jmp'))
            if val.get(r) == target: call = 'jsr' if 'jsr' in info else 'jmp'
        if info.get('bsr') == target: call = 'bsr'
        if info.get('bra') == target: call = 'bra'
        if 'jsr' in info or 'jmp' in info or 'bsr' in info or 'bra' in info or 'rts' in info or 'bsrf' in info or 'braf' in info:
            # delay slot first
            t2, i2 = dis(d, at + 2)
            apply(at + 2, i2)
            if call:
                row = []
                for r in show:
                    v = val.get(r)
                    row.append(('%x%s' % (v, '' if sure.get(r) else '?')) if v is not None else '-@%08x' % where.get(r, 0))
                out.append((at, call, row))
            if 'jsr' in info or 'bsr' in info or 'bsrf' in info:
                for r in range(0, 8):
                    val[r] = None; where[r] = at
            if 'rts' in info:
                reset()
            elif 'jmp' in info or 'bra' in info or 'braf' in info:
                for k in list(sure): sure[k] = False
            at += 4
            continue
        apply(at, info)
        at += 2
    return out
