#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Find a program's GD system-call wrappers and who calls them.

usage: python3 -I gd_wrappers.py <1ST_READ.BIN> [function ...]

Prints addresses, function numbers and counts only. The program loads at
8C010000. A wrapper is a routine that loads the literal 8C0000BC (the BIOS
GD vector cell), sets r7 to a small constant and jumps through the cell.
"""
import struct, sys

BASE = 0x8C010000
VECTOR = 0x8C0000BC


def words(data):
    return struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])


def literal_refs(code, data, target):
    """PC-relative mov.l loads of a literal equal to target."""
    refs = []
    for i, op in enumerate(code):
        if op & 0xF000 == 0xD000:
            pc = BASE + i * 2
            at = (pc & ~3) + 4 + (op & 0xFF) * 4
            off = at - BASE
            if 0 <= off <= len(data) - 4 and struct.unpack_from('<I', data, off)[0] == target:
                refs.append((pc, (op >> 8) & 15))
    return refs


def wrapper_at(code, data, pc):
    """From a load of the vector cell: r7 and r6 as the wrapper sets them.

    The early SDK's shape: mov #n,r6 / mov.l literal,r7 / mov.l cell,r0 /
    mov.l @r0,r0 / jmp @r0 / nop. Later SDKs set r7 with mov #n,r7."""
    i = (pc - BASE) // 2
    r7 = r6 = None
    entry = pc
    for k in range(max(0, i - 3), i):
        op = code[k]
        at = BASE + k * 2
        if op & 0xFF00 == 0xE700:
            r7 = op & 0xFF
            entry = min(entry, at)
        elif op & 0xFF00 == 0xD700:
            lit = (at & ~3) + 4 + (op & 0xFF) * 4 - BASE
            r7 = struct.unpack_from('<I', data, lit)[0]
            entry = min(entry, at)
        elif op & 0xFF00 == 0xE600:
            r6 = op & 0xFF
            entry = min(entry, at)
    jumped = any(code[k] & 0xF0FF == 0x402B for k in range(i, min(len(code), i + 4)))
    for k in range(i, min(len(code), i + 5)):
        op = code[k]
        if op & 0xFF00 == 0xE700 and r7 is None:
            r7 = op & 0xFF
        if op & 0xFF00 == 0xE600 and r6 is None:
            r6 = op & 0xFF
    return r7, r6, jumped, entry


def callers(code, data, target):
    out = []
    for i, op in enumerate(code):
        pc = BASE + i * 2
        if op & 0xF000 == 0xB000:  # bsr
            d = op & 0xFFF
            if d & 0x800:
                d -= 0x1000
            if pc + 4 + d * 2 == target:
                out.append((pc, 'bsr'))
    for pc, reg in literal_refs(code, data, target):
        out.append((pc, 'load r%d' % reg))
    return out


def main():
    data = open(sys.argv[1], 'rb').read()
    want = [int(x, 0) for x in sys.argv[2:]]
    code = words(data)
    refs = literal_refs(code, data, VECTOR)
    print('bytes %d, loads of the GD vector cell: %d' % (len(data), len(refs)))
    table = {}
    for pc, reg in refs:
        r7, r6, jumped, entry = wrapper_at(code, data, pc)
        table.setdefault(r7, []).append((entry, pc, r6, jumped))
    for r7 in sorted(table, key=lambda v: -1 if v is None else v):
        for entry, pc, r6, jumped in table[r7]:
            print('function %s: wrapper %08X (r6 %s, jump %s)' % (
                r7, entry, 'FF' if r6 == 255 else r6, jumped))
            if r7 in want:
                for cpc, kind in callers(code, data, entry):
                    print('    caller %08X (%s)' % (cpc, kind))


if __name__ == '__main__':
    main()
