#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where a program names an address: literal words and the loads of them.

usage: python3 -I refs.py <1ST_READ.BIN> <address> [address ...]
Prints addresses only. The program loads at 8C010000.
"""
import struct, sys

BASE = 0x8C010000


def main():
    data = open(sys.argv[1], 'rb').read()
    code = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
    for text in sys.argv[2:]:
        target = int(text, 16)
        lits = [BASE + o for o in range(0, len(data) - 3, 2)
                if struct.unpack_from('<I', data, o)[0] == target]
        print('%08X: literal words at %s' % (target, ' '.join('%08X' % a for a in lits) or 'none'))
        for i, op in enumerate(code):
            pc = BASE + i * 2
            if op & 0xF000 == 0xD000:
                at = (pc & ~3) + 4 + (op & 0xFF) * 4
                if at in lits:
                    print('    load at %08X into r%d' % (pc, (op >> 8) & 15))
            if op & 0xF000 in (0xB000, 0xA000):
                d = op & 0xFFF
                if d & 0x800:
                    d -= 0x1000
                if pc + 4 + d * 2 == target:
                    print('    %s at %08X' % ('bsr' if op & 0xF000 == 0xB000 else 'bra', pc))


if __name__ == '__main__':
    main()
