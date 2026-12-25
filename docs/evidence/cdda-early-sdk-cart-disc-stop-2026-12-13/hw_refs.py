#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where a program names the on-chip registers the reader's card bus uses.

usage: python3 -I hw_refs.py <1ST_READ.BIN> [label]

Looks for 32-bit literal words that name the SH4 registers the SCI card
reader depends on (SCI, port A, standby control, DMAC, interrupt
priorities), in their P4 and area-7 forms, and for each PC-relative load
of such a word follows the loaded register for up to 16 instructions to
see whether it is used to read or to write, and at which offset.
Prints addresses, register names and counts only. Loads at 8C010000.
"""
import struct, sys

BASE = 0x8C010000

# name, first, last (inclusive) -- P4 addresses
REGS = [
    ('PCTRA', 0xFF80002C, 0xFF80002F), ('PDTRA', 0xFF800030, 0xFF800031),
    ('PCTRB', 0xFF800040, 0xFF800043), ('PDTRB', 0xFF800044, 0xFF800045),
    ('GPIOIC', 0xFF800048, 0xFF800049),
    ('BSC other', 0xFF800000, 0xFF80004F),
    ('FRQCR', 0xFFC00000, 0xFFC00001), ('STBCR', 0xFFC00004, 0xFFC00004),
    ('WTCNT/WTCSR', 0xFFC00008, 0xFFC0000C), ('STBCR2', 0xFFC00010, 0xFFC00010),
    ('IPRA', 0xFFD00004, 0xFFD00005), ('IPRB', 0xFFD00008, 0xFFD00009),
    ('IPRC', 0xFFD0000C, 0xFFD0000D), ('ICR', 0xFFD00000, 0xFFD00001),
    ('TMU', 0xFFD80000, 0xFFD8002F),
    ('SCI', 0xFFE00000, 0xFFE0001F),
    ('SCIF', 0xFFE80000, 0xFFE80027),
    ('DMAC ch0', 0xFFA00000, 0xFFA0000F), ('DMAC ch1', 0xFFA00010, 0xFFA0001F),
    ('DMAC ch2', 0xFFA00020, 0xFFA0002F), ('DMAC ch3', 0xFFA00030, 0xFFA0003F),
    ('DMAOR', 0xFFA00040, 0xFFA00043),
]
# bases a program may load and then use with a displacement
BASES = {0xFF800000: 'BSC base', 0xFFC00000: 'CPG base', 0xFFD00000: 'INTC base',
         0xFFD80000: 'TMU base', 0xFFE00000: 'SCI base', 0xFFE80000: 'SCIF base',
         0xFFA00000: 'DMAC base'}


def name_of(address):
    p4 = address | 0xE0000000 if (address & 0xFF000000) == 0x1F000000 else address
    for name, lo, hi in REGS:
        if lo <= p4 <= hi:
            return name
    if p4 in BASES:
        return BASES[p4]
    return None


def main():
    data = open(sys.argv[1], 'rb').read()
    label = sys.argv[2] if len(sys.argv) > 2 else sys.argv[1]
    code = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
    words = {}
    for o in range(0, len(data) - 3, 2):
        w = struct.unpack_from('<I', data, o)[0]
        if (w & 0xFFF00000) in (0xFF800000, 0xFFC00000, 0xFFD00000, 0xFFD80000 & 0xFFF00000,
                                0xFFE00000, 0xFFA00000, 0x1F800000, 0x1FC00000, 0x1FD00000,
                                0x1FE00000, 0x1FA00000):
            n = name_of(w)
            if n:
                words.setdefault(o + BASE, (w, n))
    print('== %s: %d literal words naming these registers' % (label, len(words)))
    summary = {}
    for i, op in enumerate(code):
        if op & 0xF000 != 0xD000:
            continue
        pc = BASE + i * 2
        at = (pc & ~3) + 4 + (op & 0xFF) * 4
        if at not in words:
            continue
        value, name = words[at]
        reg = (op >> 8) & 15
        uses = []
        for k in range(i + 1, min(len(code), i + 17)):
            o = code[k]
            a = BASE + k * 2
            hi, n_, m_, lo = o >> 12, (o >> 8) & 15, (o >> 4) & 15, o & 15
            # stores: mov.x Rm,@Rn (2nm0/1/2), mov.l Rm,@(disp,Rn) (1nmd), mov.b/w R0,@(disp,Rn) (80nd/81nd)
            if hi == 2 and lo in (0, 1, 2) and n_ == reg:
                uses.append('%08X write.%s' % (a, 'bwl'[lo]))
            elif hi == 1 and n_ == reg:
                uses.append('%08X write.l +%d' % (a, lo * 4))
            elif (o & 0xFF00) in (0x8000, 0x8100) and m_ == reg:
                uses.append('%08X write.%s +%d' % (a, 'bw'[(o >> 8) & 1], lo * (1 + ((o >> 8) & 1))))
            # loads: mov.x @Rm,Rn (6nm0/1/2), mov.l @(disp,Rm),Rn (5nmd), mov.b/w @(disp,Rm),R0 (84md/85md)
            elif hi == 6 and lo in (0, 1, 2) and m_ == reg:
                uses.append('%08X read.%s' % (a, 'bwl'[lo]))
            elif hi == 5 and m_ == reg:
                uses.append('%08X read.l +%d' % (a, lo * 4))
            elif (o & 0xFF00) in (0x8400, 0x8500) and m_ == reg:
                uses.append('%08X read.%s +%d' % (a, 'bw'[(o >> 8) & 1], lo * (1 + ((o >> 8) & 1))))
            # register overwritten (mov #imm,Rn / mov.l @(disp,PC),Rn / mov Rm,Rn) ends the trace
            if (hi == 0xE and n_ == reg) or (hi == 0xD and n_ == reg) or \
               (hi == 6 and lo == 3 and n_ == reg):
                break
            if o in (0x000B,):  # rts
                break
        print('%08X load %08X (%s) into r%d: %s' % (pc, value, name, reg, '; '.join(uses) or 'no direct use seen'))
        summary.setdefault(name, [0, 0, 0])
        summary[name][0] += 1
        summary[name][1] += sum(1 for u in uses if 'write' in u)
        summary[name][2] += sum(1 for u in uses if 'read' in u)
    print('-- summary: register: loads, writes seen, reads seen')
    for name in sorted(summary):
        print('   %s: %d, %d, %d' % (name, *summary[name]))


if __name__ == '__main__':
    main()
