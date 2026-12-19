# SPDX-License-Identifier: GPL-3.0-only
"""Viva Rock Vegas: the words that place its stack, its sections and its pool.

Usage: python3 -I ram_map.py IP.BIN 1ST_READ.BIN OUT.txt

Reads both files in place (IP.BIN at 8C008000, the program at 8C010000) and
writes addresses, values and counts only. It prints:
  - every PC-relative long load in bootstrap 2 (8C00E000-8C00E100) that sets
    r15 or feeds 'ldc rN,vbr', with the literal's address and value;
  - the crt0 section table (8C042AA0-8C042AC4);
  - the pool's RAM-end literal (8C0B15FC), each load that reads it, and the
    pool that follows from it, today and with 0CFF0000;
  - how many aligned words in the program name each RAM region."""
import struct
import sys

IP_BASE, EXE_BASE = 0x8C008000, 0x8C010000


def u32(b, o):
    return struct.unpack_from("<I", b, o)[0]


def h16(b, o):
    return struct.unpack_from("<H", b, o)[0]


def lit_long(pc, op):
    return ((pc & ~3) + 4) + (op & 255) * 4


def main():
    ip = open(sys.argv[1], "rb").read()
    ex = open(sys.argv[2], "rb").read()
    out = open(sys.argv[3], "w")
    w = out.write

    w("== bootstrap 2: long loads into a register that then sets r15 or VBR\n")
    for pc in range(0x8C00E000, 0x8C00E100, 2):
        op = h16(ip, pc - IP_BASE)
        if op >> 12 != 0xD:
            continue
        n = (op >> 8) & 15
        a = lit_long(pc, op)
        val = u32(ip, a - IP_BASE)
        nxt = h16(ip, pc + 2 - IP_BASE)
        use = None
        if nxt == 0x6F03 | (n << 4):  # mov rN,r15
            use = "r15"
        elif nxt == 0x400E | (n << 8) | 0x20:  # ldc rN,vbr
            use = "vbr"
        if use:
            w("  %08x loads @%08x = %08x, then sets %s\n" % (pc, a, val, use))

    w("== crt0 section table 8C042AA0-8C042AC4\n  ")
    w(" ".join("%08x" % u32(ex, a - EXE_BASE) for a in range(0x8C042AA0, 0x8C042AC8, 4)))
    w("\n")

    lit = 0x8C0B15FC
    w("== the pool's RAM-end literal @%08x = %08x\n" % (lit, u32(ex, lit - EXE_BASE)))
    readers = []
    for o in range(0, len(ex) - 1, 2):
        op = h16(ex, o)
        if op >> 12 == 0xD and lit_long(EXE_BASE + o, op) == lit:
            readers.append(EXE_BASE + o)
    w("  long loads that read it: %d (%s)\n" % (len(readers), " ".join("%08x" % r for r in readers)))
    bss_end = 0x8C20B4C0  # the section table's last word: the end crt0 clears
    for ram_end in (0x0D000000, 0x0CFF0000):
        r4 = (bss_end | 0x80000000) & ~31
        r5 = ((bss_end & 0xE0000000) | ram_end) - 32 - r4
        w("  with %08x: pool begin %08x bytes %08x end %08x\n" % (ram_end, r4 + 32, r5, r4 + 32 + r5))

    regions = [
        ("firmware 8C000000-8C003FFF", 0x0C000000, 0x0C004000),
        ("readers' low area 8C004000-8C007FFF", 0x0C004000, 0x0C008000),
        ("IP area 8C008000-8C00F3FF", 0x0C008000, 0x0C00F400),
        ("VBR area 8C00F400-8C00FFFF", 0x0C00F400, 0x0C010000),
        ("program file 8C010000-8C19212B", 0x0C010000, 0x0C19212C),
        ("cleared by init 8C19212C-8C1AB707", 0x0C19212C, 0x0C1AB708),
        ("cleared by crt0 8C1AB708-8C20B4BF", 0x0C1AB708, 0x0C20B4C0),
        ("pool 8C20B4E0-8CFEFFFF", 0x0C20B4E0, 0x0CFF0000),
        ("top window 8CFF0000-8CFFFFFF", 0x0CFF0000, 0x0D000000),
    ]
    counts = {r[0]: [0, 0] for r in regions}
    for o in range(0, len(ex) - 3, 4):
        v = u32(ex, o)
        if v >> 29 not in (0, 4, 5):  # physical, P1 or P2
            continue
        p = v & 0x1FFFFFFF
        for name, lo, hi in regions:
            if lo <= p < hi:
                counts[name][0] += 1
                if p == lo:
                    counts[name][1] += 1
    w("== aligned program words that name each region (physical, P1 or P2 alias)\n")
    for name, lo, hi in regions:
        w("  %-40s %6d words, %d of them its first byte\n" % (name, counts[name][0], counts[name][1]))
    out.close()


if __name__ == "__main__":
    main()
