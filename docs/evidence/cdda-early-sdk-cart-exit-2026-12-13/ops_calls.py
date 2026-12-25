#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Call sites of the early SDK disc library's driver table, by slot.

usage: python3 -I ops_calls.py <1ST_READ.BIN> <table address>

The disc library keeps a pointer to its driver table at +12 of its work
area and calls a slot as:
    mov.l @(12,rA),rB ... mov.l @(slot*4,rB),rC ... jsr @rC
Prints the table's slots with the GD function or command each routine
uses, and the addresses of the call sites per slot. Addresses and counts
only. The program loads at 8C010000.
"""
import struct, sys

BASE = 0x8C010000
VECTOR = 0x8C0000BC


def u32(data, address):
    return struct.unpack_from('<I', data, address - BASE)[0]


def wrappers(data, code):
    """entry address -> (function, r6) for the system-call wrappers."""
    out = {}
    for i, op in enumerate(code):
        if op & 0xF000 != 0xD000:
            continue
        pc = BASE + i * 2
        at = (pc & ~3) + 4 + (op & 0xFF) * 4
        if not BASE <= at <= BASE + len(data) - 4 or u32(data, at) != VECTOR:
            continue
        r7 = r6 = None
        entry = pc
        for k in range(max(0, i - 3), i):
            o = code[k]
            a = BASE + k * 2
            if o & 0xFF00 == 0xD700:
                r7 = u32(data, (a & ~3) + 4 + (o & 0xFF) * 4)
                entry = min(entry, a)
            elif o & 0xFF00 == 0xE700:
                r7 = o & 0xFF
                entry = min(entry, a)
            elif o & 0xFF00 == 0xE600:
                r6 = o & 0xFF
                entry = min(entry, a)
        out[entry] = (r7, r6)
    return out


def describe(data, code, wrap, start, limit=96):
    """What a table routine does: the wrappers it calls and r4 constants."""
    notes = []
    i = (start - BASE) // 2
    last_r4 = None
    for k in range(i, min(len(code), i + limit)):
        op = code[k]
        pc = BASE + k * 2
        if op & 0xFF00 == 0xE400:
            last_r4 = op & 0xFF
        if op & 0xF000 == 0xD000:
            at = (pc & ~3) + 4 + (op & 0xFF) * 4
            if BASE <= at <= BASE + len(data) - 4:
                value = u32(data, at)
                if value in wrap:
                    fn, r6 = wrap[value]
                    # r4 may be set in the jsr's delay slot
                    for j in range(k + 1, min(len(code), k + 8)):
                        if code[j] & 0xF0FF == 0x400B:
                            if code[j + 1] & 0xFF00 == 0xE400:
                                last_r4 = code[j + 1] & 0xFF
                            break
                    if fn == 0:
                        notes.append('function 0 command %s' % last_r4)
                    else:
                        notes.append('function %d' % fn)
        if op == 0x000B and k > i:  # rts: the routine's end
            break
    return ', '.join(notes) or '-'


def main():
    data = open(sys.argv[1], 'rb').read()
    table = int(sys.argv[2], 16)
    code = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
    wrap = wrappers(data, code)
    slots = []
    for n in range(24):
        value = u32(data, table + n * 4)
        if not BASE <= value < BASE + len(data):
            break
        slots.append(value)
    sites = {}
    for i, op in enumerate(code):
        # mov.l @(12,rA),rB
        if op & 0xF00F != 0x5003:
            continue
        rb = (op >> 8) & 15
        for k in range(i + 1, min(len(code), i + 5)):
            o = code[k]
            if o & 0xF000 == 0x5000 and (o >> 4) & 15 == rb:
                rc = (o >> 8) & 15
                slot = o & 15
                for j in range(k + 1, min(len(code), k + 5)):
                    if code[j] == (0x400B | rc << 8):
                        sites.setdefault(slot, []).append(BASE + j * 2)
                        break
                break
    for n, value in enumerate(slots):
        where = sites.get(n, [])
        print('slot %2d (+%2d) %08X: %-34s call sites %d%s' % (
            n, n * 4, value, describe(data, code, wrap, value), len(where),
            ''.join(' %08X' % a for a in where)))


if __name__ == '__main__':
    main()
