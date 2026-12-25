#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The two rows and the six halfwords of the V-Rally spec, taken from the programs in place.

usage: rows.py CORPUS header   > arena rows for the launch-record tool (kept in scratch)
       rows.py CORPUS check    > outputs/rows.txt

check: for each program, its size, CRC-32 and SHA-256, its disc's product, version and area
letters, every halfword of the memory-fit row as the program holds it, the CRC-32 of the
edited program, and that the arena row's call has the shape round B1's proof asks for.
"""
import hashlib
import os
import struct
import sys
import zlib

BASE = 0x8C010000
G = {
    "1314": dict(folder="1314-T15110N-TEST-DRIVE-V-RALLY", name="Test Drive V-Rally", area="U", slot=1,
                 load=0x8C0B32A2, literal=0x8C0B3388, target=0x8C20C484, arena=0x8C35FA80,
                 fit=[(0x0ADE54, 0xE47A, 0xE421), (0x0ADE74, 0xA100, 0x1100), (0x0ADE76, 0x0007, 0x0002),
                      (0x23CD2C, 0xFA80, 0x6A80), (0x23CD2E, 0x8C35, 0x8C3A), (0x0A9CD0, 0xE040, 0xE03E)]),
    "1393": dict(folder="1393-T15105D-50-V-RALLY-2-EXPERT-EDITION", name="V-Rally 2 Expert Edition", area="E", slot=2,
                 load=0x8C0B2C72, literal=0x8C0B2D58, target=0x8C20BE44, arena=0x8C35F360,
                 fit=[(0x0AD880, 0xE47A, 0xE421), (0x0AD8A0, 0xA100, 0x1100), (0x0AD8A2, 0x0007, 0x0002),
                      (0x23C6EC, 0xF360, 0x6360), (0x23C6EE, 0x8C35, 0x8C3A), (0x0A96FC, 0xE040, 0xE03E)]),
}
LEASE = 0x47000


def program(corpus, key):
    return open(os.path.join(corpus, "games", G[key]["folder"], "1ST_READ.BIN"), "rb").read()


def edited(data, key):
    out = bytearray(data)
    for at, old, new in G[key]["fit"]:
        assert struct.unpack_from("<H", data, at)[0] == old, "halfword at %06X" % at
        struct.pack_into("<H", out, at, new)
    return bytes(out)


def header(corpus):
    rows = []
    for key in sorted(G):
        g, data = G[key], program(corpus, key)
        rows.append("    {%du,{%s},UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x)}" % (
            len(data), ",".join("0x%02x" % x for x in hashlib.sha256(data).digest()), g["load"], g["load"] + 2,
            g["literal"], g["target"], g["arena"], LEASE))
    print("#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n" + ", \\\n".join(rows))


def check(corpus):
    for key in sorted(G):
        g, data = G[key], program(corpus, key)
        ip = open(os.path.join(corpus, "games", g["folder"], "IP.BIN"), "rb").read()
        product, version, area = ip[0x40:0x4A].decode("ascii"), ip[0x4A:0x50].decode("ascii"), chr(ip[0x30 + g["slot"]])
        assert area == g["area"]
        print("== %s %s (%s): product %r version %r" % (key, g["name"], area, product, version))
        print("program %d bytes, CRC-32 %08X" % (len(data), zlib.crc32(data)))
        print("SHA-256 %s" % hashlib.sha256(data).hexdigest())
        ends = [i for i in range(0, len(data) - 3, 4) if struct.unpack_from("<I", data, i)[0] & 0x1FFFFFFF == g["arena"] & 0x1FFFFFFF]
        for at, old, new in g["fit"]:
            print("  file %06X (%08X): holds %04X, becomes %04X" % (at, BASE + at, old, new))
        new = edited(data, key)
        moved = [i for i in range(len(data)) if data[i] != new[i]]
        print("edited program CRC-32 %08X, %d bytes differ, all in the six halfwords: %s" % (
            zlib.crc32(new), len(moved), all(any(a <= i < a + 2 for a, _, _ in g["fit"]) for i in moved)))
        # the call: MOV.L @(disp,PC),R3 / JSR @R3 / NOP, literal as the row says, one consumer, no word naming it
        off = g["load"] - BASE
        mov, jsr, nop = struct.unpack_from("<HHH", data, off)
        reg = mov >> 8 & 15
        slot = (g["load"] + 4 & ~3) + (mov & 255) * 4
        value = struct.unpack_from("<I", data, slot - BASE)[0]
        consumers = [BASE + i for i in range(max(0, slot - BASE - 1024) & ~1, slot - BASE, 2)
                     if struct.unpack_from("<H", data, i)[0] >> 12 == 13 and
                     (BASE + i + 4 & ~3) + (struct.unpack_from("<H", data, i)[0] & 255) * 4 == slot]
        named = [i for i in range(0, len(data) - 3, 4) if struct.unpack_from("<I", data, i)[0] & 0x1FFFFFFF == slot & 0x1FFFFFFF]
        print("call %08X: load %s, call %s, delay slot %s; literal %08X %s, holds %08X %s" % (
            g["load"] + 2, mov >> 12 == 13, jsr == (0x400B | reg << 8), nop == 9, slot, slot == g["literal"], value, value == g["target"]))
        print("loads of the literal: %s; words naming the literal's place: %d" % (" ".join("%08X" % a for a in consumers), len(named)))
        print("arena %08X-%08X: aligned to 32 %s, begins at or after the file's end %08X %s, ends below the stage 8CE00000 %s" % (
            g["arena"], g["arena"] + LEASE, g["arena"] % 32 == 0, BASE + len(data), g["arena"] >= BASE + len(data), g["arena"] + LEASE <= 0x8CE00000))
        print("words of the program that hold the arena's first address: %s" % " ".join("%08X" % (BASE + i) for i in ends))
        inside = [(i, struct.unpack_from("<I", data, i)[0]) for i in range(0, len(data) - 3, 4)
                  if g["arena"] & 0x1FFFFFFF < struct.unpack_from("<I", data, i)[0] & 0x1FFFFFFF < (g["arena"] + LEASE) & 0x1FFFFFFF
                  and struct.unpack_from("<I", data, i)[0] >> 29 in (4, 5)]
        print("words that hold an address inside the arena past its first: %s" % (" ".join("%08X=%08X" % (BASE + i, v) for i, v in inside) or "none"))
        print()


{"header": header, "check": check}[sys.argv[2]](sys.argv[1]) if __name__ == "__main__" else None
