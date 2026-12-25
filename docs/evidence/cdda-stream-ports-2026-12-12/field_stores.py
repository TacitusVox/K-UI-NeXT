#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""List the stores a program makes through r0 while r0 holds one constant.

    python3 -I field_stores.py PROGRAM CONSTANT

The compiler reaches a structure field beyond 15 bytes with
`mov #CONSTANT,r0` and an r0-indexed move.  From every such load this
walks forward until r0 is given another value or the code leaves the
line, and prints each r0-indexed store and each r0-indexed load.  It
prints addresses and opcode words only.
"""
import hashlib
import struct
import sys

BASE = 0x8C010000


def r0_written(op):
    top = op >> 12
    if top == 0xE and (op >> 8) & 15 == 0:          # mov #imm,r0
        return True
    if top in (0x9, 0xD) and (op >> 8) & 15 == 0:   # mov.w/l @(disp,pc),r0
        return True
    if op >> 8 == 0xC7:                             # mova
        return True
    if top == 0x6 and (op >> 8) & 15 == 0:          # mov/extu/exts ... ,r0
        return True
    if top == 0x7 and (op >> 8) & 15 == 0:          # add #imm,r0
        return True
    if top == 0x5 and (op >> 8) & 15 == 0:          # mov.l @(disp,rm),r0
        return True
    if op >> 8 in (0x84, 0x85, 0xC4, 0xC5, 0xC6):   # mov.b/w @(disp,rm),r0; gbr loads
        return True
    if op >> 8 in (0xC9, 0xCA, 0xCB):               # and/xor/or #imm,r0
        return True
    if top == 0x0 and (op >> 8) & 15 == 0 and op & 15 in (0xC, 0xD, 0xE, 0xA, 0x2, 0x9):
        return True                                 # indexed loads, sts, stc, movt to r0
    if top in (0x2, 0x3) and (op >> 8) & 15 == 0 and op & 15 in (0x9, 0xA, 0xB, 0xC, 0x8, 0xE, 0xF):
        return top == 0x3 or op & 15 in (0x9, 0xA, 0xB)
    if top == 0x4 and (op >> 8) & 15 == 0:
        return op & 0xFF not in (0x0B, 0x2B, 0x0E, 0x1E, 0x0A, 0x1A, 0x2A, 0x5A, 0x6A, 0x22, 0x15, 0x11)
    return False


def leaves(op):
    return (op in (0x000B, 0x002B) or op >> 12 in (0xA, 0xB)
            or op & 0xF0FF in (0x400B, 0x402B, 0x0003, 0x0023))


def main():
    data = open(sys.argv[1], "rb").read()
    constant = int(sys.argv[2], 0) & 0xFF
    print("input sha256 %s bytes %d" % (hashlib.sha256(data).hexdigest(), len(data)))
    words = struct.unpack_from("<%dH" % (len(data) // 2), data)
    loads = stores = sites = 0
    for i, op in enumerate(words):
        if op != 0xE000 | constant:
            continue
        sites += 1
        line = []
        stop = None
        for j in range(i + 1, min(i + 40, len(words))):
            w = words[j]
            if w >> 12 == 0 and w & 15 in (4, 5, 6):
                line.append("store %08x %04x (%s r%d,@(r0,r%d))" % (
                    BASE + 2 * j, w, ("mov.b", "mov.w", "mov.l")[(w & 15) - 4],
                    (w >> 4) & 15, (w >> 8) & 15))
                stores += 1
            elif w >> 12 == 0 and w & 15 in (0xC, 0xD, 0xE):
                line.append("load  %08x %04x (%s @(r0,r%d),r%d)" % (
                    BASE + 2 * j, w, ("mov.b", "mov.w", "mov.l")[(w & 15) - 0xC],
                    (w >> 4) & 15, (w >> 8) & 15))
                loads += 1
                if (w >> 8) & 15 == 0:
                    stop = j
                    break
            if r0_written(w):
                stop = j
                break
            if leaves(w):
                # the delay slot still runs with this r0
                if j + 1 < len(words):
                    d = words[j + 1]
                    if d >> 12 == 0 and d & 15 in (4, 5, 6):
                        line.append("store %08x %04x (delay slot)" % (BASE + 2 * j + 2, d))
                        stores += 1
                stop = j
                break
        print("mov #%d,r0 at %08x: %s" % (constant, BASE + 2 * i,
                                         "; ".join(line) if line else "no indexed use on the line"))
    print("%d loads of the constant, %d indexed stores, %d indexed loads" % (sites, stores, loads))


if __name__ == "__main__":
    main()
