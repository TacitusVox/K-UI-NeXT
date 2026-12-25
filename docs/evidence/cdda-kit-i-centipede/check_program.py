#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Centipede (US) under kit I: the program facts behind
docs/cdda-kit-i-centipede-diagnosis.md, checked against the original files.

Reads the private corpus in place (run with python3 -I). Prints addresses,
values, sizes and hashes only; never game bytes beyond version strings.

usage: python3 -I check_program.py CORPUS
CORPUS holds games/<id>/1ST_READ.BIN, AUDIO64.DRV and startup-info.json."""
import hashlib, json, re, struct, sys, zlib
from pathlib import Path

BASE = 0x8C010000
FAIL = []


def check(ok, text):
    print(("ok   " if ok else "FAIL ") + text)
    if not ok:
        FAIL.append(text)


class Program:
    def __init__(self, path):
        self.data = Path(path).read_bytes()

    def half(self, address):
        return struct.unpack_from("<H", self.data, address - BASE)[0]

    def word(self, address):
        return struct.unpack_from("<I", self.data, address - BASE)[0]

    def literal(self, pc):
        """The value a PC-relative mov.l at pc loads, or None."""
        op = self.half(pc)
        if op & 0xF000 != 0xD000:
            return None
        return self.word((pc & ~3) + 4 + (op & 0xFF) * 4)

    def literals(self, lo, hi):
        return [(pc, self.literal(pc)) for pc in range(lo, hi, 2) if self.literal(pc) is not None]

    def text(self, address, n):
        raw = self.data[address - BASE:address - BASE + n]
        return raw.split(b"\0")[0].decode("ascii", "replace")


def identify(name, folder):
    out = {}
    for f in ("1ST_READ.BIN", "AUDIO64.DRV"):
        b = (folder / f).read_bytes()
        out[f] = b
        print("%s %s: %d bytes, CRC-32 %08X, SHA-256 %s" % (
            name, f, len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
    return out


def versions(name, data):
    for m in re.finditer(rb"(gdFs|Audio64|Shinobi|syMalloc|mwSfd|KAMUI) Ver[ -~]{0,40}", data):
        print("%s %08X %s" % (name, BASE + m.start(), m.group().decode()))


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    games = Path(sys.argv[1]) / "games"
    cent_dir = games / "131-T40602N-CENTIPEDE"
    dus_dir = games / "1433-T36804N-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR"
    deu_dir = games / "1432-T36809D-50-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR"

    print("== inputs")
    cent = identify("Centipede US", cent_dir)
    dus = identify("Disney US", dus_dir)
    deu = identify("Disney EU", deu_dir)
    check(len(cent["1ST_READ.BIN"]) == 3332420 and zlib.crc32(cent["1ST_READ.BIN"]) == 0x711A898A,
          "Centipede is the routed program (3,332,420 bytes, CRC-32 711A898A)")
    check(len(dus["1ST_READ.BIN"]) == 2510340 and zlib.crc32(dus["1ST_READ.BIN"]) == 0xF3C7105E,
          "Disney US is the routed program (2,510,340 bytes, CRC-32 F3C7105E)")
    check(len(deu["1ST_READ.BIN"]) == 2510468 and zlib.crc32(deu["1ST_READ.BIN"]) == 0x35B5983A,
          "Disney EU is the routed program (2,510,468 bytes, CRC-32 35B5983A)")

    print("== libraries")
    versions("Centipede", cent["1ST_READ.BIN"])
    versions("Disney US", dus["1ST_READ.BIN"])

    print("== sound drivers (version bytes at 0x20; toy_cdda_output.c family_of)")
    for name, files in (("Centipede", cent), ("Disney US", dus), ("Disney EU", deu)):
        v = files["AUDIO64.DRV"][0x20:0x23]
        major, minor, build = v
        family = (major == 1 and ((minor == 0x50 and 0x61 <= build <= 0x67) or
                                  (minor == 0x5A and 0x62 <= build <= 0x68)))
        print("%s AUDIO64.DRV %02X %02X %02X, AUDIO64 family accepted: %s" % (name, major, minor, build, family))
    check(tuple(cent["AUDIO64.DRV"][0x20:0x23]) == (1, 0x50, 0x67), "Centipede's driver: major 1, minor 0x50, build 0x67")

    p = Program(cent_dir / "1ST_READ.BIN")
    print("== Centipede: the bank load (8C0AB85C)")
    check(p.half(0x8C0AB8C0) == 0xE620 and p.half(0x8C0AB8C2) == 0xE701,
          "8C0AB8C0/2: amHeapAlloc's alignment 32 and type 1 (FIXED, from the top)")
    check(p.literal(0x8C0AB8C4) == 0x8C164314 and p.half(0x8C0AB8C6) == 0x490B,
          "8C0AB8C4: jsr amHeapAlloc 8C164314")
    check(p.literal(0x8C0AB8B4) == 0x8C20B434, "8C0AB8B4: the bank pointer cell 8C20B434 (amHeapAlloc's out)")
    check(p.literal(0x8C0AB902) == 0x8C182C70 and p.text(0x8C182C70, 16) == "cbank.kat",
          "8C0AB902: the name 'cbank.kat' at 8C182C70")
    check(p.literal(0x8C0AB904) == 0x8C20B434 and p.half(0x8C0AB906) == 0x6322,
          "8C0AB904/6: the destination is *8C20B434, the heap block")
    check(p.literal(0x8C0AB90C) == 0x8C1653FC and p.half(0x8C0AB90E) == 0x490B,
          "8C0AB90C: jsr amFileLoad 8C1653FC")
    check(p.text(0x8C182C90, 20) == "amheapalloc %d %s", "8C182C90: the allocation's error text")

    print("== Centipede: the audio heap lies in sound memory (amHeapGetInfo 8C16427E)")
    lits = [v for _, v in p.literals(0x8C16427E, 0x8C164340)]
    check(0x8C163EF6 in lits and 0x8C163F02 in lits, "amHeapGetInfo calls 8C163EF6 and 8C163F02")
    pool = [p.word(a) for a in range(0x8C164340, 0x8C164380, 4)]
    print("amHeapGetInfo literal pool 8C164340..8C16437F: " + " ".join("%08X" % w for w in pool))
    check(0x001F4000 in pool or any(v == 0x001F4000 for v in lits),
          "the heap's end is sound memory offset 0x1F4000")
    check(0x5F800000 in pool or any(v == 0x5F800000 for v in lits),
          "the base is turned into a sound offset by + 0x5F800000 (A0800000 -> 0)")

    print("== Centipede: the file callback's read (MyFileRead 8C0ACCEC)")
    check(p.half(0x8C0ACD78) == 0xE21F and p.half(0x8C0ACD7A) == 0x2219 and p.half(0x8C0ACD7C) == 0x2228,
          "8C0ACD78..7C: refuses a buffer that is not 32-byte aligned")
    check(p.literal(0x8C0ACDB6) == 0x8C168D38, "8C0ACDB6: size / 2048 (8C168D38)")
    check(p.half(0x8C0ACE9A) == 0x72FF, "8C0ACE9A: with a tail, the first read is sectors - 1")
    check(p.literal(0x8C0ACEA4) == 0x8C01FE0E and p.half(0x8C0ACEA6) == 0x480B,
          "8C0ACEA4: jsr gdFsRead 8C01FE0E into the caller's buffer (@(4,r15))")
    check(p.literal(0x8C0ACE18) == 0x8C01FE0E, "8C0ACE18: jsr gdFsRead 8C01FE0E (no tail: one read)")
    check(p.literal(0x8C0ACE82) == 0x8C05DDF4, "8C0ACE82: the tail sector goes to a stack buffer first")

    print("== Centipede: gdFs's read builder (8C02A8DE)")
    check(p.half(0x8C02A8EC) == 0x6D63, "8C02A8EC: mov r6,r13 (the destination)")
    check(p.literal(0x8C02A8F0) == 0x1FFFFFFF and p.half(0x8C02A908) == 0xE411,
          "mode 1: command 17 (DMA) with destination & 1FFFFFFF")
    check(p.literal(0x8C02A90E) == 0xA0000000 and p.half(0x8C02A910) == 0xE410,
          "mode 0: command 16 (PIO) with destination | A0000000")
    check(p.literal(0x8C02A91C) == 0x8C1613A8, "8C02A91C: the REQUEST wrapper 8C1613A8")

    print("== CBANK.KAT on the disc, and the read's destination")
    info = json.loads((cent_dir / "startup-info.json").read_text())
    bank = [e for e in info["inventory"] if e["path"] == "CBANK.KAT"]
    check(len(bank) == 1, "CBANK.KAT is listed once")
    size, lba = bank[0]["bytes"], bank[0]["lba"]
    sectors = (size + 2047) // 2048
    tail = size % 2048
    first = sectors - 1 if tail else sectors
    print("CBANK.KAT: %d bytes at LBA %d (FAD %d); %d sectors, tail %d bytes; first read %d sectors"
          % (size, lba, lba + 150, sectors, tail, first))
    top = 0x1F4000
    block = (size + 31) & ~31
    start = top - block
    print("if it is the heap's first FIXED block: sound offset %05X..%05X (A0%06X), "
          "%d bytes above the reader's spans' top 0x18000"
          % (start, top, 0x800000 + start, start - 0x18000))
    check(start >= 0x18000, "a first FIXED block lies clear of [0xD040,0x10000) and [0x15000,0x18000)")
    check(start - 0x18000 == 227_712,
          "the block stays clear unless earlier FIXED blocks take more than 227,712 bytes")

    print("== Disney US: its bank load goes through main RAM (8C0D4D20)")
    d = Program(dus_dir / "1ST_READ.BIN")
    seen = [v for _, v in d.literals(0x8C0D4D20, 0x8C0D4DE0)]
    for value, what in ((0x8C0DD7CC, "amBankGetSize"), (0x8C0495EE, "malloc (main RAM)"),
                        (0x8C0DD816, "amBankLoad into that buffer"), (0x8C0DE358, "amHeapAlloc"),
                        (0x8C0DD734, "amBankTransfer (CPU copy to sound memory)"), (0x8C0496A0, "free")):
        check(value in seen, "Disney loader calls %08X %s" % (value, what))
    order = [v for v in seen if v in (0x8C0DD7CC, 0x8C0495EE, 0x8C0DD816, 0x8C0DE358, 0x8C0DD734, 0x8C0496A0)]
    check(order == [0x8C0DD7CC, 0x8C0495EE, 0x8C0DD816, 0x8C0DE358, 0x8C0DD734, 0x8C0496A0],
          "in that order")

    print("== result: %s" % ("all checks pass" if not FAIL else "%d checks FAIL" % len(FAIL)))
    sys.exit(1 if FAIL else 0)


if __name__ == "__main__":
    main()
