#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the row of each program against the program itself, and print
the row as the stage's catalog would hold it.

usage: python3 -I site_words.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. The disc's IP.BIN beside it is read for the identity the catalog
matches (product, version, area). Printed: addresses, the instruction words
at the row's sites, every reference to the split routine, the port open and
the handle table, and the identity. No other game bytes.

A row is one program's entry: its identity and its edits. In the catalog's
form (include/kui/game_vga.h: struct kui_game_vga_profile and its edits) an
edit is its offset in the file (address - 0x8C010000), the halfword
expected there and the halfword written. The CRC-32 is zlib's, of the whole
file, as the stage computes it.

A reference is a PC-relative long load whose literal is the address, or a
BSR, BRA, BT or BF to it. A literal pool's word can read as such a load:
where a call is looked for, a load counts only if a JSR or JMP through its
register follows before that register is loaded again, and any other is
printed apart. The check: the call site's five instruction words
are the ones expected; the load's literal is the split routine; the
split routine is referenced from the site, from its own body (the address
it hands the library's error routine) and from one more place, the
library's own call with (48, 8, 8), in a routine only the library's
initializer calls (so it runs before the game's call); the handle table's
address is loaded only inside the game's sound routines.
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, TREASURE, half, load, proofs, edits, word  # noqa: E402


def references(image, target):
    out = []
    count = len(image) // 2
    for index in range(count):
        op = struct.unpack_from("<H", image, 2 * index)[0]
        pc = BASE + 2 * index
        top = op >> 12
        if top == 0xD:
            literal = (pc & ~3) + 4 + (op & 255) * 4
            if literal - BASE <= len(image) - 4 and word(image, literal) == target:
                out.append((pc, "load into r%d" % (op >> 8 & 15)))
        elif top in (0xA, 0xB):
            disp = op & 0xFFF
            if pc + 4 + 2 * (disp - 0x1000 if disp & 0x800 else disp) == target:
                out.append((pc, "bsr" if top == 0xB else "bra"))
        elif top == 0x8 and (op >> 8 & 15) in (9, 11, 13, 15):
            disp = op & 0xFF
            if pc + 4 + 2 * (disp - 0x100 if disp & 0x80 else disp) == target:
                out.append((pc, "conditional branch"))
    return out


def calls(image, pc, how):
    """Whether the reference at pc is a call: a branch, or a load followed
    by JSR or JMP through its register before the register is loaded again."""
    if not how.startswith("load into r"):
        return True
    reg = int(how[11:])
    for at in range(pc + 2, min(pc + 66, BASE + len(image) - 1), 2):
        op = half(image, at)
        if op in (0x400B | reg << 8, 0x402B | reg << 8):
            return True
        if op >> 12 in (0xD, 0xE, 0x9) and op >> 8 & 15 == reg:
            return False
    return False


def routine_start(image, pc):
    """The start of the routine that holds pc: back to the instruction
    after the last RTS or JMP and its delay slot, then on to the first push."""
    at = pc
    while at > BASE:
        before = half(image, at - 4)
        if before == 0x000B or before & 0xF0FF == 0x402B:
            break
        at -= 2
    while at < pc and half(image, at) & 0xFF0F != 0x2F06 and half(image, at) != 0x4F22:
        at += 2    # (to mov.l Rm,@-r15 or sts.l pr,@-r15)
    return at


def literal_words(image, low, high):
    """Aligned words of the program whose value lies in [low, high)."""
    return [BASE + at for at in range(0, len(image) - 3, 4)
            if low <= struct.unpack_from("<I", image, at)[0] < high]


def one(path):
    image, sha, row = load(path)
    if row is None or "site" not in row:
        print("%s: no row (SHA-256 %s)" % (os.path.basename(os.path.dirname(path)), sha))
        return True
    good = True
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(image)))
    site = row["site"]
    for address, want, mask, text in proofs(row):
        there = half(image, address)
        fine = there & mask == want
        good &= fine
        print("  %08x %04x  %-58s %s" % (address, there, text, "ok" if fine else "NOT THE ROW'S"))
    literal = ((site + 4) & ~3) + 4 * (half(image, site) & 255)
    fine = word(image, literal) == row["split"]
    good &= fine
    print("  %08x %08x  %-54s %s" % (literal, word(image, literal), "the load's literal: the split routine", "ok" if fine else "NOT THE ROW'S"))
    for address, old, new, text in edits(row):
        there = half(image, address)
        good &= there == old
        print("  %08x %04x  %-58s %s" % (address, there, text, "ok" if there == old else "NOT THE ROW'S"))
    refs = references(image, row["split"])
    inside = [pc for pc, how in refs if row["split"] <= pc < row["split"] + 0x100]
    other = [pc for pc, how in refs if pc != site and pc not in inside]
    print("  the split routine %08x is referenced at: %s" % (row["split"], " ".join("%08x (%s)" % r for r in refs)))
    fine = [pc for pc, how in refs if pc == site] == [site] and len(inside) == 1 and len(other) == 1
    good &= fine
    if len(other) == 1:
        at = other[0]
        near = [half(image, at + 2 * k) for k in range(1, 5)]
        # The library's own call: mov #8,r6; mov r6,r5; jsr @r3; mov #48,r4.
        own = near == [0xE608, 0x6563, 0x430B, 0xE430]
        good &= own
        print("    %08x: the library's own call, followed by %s: %s" % (
            at, " ".join("%04x" % w for w in near), "(48, 8, 8)" if own else "NOT READ"))
        holder = routine_start(image, at)
        every = references(image, holder)
        callers = [pc for pc, how in every if calls(image, pc, how)]
        pooled = [pc for pc, how in every if pc not in callers]
        early = len(callers) == 1 and row["lib_init"] <= callers[0] < row["lib_init"] + 0x100
        good &= early
        print("    it lies in the routine %08x, called at %s%s: only the library's initializer %08x calls it: %s" % (
            holder, " ".join("%08x" % pc for pc in callers),
            " (a pool word at %s reads as a load of it, with no call after)" % " ".join("%08x" % pc for pc in pooled) if pooled else "",
            row["lib_init"], "yes" if early else "NO"))
    print("    one call by the game, one by the library, one load in its own body: %s" % ("yes" if fine else "NO"))
    first = [pc for pc, how in references(image, row["lib_init"]) if calls(image, pc, how)]
    fine = len(first) == 1 and row["sound_init"] <= first[0] < site
    good &= fine
    print("  the library's initializer %08x is called at: %s; once, in the sound initializer, before the split call: %s" % (
        row["lib_init"], " ".join("%08x" % pc for pc in first), "yes" if fine else "NO"))
    refs = references(image, row["open"])
    inside = [pc for pc, how in refs if row["open"] <= pc < row["open"] + 0x100]
    callers = [pc for pc, how in refs if pc not in inside]
    span = 0x400
    fine = len(callers) == 1 and row["sound_init"] <= callers[0] < row["sound_init"] + span
    good &= fine
    print("  the port open %08x is referenced at: %s; only the sound initializer calls it: %s" % (
        row["open"], " ".join("%08x" % pc for pc, how in refs), "yes" if fine else "NO"))
    refs = references(image, row["table"])
    words = literal_words(image, row["table"], row["table"] + 0x100)
    low = row["sound_init"]
    fine = all(low <= pc < low + 0x500 for pc, how in refs) and \
        all(word(image, at) == row["table"] for at in words)
    good &= fine
    print("  the handle table %08x: %d loads (%s); %d words of the program name an address inside it, all its start: %s" % (
        row["table"], len(refs), " ".join("%08x" % pc for pc, how in refs), len(words), "yes" if fine else "NO"))
    if row["engine"] == "treasure":
        print("  the engine's routines: " + ", ".join("%s %08x" % (name, row["sound_init"] + offset) for name, offset in TREASURE.items()))
    good &= entry(path, image, row)
    print("  %s" % ("as the row says" if good else "NOT AS THE ROW SAYS"))
    return good


def field(ip, at, width):
    return ip[at:at + width].decode("ascii", "replace")


def entry(path, image, row):
    """The row in the catalog's form, with the identity read from IP.BIN."""
    ip_path = os.path.join(os.path.dirname(path), "IP.BIN")
    if not os.path.exists(ip_path):
        print("  no IP.BIN beside the program: the identity is not printed")
        return False
    ip = open(ip_path, "rb").read()
    product, version, areas = field(ip, 0x40, 10), field(ip, 0x4A, 6), field(ip, 0x30, 8)
    boot = field(ip, 0x60, 16).rstrip()
    letters = [letter for slot, letter in enumerate("JUE") if areas[slot] == letter]
    crc = zlib.crc32(image) & 0xFFFFFFFF
    print("  identity: product \"%s\", version \"%s\", area symbols \"%s\", boot file %s; %d bytes, CRC-32 %08x" % (
        product, version, areas.rstrip(), boot, len(image), crc))
    fine = len(letters) == 1 and boot == "1ST_READ.BIN"
    print("    one area letter in its own slot, and the boot file is 1ST_READ.BIN: %s" % ("yes" if fine else "NO"))
    if not fine:
        return False
    print("  the row in the catalog's form:")
    print("    static const struct kui_game_vga_edit kui_port_split_%s[] = {" % row["label"])
    for address, want, store, text in edits(row):
        print("        {0x%06x, 0x%04x, 0x%04x},   /* %08x: %s */" % (address - BASE, want, store, address, text))
    print("    };")
    print("    {\"%s\", \"%s\", '%s', %du, 0x%08xu," % (product.rstrip(), version.rstrip(), letters[0], len(image), crc))
    print("        kui_port_split_%s," % row["label"])
    print("        sizeof(kui_port_split_%s) / sizeof(kui_port_split_%s[0])," % (row["label"], row["label"]))
    print("        NULL, 0, NULL, 0},")
    return True


def main():
    results = [one(path) for path in sys.argv[1:]]
    print("%d of %d as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
