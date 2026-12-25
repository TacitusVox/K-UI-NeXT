#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the fault pages' dump rows with what the reader's code says they show.

Usage: python3 -I dump_rows.py <pages.txt> <resident-sci.bin>
pages.txt is the round's hand copy of the two pages. resident-sci.bin is the
low resident of a local build whose module bytes equal the delivered module
(it is build output and is not committed). The page takes FROM as the word in
its R12 column plus 0x410 and prints 128 bytes from there.
"""
import struct
import sys

LOW = 0x8C004000


def pages(path):
    out, name, rows, values = {}, None, None, None
    lines = open(path).read().splitlines()
    for i, line in enumerate(lines):
        if line.startswith("== "):
            name = line.strip("= ")
        elif line.startswith("R10 R9 R8 SP FROM") and name not in out:
            values = lines[i + 1].split()
            rows = []
            for more in lines[i + 2:]:
                words = more.split()
                if not words or any(len(w) != 8 for w in words):
                    break
                rows += words
            out[name] = (values, bytes.fromhex("".join(rows)))
    return out


def main():
    resident = open(sys.argv[2], "rb").read()
    for name, (values, dump) in pages(sys.argv[1]).items():
        source = int(values[4], 16)
        print("%s: FROM %08X, %d dump bytes on the page" % (name, source, len(dump)))
        if LOW <= source and source + len(dump) <= LOW + len(resident):
            held = resident[source - LOW:source - LOW + len(dump)]
            print("  inside the low resident image; page bytes equal the resident's: %s" % (held == dump))
        else:
            words = struct.unpack("<%dI" % (len(dump) // 4), dump)
            unused = sum(1 for w in words if w == 0xFFFFFFFF)
            rest = [w for w in words if w not in (0xFFFFFFFF, 0)]
            print("  outside the low resident image (IP.BIN is loaded at 8C008000)")
            print("  %d words FFFFFFFF, then %s" % (unused, " ".join("%08X" % w for w in rest)))
            if len(rest) == 3:
                print("  read as the boot record's track table tail: first track %d, last track %d, lead-out FAD %d" % (
                    (rest[0] >> 16) & 0xFF, (rest[1] >> 16) & 0xFF, rest[2] & 0xFFFFFF))
        pointer = struct.unpack_from("<I", dump, 0x1C)[0]
        print("  page 2 follows the word at FROM+1C minus 32: %08X" % ((pointer - 32) & 0xFFFFFFFF))


if __name__ == "__main__":
    main()
