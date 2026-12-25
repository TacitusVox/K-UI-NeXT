#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""lock_uses.py PROGRAM LOCK_CELL(hex) : how a program uses the controller library's lock pointer.
Every load of the cell's address is followed for up to 24 instructions: the instruction that uses the register, and what
the pointer read through it is used for. Also every other word that names the cell or the byte behind it. Counts, addresses
and kinds only."""
import collections, struct, sys
b = open(sys.argv[1], "rb").read(); base = 0x8C010000; cell = int(sys.argv[2], 16); n = len(b)
u16 = lambda o: struct.unpack_from("<H", b, o)[0]
u32 = lambda o: struct.unpack_from("<I", b, o)[0]
ph = lambda a: a & 0x1FFFFFFF
first = u32(cell - base)
words = {name: [base + o for o in range(0, n - 3) if ph(u32(o)) == ph(a) and u32(o) >> 29 in (0, 4, 5, 6)]
         for name, a in (("cell", cell), ("byte", cell + 4))}
print("cell %08X holds %08X in the file; words naming the cell %d (unaligned %d), naming the byte %s" % (
    cell, first, len(words["cell"]), sum(1 for a in words["cell"] if a & 3), ", ".join("%08X" % a for a in words["byte"]) or "none"))
kinds = collections.Counter(); odd = []
for o in range(0, n - 1, 2):
    c = u16(o)
    if c & 0xF000 != 0xD000: continue
    slot = ((base + o + 4) & ~3) + 4 * (c & 255)
    if slot - base + 4 > n or ph(u32(slot - base)) != ph(cell): continue
    r = c >> 8 & 15; got = None; use = "no use found"
    for k in range(o + 2, min(n - 1, o + 50), 2):
        e = u16(k)
        if got is None:
            if e & 0xF0FF == (0x6002 | r << 4) & 0xF0FF and e & 0x00F0 == r << 4:      # MOV.L @Rr,Rn
                got = e >> 8 & 15; continue
            if e & 0xFF00 == 0x2000 | r << 8 and e & 15 == 2: use = "stores the pointer"; break
            if e == 0x401B | r << 8: use = "TAS on the cell itself"; break
        else:
            if e == 0x401B | got << 8: use = "TAS.B through the pointer"; break
            if e & 0xFF0F == 0x2000 | got << 8 | (e & 15) and e & 15 in (0, 1, 2) and e & 0xF000 == 0x2000 and e >> 8 & 15 == got:
                use = "MOV.%s to the byte through the pointer" % "BWL"[e & 15]; break
            if e & 0xF00F == 0x200B and got in (e >> 8 & 15, e >> 4 & 15): use = "ORs the pointer and stores it back"; break
            if e & 0xF00F in (0x6000, 0x6001, 0x6002) and e >> 4 & 15 == got: use = "reads the byte through the pointer"; break
    kinds[use] += 1
    if use in ("no use found", "TAS on the cell itself") or "OR" in use or use == "stores the pointer": odd.append("%08X" % (base + o))
for k, v in kinds.most_common(): print("  %3d %s" % (v, k))
if odd: print("  of these, not a lock or a release: " + ", ".join(odd))
