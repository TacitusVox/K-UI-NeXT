#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The facts of docs/cdda-v-rally-study.md that a search of the two programs can show again.

usage: facts.py CORPUS > outputs/facts.txt

CORPUS holds games/<id>/ and is read in place. "Reached from" lists every BSR or BRA to an address
and every load of a 32-bit word equal to it; "words" lists equal words that no load reaches. A
routine that nothing reaches is dead code. Prints addresses, sizes, counts and hashes only.
"""
import glob
import json
import os
import struct
import sys
import zlib

BASE = 0x8C010000
P = {
    "1314": dict(name="Test Drive V-Rally (U)", pool_start=0x8C221278, starter=0x8C0B3274, target=0x8C20C484,
                 end_word=0x8C24CD2C, top_half=0x8C0B3378, base_cell=0x8C2C7020, size_cell=0x8C2C7024,
                 card=0x8C0A0374, card_start=0x8C0BDE24, card_library=0x8C20E008, capacity=0x8C0BDE54,
                 card_size=0x8C0BDE74, card_cell=0x8C2F69C4, limits=(0x8C251D64, 0x8C251D74), dev_kit=0x8C1EC87E,
                 exits=(0x8C207434, 0x8C207464), shutdown=0x8C0B2006, own_page=(0x8C0AD66C, 0x8C0ADA68),
                 mouse=(0x8C0B7C2A, 0x8C0B7D0A, 0x8C0B691E), sdk_serial=0x8C2474D4, sdk_fault=0x8C238DA4,
                 driver64=0x8C1F78D4, driver_manatee=0x8C1FCA2C, slot=0x8C0B9CBE, slot_table=0x8C2F582C,
                 sound_loop=(0x8C0B9D1C, 0x8C0B9F82), channel_code=(0x8C0BBAC4, 0x8C0BCCFC),
                 channel=dict(open=0x8C0BBF82, play=0x8C0BBAC4, stop=0x8C0BC66C, close=0x8C0BC390, pitch=0x8C0BC3D6,
                              volume=0x8C0BC510),
                 sound=(0x8C09EB88, 0x8C09F010, 0x8C09F346), movie=0x8C03C9F4,
                 pads=(0x8C2D33EC, 0x8C2DF40C), cable=0x8C20DFB2, picture=(0x8C0B1EC8, 0x8C0B1ED4, 0x8C0B1EF0),
                 disc=dict(read=0x8C205DC6, play=0x8C20B6AC, stop=0x8C20B6DC, pause=0x8C20B6F4, resume=0x8C20B716,
                           contents=0x8C20B664, status=0x8C20B67C)),
    "1393": dict(name="V-Rally 2 Expert Edition (E)", pool_start=0x8C220C38, starter=0x8C0B2C44, target=0x8C20BE44,
                 end_word=0x8C24C6EC, top_half=0x8C0B2D48, base_cell=0x8C2C691C, size_cell=0x8C2C6920,
                 card=0x8C09FDD8, card_start=0x8C0BD850, card_library=0x8C20D9C8, capacity=0x8C0BD880,
                 card_size=0x8C0BD8A0, card_cell=0x8C2F62C0, limits=(0x8C251724, 0x8C251734), dev_kit=0x8C1EC24A,
                 exits=(0x8C206DF4, 0x8C206E24), shutdown=0x8C0B19D6, own_page=(0x8C0AD08C, 0x8C0AD460),
                 mouse=(0x8C0B7656, 0x8C0B7736, 0x8C0B62EE), sdk_serial=0x8C246E94, sdk_fault=0x8C238764,
                 driver64=0x8C1F72A0, driver_manatee=0x8C1FC3F8, slot=0x8C0B96EA, slot_table=0x8C2F5128,
                 sound_loop=(0x8C0B9748, 0x8C0B99AE), channel_code=(0x8C0BB4F0, 0x8C0BC728),
                 channel=dict(open=0x8C0BB9AE, play=0x8C0BB4F0, stop=0x8C0BC098, close=0x8C0BBDBC, pitch=0x8C0BBE02,
                              volume=0x8C0BBF3C),
                 sound=(0x8C09E5EC, 0x8C09EA74, 0x8C09EDAA), movie=0x8C03C9EC,
                 pads=(0x8C2D2CE8, 0x8C2DED08), cable=0x8C20D972, picture=(0x8C0B18B4, 0x8C0B18BE, 0x8C0B18CE),
                 disc=dict(read=0x8C205786, play=0x8C20B06C, stop=0x8C20B09C, pause=0x8C20B0B4, resume=0x8C20B0D6,
                           contents=0x8C20B024, status=0x8C20B03C)),
}
# round B1's six: the routine each one's borrowed call enters (docs/evidence/cdda-b1-build-spec/rows.py)
B1 = {"1147": 0x8C09EC70, "1322": 0x8C09F190, "1324": 0x8C09F130, "1358": 0x8C10320C, "1359": 0x8C0F852C, "449": 0x8C15D2C8}


class Program:
    def __init__(self, corpus, key):
        self.folder = glob.glob(os.path.join(corpus, "games", key + "-*"))[0]
        self.data = open(os.path.join(self.folder, "1ST_READ.BIN"), "rb").read()
        self.end = BASE + len(self.data)
        self.half = struct.unpack("<%dH" % (len(self.data) // 2), self.data[:len(self.data) & ~1])

    def h(self, at):
        return self.half[(at - BASE) >> 1]

    def w(self, at):
        return struct.unpack_from("<I", self.data, at - BASE)[0]

    def words(self, value):
        out, raw, at = [], struct.pack("<I", value), -1
        while True:
            at = self.data.find(raw, at + 1)
            if at < 0:
                return out
            if at % 4 == 0:
                out.append(BASE + at)

    def loads(self, literal):
        out = []
        for d in range(256):
            for low in (0, 2):
                at = literal - 4 - 4 * d + low
                if BASE <= at < self.end - 1 and (at & ~3) + 4 + 4 * d == literal and self.h(at) & 0xF0FF == 0xD000 | d:
                    out.append(at)
        return sorted(set(out))

    def branches(self, low, high):
        """BSR, BRA and conditional branches from outside [low, high) into it"""
        out = []
        for k, op in enumerate(self.half):
            at = BASE + 2 * k
            if low <= at < high:
                continue
            if op >> 12 in (0xA, 0xB):
                d = (op & 0xFFF) - (0x1000 if op & 0x800 else 0)
            elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                d = (op & 0xFF) - (0x100 if op & 0x80 else 0)
            else:
                continue
            if low <= at + 4 + 2 * d < high:
                out.append((at, at + 4 + 2 * d))
        return out

    def reached(self, address):
        """loads of the address, then branches to it; words equal to it that nothing loads"""
        lit = [(l, self.loads(l)) for l in self.words(address)]
        return ([a for _, r in lit for a in r], [a for a, _ in self.branches(address, address + 2)],
                [l for l, r in lit if not r])

    def pointed(self, low, high):
        """words outside [low, high) that hold an address inside it, and are loaded"""
        out = []
        for at in range(BASE, self.end - 3, 4):
            if low <= self.w(at) < high and not low <= at < high and self.loads(at):
                out.append((at, self.w(at)))
        return out


    def fixed(self, low, high):
        """loaded words that name an address in [low, high), in any mirror of main memory. A load whose own aligned
        word is an address of the program is a table read as code, not an instruction, and is left out."""
        out = {}
        for k, op in enumerate(self.half):
            if op >> 12 != 0xD:
                continue
            at = BASE + 2 * k
            literal = (at & ~3) + 4 + 4 * (op & 0xFF)
            if literal > self.end - 4 or at % 4 == 0 and BASE <= self.w(at) < high:
                continue
            value = self.w(literal)
            if value >> 29 in (0, 4, 5) and low <= value & 0x1FFFFFFF | 0x80000000 < high:
                out.setdefault(value, []).append(at)
        return out


def names(addresses):
    return " ".join("%08X" % a for a in addresses) or "nowhere"


def show(p, title, address):
    loads, branches, words = p.reached(address)
    print("  %s %08X: reached from %s%s" % (title, address, names(loads + branches),
                                          "; unread words " + names(words) if words else ""))
    return loads + branches


def main(corpus):
    programs = {k: Program(corpus, k) for k in P}
    others = {k: Program(corpus, k) for k in B1}
    for key, g in P.items():
        p = programs[key]
        print("== %s %s" % (key, g["name"]))
        assert not show(p, "start of the SDK's own memory pool (linked, never started)", g["pool_start"])
        assert len(show(p, "the game's one start-up routine", g["starter"])) == 1
        assert len(show(p, "the hardware start it calls (the hook)", g["target"])) == 1
        top = p.h(g["top_half"]) - 0x10000
        assert 0x8D000000 + top + 0x20 == 0x8CFFE000
        print("  the game's heap: starts 32 bytes past [%08X]=%08X, ends at %08X" % (
            g["end_word"], p.w(g["end_word"]), 0x8D000000 + top + 0x20))
        assert len(p.loads(g["end_word"])) == 0
        assert len(show(p, "that end word (the start-up's clear, and the start-up routine)", g["end_word"])) == 2
        show(p, "cell with the heap's start", g["base_cell"])
        show(p, "cell with the heap's size", g["size_cell"])
        fixed = p.fixed(p.w(g["end_word"]) + 4, 0x8CFFE000)
        print("  addresses past the program's end that a load names: %s (the controller library's own limit, "
              "and picture data read as code)" % "; ".join("%08X at %s" % (v, names(a)) for v, a in sorted(fixed.items())))
        assert sorted(fixed) == [0x0CFF0000, 0xACAAA730]
        receive, send = g["pads"]
        assert send - receive == 0xC020 and sorted(p.fixed(receive - 0x20, send + 0x6020)) == [receive, send]
        print("  controller library's buffers: receive %08X, %X bytes of room; send %08X; nothing else named in either" % (
            receive, send - receive, send))
        assert len(show(p, "the SDK's look at the cable and at the console's TV system", g["cable"])) == 1
        modes = [p.h(at) & 0xFF for at in g["picture"]]
        assert modes == [0x31, 0x38, 0x7A] and all(p.h(at) >> 12 == 0xE for at in g["picture"])
        print("  picture by that look: VGA box %02X, 60 Hz television %02X, 50 Hz television %02X" % tuple(modes))
        assert len(show(p, "memory-card start, the game's", g["card"])) == 1
        assert len(show(p, "memory-card start, one level down", g["card_start"])) == 1
        assert len(show(p, "memory-card library's start", g["card_library"])) == 1
        assert p.h(g["capacity"]) == 0xE47A and p.w(g["card_size"]) == 8 * (122 * 512 + 32)
        assert 0x21100 == 8 * (33 * 512 + 32)
        print("  card library: capacity %d at %08X, buffer %X at %08X (loads %s) = 8 drives x (capacity x 512 + 32)" % (
            p.h(g["capacity"]) & 0xFF, g["capacity"], p.w(g["card_size"]), g["card_size"], names(p.loads(g["card_size"]))))
        assert len(show(p, "the one cell that holds that buffer's address", g["card_cell"])) == 1
        limits = [struct.unpack_from("<4I", p.data, a - BASE) for a in g["limits"]]
        assert limits == [(1, 2, 4, 8), (13, 30, 60, 113)]
        print("  card library's limits at capacity 15, 33, 65, 122: table blocks %s, directory blocks %s" % tuple(limits))
        print("  development-kit byte %08X: %d in the file" % (g["dev_kit"], p.data[g["dev_kit"] - BASE]))
        assert p.data[g["dev_kit"] - BASE] == 0
        for title, at, name in (("AUDIO64", g["driver64"], "AUDIO64.DRV"), ("MANATEE", g["driver_manatee"], "MANATEE2.DRV")):
            disc = open([os.path.join(p.folder, f) for f in os.listdir(p.folder) if f.upper() == name][0], "rb").read()
            assert p.data[at - BASE:at - BASE + len(disc)] == disc
            print("  sound driver %s: %d bytes at %08X, CRC-32 %08X, the same bytes as the disc's %s" % (
                title, len(disc), at, zlib.crc32(disc), name))
        # the slot routine: MOV #64,R0 / a loop from slot 0 / CMP/GE R0,R2; R0 has no other use before the return
        slot = g["slot"]
        assert p.h(slot + 18) == 0xE040 and p.h(slot + 66) == 0x3203
        assert p.w((slot + 12 & ~3) + 4 + 4 * (p.h(slot + 12) & 0xFF)) == g["slot_table"]
        assert len(show(p, "the one routine that gives a sound a slot (the lowest free of %d, 12 bytes each at %08X)" % (
            p.h(slot + 18) & 0xFF, g["slot_table"]), slot)) == 5
        print("  its only bound is the number at %08X" % (slot + 18))
        low, high = g["sound_loop"]
        for title, at in g["channel"].items():
            where = show(p, "sound library, one channel, %s," % title, at)
            assert where and all(low <= a < high for a in where)
        inside = g["channel_code"]
        # a "branch" in a word that a load uses is an address, not code
        others_in = {t for a, t in p.branches(*inside) if not p.loads(a & ~3)} | {v for _, v in p.pointed(*inside)}
        assert others_in == set(g["channel"].values())
        print("    (all in the one loop over the slots at %08X; no other routine of the library's channel code is reached)" % low)
        place, read, write = g["sound"]
        assert not show(p, "a look at how far a sound has played, in sound memory,", place)
        assert [g["movie"] - 0xB8 < a < g["movie"] for a in show(p, "a bulk read of sound memory", read)] == [True]
        print("    (that is the movie player at %08X, keeping the game's sounds while the movie's driver is in)" % g["movie"])
        assert len(show(p, "a bulk copy into sound memory, from main memory", write)) == 3
        for at in g["exits"]:
            show(p, "the SDK's exit", at)
        show(p, "the game's shut-down", g["shutdown"])
        low, high = g["own_page"]
        assert not show(p, "a full-screen page of the game's own, dead code, to %08X," % high, low)
        setup, poll, off = g["mouse"]
        assert all(low <= a < high for a in show(p, "set-up of a mouse on the serial port, a development aid,", setup))
        assert len(show(p, "its per-frame look", poll)) == 1
        cell = p.w((off & ~3) + 4 + 4 * (p.h(off) & 0xFF))
        assert p.h(off) >> 8 == 0xD3 and p.h(off + 2) == 0xE2FF and p.h(off + 8) == 0x2322 and p.h(poll + 14) == 0x88FF
        print("  the controller start writes \"no mouse\" (-1) to %08X at %08X, and the look returns at once on it" % (
            cell, off + 8))
        assert show(p, "the SDK's serial-port set-up", g["sdk_serial"]) == [
            a for a in p.reached(g["sdk_serial"])[0] if g["sdk_fault"] <= a < g["sdk_fault"] + 0x100]
        show(p, "the SDK's processor-fault printer, which calls it", g["sdk_fault"])
        for title, at in g["disc"].items():
            show(p, "disc library, %s," % title, at)
        tracks = json.load(open(os.path.join(p.folder, "startup-info.json")))["tracks"]
        music = [t for t in tracks if t["number"] > 2 and not t["control"] & 4]
        assert [t["number"] for t in music] == [4, 5, 6, 7, 8, 9] and len(tracks) == 10
        print("  the disc: %d tracks; audio in the game's part %s, %s seconds" % (len(tracks), " ".join(
            str(t["number"]) for t in music), " ".join(str(round((t["end_lba"] - t["start_lba"]) / 75)) for t in music)))
    a, b = programs["1314"], programs["1393"]
    first = lambda p, at: [p.h(at + 2 * k) for k in range(24)]
    assert first(a, P["1314"]["target"]) == first(b, P["1393"]["target"])
    print("== the borrowed call's routine, first 24 instructions, against round B1's six")
    for k, at in B1.items():
        print("  %s at %08X: %s" % (os.path.basename(others[k].folder), at,
                                    "the same" if first(others[k], at) == first(a, P["1314"]["target"]) else "different"))


if __name__ == "__main__":
    main(sys.argv[1])
