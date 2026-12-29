#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""calls.py NAME FUNCTION [FUNCTION..] : every call or jump to a function through a constant, a bsr or a bra, with the constants
in r4, r5 and r6 where a straight-line reading knows them ("-" where it does not). (B2_CORPUS as in prog.py)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prog import P


def target(w):
    """the register an instruction writes, or None"""
    n, hi, lo = w >> 8 & 15, w >> 12, w & 15
    if hi in (5, 6, 7, 9, 13, 14):
        return n
    if (hi == 12 and 4 <= n <= 11) or (hi == 8 and n in (4, 5)):
        return 0
    if hi == 3 and lo not in (0, 2, 3, 4, 6, 7) or hi == 2 and lo in (9, 10, 11, 13, 14, 15):
        return n
    if hi == 0 and (lo in (2, 10, 12, 13, 14) or w & 255 == 0x29):
        return n
    if hi == 4 and w & 255 in (0, 1, 4, 5, 8, 9, 0x10, 0x18, 0x19, 0x20, 0x21, 0x24, 0x25, 0x28, 0x29):
        return n
    return None


def step(p, a, val):
    """one instruction's effect on the known constants"""
    w = p.r16(a)
    n = target(w)
    if n is None:
        return
    hi, v = w >> 12, None
    if hi == 13:
        l = (a & ~3) + 4 + 4 * (w & 255)
        v = p.r32(l) if l + 4 <= p.end else None
    elif hi == 9:
        l = a + 4 + 2 * (w & 255)
        v = (p.r16(l) ^ 0x8000) - 0x8000 if l + 2 <= p.end else None
    elif hi == 14:
        v = (w & 255 ^ 128) - 128
    elif hi == 6 and w & 15 == 3:
        v = val.get(w >> 4 & 15)
    elif hi == 7 and n in val:
        v = val[n] + (w & 255 ^ 128) - 128
    elif hi == 4 and n in val and w & 255 in (0, 8, 0x18, 0x28):
        v = val[n] << {0: 1, 8: 2, 0x18: 8, 0x28: 16}[w & 255]
    if v is None:
        val.pop(n, None)
    else:
        val[n] = v & 0xFFFFFFFF


def calls(p, wanted):
    out, val, a = [], {}, p.base
    while a < p.end - 3:
        w = p.r16(a)
        t = None
        if w >> 12 == 4 and w & 255 in (0x0B, 0x2B):
            t, kind = val.get(w >> 8 & 15), "call" if w & 255 == 0x0B else "jump"
        elif w >> 12 in (10, 11):
            t, kind = a + 4 + 2 * ((w & 0xFFF ^ 0x800) - 0x800), "jump" if w >> 12 == 10 else "call"
        else:
            step(p, a, val)
            a += 2
            continue
        step(p, a + 2, val)                                         # the delay slot
        if t is not None and t & 0x1FFFFFFF in wanted:
            out.append((a, t, kind, [val.get(r) for r in (4, 5, 6)]))
        if kind == "call":
            for r in range(8):
                val.pop(r, None)
        a += 4
    return out


if __name__ == "__main__":
    p = P(sys.argv[1])
    for f in sys.argv[2:]:
        found = calls(p, {int(f, 16) & 0x1FFFFFFF})
        print("%s: %d calls" % (f, len(found)))
        for a, _, kind, args in found:
            print("  %08x %s (%s)" % (a, kind, ", ".join("%x" % v if v is not None else "-" for v in args)))
