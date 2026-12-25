# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack spec: bootstrap 2's stack word, who reads it, and the pool word.

Usage: python3 -I boot2.py STUDY_DIR IP.BIN 1ST_READ.BIN OUT.txt
STUDY_DIR is docs/evidence/cdda-viva-stack-study-2026-12-19 (its sh4.py).

Reads both files in place (IP.BIN at 8C008000, the program at 8C010000).
Writes addresses, values that are addresses or sizes, and counts. No
instruction encodings are written."""
import hashlib
import struct
import sys
import zlib

IP, EXE = 0x8C008000, 0x8C010000
LIT, OLD, NEW = 0x8C00E0BC, 0x8C00F400, 0x8D000000
VBR_LIT = 0x8C00E0C8
POOL_LIT = 0x8C0B15FC


def u32(b, o):
    return struct.unpack_from("<I", b, o)[0]


def h16(b, o):
    return struct.unpack_from("<H", b, o)[0]


def canon(a):
    return ((a & 0x1FFFFFFF) | 0x80000000) & 0xFFFFFFFF


def uses_r15(op):
    """Any instruction form with Rn or Rm = r15, except the constant forms
    whose fields are not registers (branches, #imm with R0, PC-relative)."""
    hi = op >> 12
    if hi in (0x8, 0x9, 0xA, 0xB, 0xC, 0xE, 0xD, 0x7):
        if hi in (0x9, 0xD, 0xE, 0x7):
            return ((op >> 8) & 15) == 15
        return False
    return ((op >> 8) & 15) == 15 or ((op >> 4) & 15) == 15


def main():
    sys.path.insert(0, sys.argv[1])
    import sh4
    ip = open(sys.argv[2], "rb").read()
    ex = open(sys.argv[3], "rb").read()
    out = open(sys.argv[4], "w")
    w = out.write
    w("IP.BIN %d bytes sha256 %s\n" % (len(ip), hashlib.sha256(ip).hexdigest()))
    w("1ST_READ.BIN %d bytes sha256 %s crc32 %08X\n"
      % (len(ex), hashlib.sha256(ex).hexdigest(), zlib.crc32(ex) & 0xFFFFFFFF))

    # 0. The IP header fields the memory-fit row's identity reads.
    w("IP product %r version %r area slots %r\n"
      % (ip[0x40:0x4A].decode("ascii", "replace"), ip[0x4A:0x50].decode("ascii", "replace"),
         ip[0x30:0x33].decode("ascii", "replace")))
    img = sh4.Image(sys.argv[2], base=IP)
    # 1. Every PC-relative long load in IP.BIN, and those that read the word.
    readers = []
    for pc in range(IP, IP + len(ip), 2):
        op = h16(ip, pc - IP)
        if op >> 12 == 0xD and ((pc & ~3) + 4 + (op & 255) * 4) == LIT:
            readers.append(pc)
    w("\n== the stack word %08x\n" % LIT)
    w("  value %08x; long loads in IP.BIN that read it: %d (%s)\n"
      % (u32(ip, LIT - IP), len(readers), " ".join("%08x" % r for r in readers)))
    for pc in readers:
        n = (h16(ip, pc - IP) >> 8) & 15
        nxt = h16(ip, pc + 2 - IP)
        w("  %08x loads r%d; the next instruction moves r%d to r15: %s\n"
          % (pc, n, n, nxt == (0x6F03 | (n << 4))))
    w("  VBR word %08x value %08x (unchanged by the edit)\n" % (VBR_LIT, u32(ip, VBR_LIT - IP)))
    words = [a for a in range(IP, IP + len(ip), 4) if canon(u32(ip, a - IP)) == canon(LIT)]
    w("  aligned IP.BIN words that name %08x (any alias): %d\n" % (LIT, len(words)))

    # 2. From the r15 write to the program's entry: straight-line code.
    w("\n== bootstrap 2 after the r15 write\n")
    start = readers[0] + 4 if readers else None
    pc, steps, r15 = start, 0, 0
    calls, entry_call = [], None
    while pc is not None and steps < 32:
        i = sh4.decode(img, pc)
        steps += 1
        if uses_r15(i.op):
            r15 += 1
        if i.kind in ("jsr", "jmp", "bsr", "bsrf", "braf", "bra", "rts", "rte"):
            calls.append((pc, i.kind))
            d = sh4.decode(img, pc + 2)
            steps += 1
            if uses_r15(d.op):
                r15 += 1
            break
        pc += 2
    w("  from %08x: %d instructions to the first transfer (with its delay slot)\n" % (start, steps))
    w("  instructions naming r15 there: %d\n" % r15)
    for pc, kind in calls:
        w("  first transfer: %s at %08x\n" % (kind, pc))
    # The transfer's register: loaded through a literal that holds a pointer
    # to the entry word (bootstrap 2's own table at 8C00E004).
    tbl = 0x8C00E004
    w("  the entry word at %08x: %08x (the program's entry, P2)\n" % (tbl, u32(ip, tbl - IP)))
    lits = [pc for pc in range(start, calls[0][0], 2)
            if h16(ip, pc - IP) >> 12 == 0xD and canon(u32(ip, ((pc & ~3) + 4 + (h16(ip, pc - IP) & 255) * 4) - IP)) == canon(tbl)]
    w("  long loads of a pointer to that word between the r15 write and the transfer: %d\n" % len(lits))

    # 3. The program: words that name bootstrap 2 and the VBR area.
    w("\n== program words that name 8C00E000-8C00FFFF (aligned, any alias)\n")
    hits = {}
    for o in range(0, len(ex) - 3, 4):
        v = u32(ex, o)
        c = canon(v)
        if 0x8C00E000 <= c < 0x8C010000 and (v >> 29) in (0, 4, 5):
            hits.setdefault(c, []).append(EXE + o)
    for c in sorted(hits):
        w("  %08x named %d times (at %s)\n" % (c, len(hits[c]), " ".join("%08x" % a for a in hits[c][:6])))
    w("  names of %08x: %d\n" % (LIT, len(hits.get(LIT, []))))

    # 3b. Program loads into r15 from a literal in 8C00C000-8C00FFFF.
    w("\n== program loads into r15 from a literal naming 8C00C000-8C00FFFF\n")
    pimg = sh4.Image(sys.argv[3])
    for pc in range(EXE, EXE + len(ex), 2):
        op = h16(ex, pc - EXE)
        if (op & 0xFF00) != 0xDF00:
            continue
        lit = (pc & ~3) + 4 + (op & 255) * 4
        if lit >= EXE + len(ex):
            continue
        val = canon(u32(ex, lit - EXE))
        if not 0x8C00C000 <= val < 0x8C010000:
            continue
        pad = 0
        while pc - 2 * (pad + 1) >= EXE and h16(ex, pc - 2 * (pad + 1) - EXE) == 0:
            pad += 1
        named = sum(1 for o in range(0, len(ex) - 3, 4) if canon(u32(ex, o)) == canon(pc))
        branches = 0
        for q in range(EXE, EXE + len(ex), 2):
            i = sh4.decode(pimg, q)
            if i is not None and i.target == pc:
                branches += 1
        w("  %08x sets r15 to %08x; zero halfwords just before it: %d; words naming it: %d; "
          "branches to it: %d\n" % (pc, val, pad, named, branches))

    # 4. The pool word.
    w("\n== the pool's RAM-end word %08x\n" % POOL_LIT)
    v = u32(ex, POOL_LIT - EXE)
    w("  value %08x; its halfwords: low %04x at %08x, high %04x at %08x (file offset %06x)\n"
      % (v, v & 0xFFFF, POOL_LIT, v >> 16, POOL_LIT + 2, POOL_LIT + 2 - EXE))
    w("  after the edit: %08x (one halfword changes: %04x -> %04x)\n" % (0x0CFF0000, v >> 16, 0x0CFF))
    lo = [pc for pc in range(EXE, EXE + len(ex), 2)
          if h16(ex, pc - EXE) >> 12 == 0xD and ((pc & ~3) + 4 + (h16(ex, pc - EXE) & 255) * 4) == POOL_LIT]
    w("  long loads that read it: %d (%s)\n" % (len(lo), " ".join("%08x" % a for a in lo)))
    w("  aligned program words naming %08x: %d\n"
      % (POOL_LIT, sum(1 for o in range(0, len(ex) - 3, 4) if canon(u32(ex, o)) == POOL_LIT)))
    for name, off in (("start row load", 0x8C0B1480), ("start row JSR", 0x8C0B14D0), ("slot", 0x8C0B15E0)):
        w("  replay's Viva word %s at %08x: distinct from the pool word: %s\n"
          % (name, off, not (off <= POOL_LIT + 2 < off + 4)))
    w("  initializer code hashed by the stage (code_sha): %08x + 0x270, ends %08x; pool word inside: %s\n"
      % (0x8C036B4C, 0x8C036B4C + 0x270, 0x8C036B4C <= POOL_LIT < 0x8C036B4C + 0x270))
    out.close()


if __name__ == "__main__":
    main()
