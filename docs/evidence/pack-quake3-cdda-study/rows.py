#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The rows of the Quake III CD music plan (docs/pack-quake3-cdda-spec.md), taken from the owner's files in place.

usage: rows.py FILES check    > outputs/rows.txt
       rows.py FILES header   > the fixed-place row for the launch-record tool (kept in scratch)

FILES is the unpacked folder of the owner's Quake III files: IP.BIN, 1ST_READ.BIN, QUAKE3/Q3_USA.BIN.
They are private and stay outside the repository. This prints sizes, hashes, addresses, halfwords of
the rows and answers, never program code or disc data.

check: the disc's identity, the launcher's and the game's hashes, each halfword of the memory row as
the program holds it, the CRC-32 of the edited program, that the fixed place's call has the shape
round B1's proof asks for, and that no word of the program names an address inside the place.
"""
import hashlib
import os
import struct
import sys
import zlib

BASE = 0x8C010000
LEASE = 0x47000
G = dict(game=os.path.join("QUAKE3", "Q3_USA.BIN"), launcher="1ST_READ.BIN",
         load=0x8C055058, literal=0x8C055174, target=0x8C11C208, place=0x8C54B460, pool=0x4000, ceiling=0x8CFF0000,
         # file offset, old, new: the word that ends the program's memory, up by 47000; the looping sounds' bound, 16 to 14
         fit=[(0x13DA94, 0xB460, 0x2460), (0x13DA96, 0x8C54, 0x8C59), (0x040816, 0xE010, 0xE00E)])


def read(files, name):
    return open(os.path.join(files, name), "rb").read()


def edited(data, rows):
    out = bytearray(data)
    for at, old, new in rows:
        assert struct.unpack_from("<H", data, at)[0] == old, "halfword at %06X" % at
        struct.pack_into("<H", out, at, new)
    return bytes(out)


def header(files):
    data = read(files, G["game"])
    print("#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n    {%du,{%s},UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x)}" % (
        len(data), ",".join("0x%02x" % x for x in hashlib.sha256(data).digest()), G["load"], G["load"] + 2,
        G["literal"], G["target"], G["place"], LEASE))


def check(files):
    ip, launcher, data = read(files, "IP.BIN"), read(files, G["launcher"]), read(files, G["game"])
    print("disc: product %r version %r area %r, boot file %r; boot sectors %d bytes, CRC-32 %08X" % (
        ip[0x40:0x4A].decode("ascii"), ip[0x4A:0x50].decode("ascii"), chr(ip[0x31]), ip[0x60:0x70].decode("ascii").rstrip(),
        len(ip), zlib.crc32(ip)))
    print("boot sectors, bytes F0 to FF are sixteen spaces: %s" % (ip[0xF0:0x100] == b" " * 16))
    for name, blob in (("launcher 1ST_READ.BIN", launcher), ("game QUAKE3/Q3_USA.BIN", data)):
        print("%s: %d bytes, CRC-32 %08X" % (name, len(blob), zlib.crc32(blob)))
        print("  SHA-256 %s" % hashlib.sha256(blob).hexdigest())
    for at, old, new in G["fit"]:
        print("  file %06X (%08X): holds %04X, becomes %04X" % (at, BASE + at, struct.unpack_from("<H", data, at)[0], new))
        assert struct.unpack_from("<H", data, at)[0] == old
    for title, rows in (("the two halfwords of the memory word", G["fit"][:2]), ("all three halfwords", G["fit"])):
        new = edited(data, rows)
        moved = [i for i in range(len(data)) if data[i] != new[i]]
        print("with %s: CRC-32 %08X, %d bytes differ, all in the row: %s" % (
            title, zlib.crc32(new), len(moved), all(any(a <= i < a + 2 for a, _, _ in rows) for i in moved)))
    end = struct.unpack_from("<I", data, G["fit"][0][0])[0]
    assert end == G["place"]
    print("the word at %08X holds %08X, the end of the program's own memory; with the row %08X" % (
        BASE + G["fit"][0][0], end, end + LEASE))
    print("on the disc:  pool %08X-%08X, level memory %08X-%08X (%d bytes)" % (
        end, end + G["pool"], end + G["pool"], G["ceiling"], G["ceiling"] - end - G["pool"]))
    print("with the row: place %08X-%08X, pool %08X-%08X, level memory %08X-%08X (%d bytes, %d fewer, %.2f%%)" % (
        end, end + LEASE, end + LEASE, end + LEASE + G["pool"], end + LEASE + G["pool"], G["ceiling"],
        G["ceiling"] - end - LEASE - G["pool"], LEASE, 100.0 * LEASE / (G["ceiling"] - end - G["pool"])))
    # the call: MOV.L @(disp,PC),Rn / JSR @Rn / NOP, literal as the row says, one consumer, no word naming it
    off = G["load"] - BASE
    mov, jsr, nop = struct.unpack_from("<HHH", data, off)
    reg = mov >> 8 & 15
    slot = (G["load"] + 4 & ~3) + (mov & 255) * 4
    value = struct.unpack_from("<I", data, slot - BASE)[0]
    consumers = [BASE + i for i in range(0, len(data) - 1, 2)
                 if struct.unpack_from("<H", data, i)[0] >> 12 == 13 and
                 (BASE + i + 4 & ~3) + (struct.unpack_from("<H", data, i)[0] & 255) * 4 == slot]
    named = [i for i in range(0, len(data) - 3, 4) if struct.unpack_from("<I", data, i)[0] & 0x1FFFFFFF == slot & 0x1FFFFFFF]
    print("call %08X: load %s, call %s, delay slot %s; literal %08X %s, holds %08X %s" % (
        G["load"] + 2, mov >> 12 == 13, jsr == (0x400B | reg << 8), nop == 9, slot, slot == G["literal"], value, value == G["target"]))
    print("loads of the literal, anywhere in the file: %s; words naming the literal's place: %d" % (
        " ".join("%08X" % a for a in consumers), len(named)))
    assert mov >> 12 == 13 and jsr == (0x400B | reg << 8) and nop == 9 and slot == G["literal"] and value == G["target"]
    assert consumers == [G["load"]] and not named
    place = G["place"]
    print("place %08X-%08X: aligned to 32 %s, begins after the file's end %08X %s, ends below the stage 8CE00000 %s" % (
        place, place + LEASE, place % 32 == 0, BASE + len(data), place >= BASE + len(data), place + LEASE <= 0x8CE00000))
    lo, hi = place & 0x1FFFFFFF, (place + LEASE + G["pool"]) & 0x1FFFFFFF
    inside = [(BASE + i, struct.unpack_from("<I", data, i)[0]) for i in range(0, len(data) - 3, 4)
              if struct.unpack_from("<I", data, i)[0] >> 29 in (4, 5) and lo <= struct.unpack_from("<I", data, i)[0] & 0x1FFFFFFF < hi]
    print("words of the program that hold an address in the place or in the moved pool: %s" % (
        " ".join("%08X=%08X" % x for x in inside) or "none"))
    assert inside == [(BASE + G["fit"][0][0], place)]


{"header": header, "check": check}[sys.argv[2]](sys.argv[1]) if __name__ == "__main__" else None
