#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Indexed calls into the early SDK disc library's driver table.

usage: python3 -I indexed_slots.py <1ST_READ.BIN> <slot> [slot ...]

Finds `mov #slot*4,r0` (or `mov.w` of it) followed within 8 instructions
by `mov.l @(r0,rB),rC` and a `jsr @rC`. Prints addresses only. Loads at
8C010000.
"""
import struct, sys

BASE = 0x8C010000


def writes_r0(o):
    """True for the common forms whose destination is r0."""
    hi, n, lo = o >> 12, (o >> 8) & 15, o & 15
    if n == 0 and hi in (0xE, 0x9, 0xD, 0x7, 0x5):
        return True
    if hi == 6 and n == 0:
        return True
    if (o & 0xFF00) in (0x8400, 0x8500, 0xC400, 0xC500, 0xC600, 0xC700):
        return True
    if hi == 0 and n == 0 and lo in (0xC, 0xD, 0xE, 0x2, 0x9, 0xA):
        return True
    if hi == 3 and n == 0 and lo in (0xC, 0x8, 0xE, 0xA):
        return True
    if hi == 2 and n == 0 and lo in (0x9, 0xA, 0xB):
        return True
    return False


def main():
    data = open(sys.argv[1], 'rb').read()
    code = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
    want = {int(s) * 4: int(s) for s in sys.argv[2:]}
    for i, op in enumerate(code):
        if op & 0xFF00 != 0xE000:  # mov #imm,r0
            continue
        imm = op & 0xFF
        if imm not in want:
            continue
        for k in range(i + 1, min(len(code), i + 9)):
            o = code[k]
            if writes_r0(o):
                break
            if o & 0xF00F == 0x000E:  # mov.l @(r0,Rm),Rn
                rn = (o >> 8) & 15
                for j in range(k + 1, min(len(code), k + 8)):
                    if code[j] == (0x400B | rn << 8):
                        print('slot %d: index at %08X, load at %08X, jsr at %08X' % (
                            want[imm], BASE + i * 2, BASE + k * 2, BASE + j * 2))
                        break
                break


if __name__ == '__main__':
    main()
