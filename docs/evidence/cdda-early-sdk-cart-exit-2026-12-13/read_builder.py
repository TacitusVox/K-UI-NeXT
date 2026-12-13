#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Find the early SDK read command builder and what it does to the cache.

Usage: python3 -I read_builder.py <1ST_READ.BIN> [...]
The builder's literal pool holds 1FFFFFFF, A0000000, the address of the GD
REQUEST wrapper and two cache routines. This prints those addresses, the
command numbers the builder loads, the word it stores as the fourth
parameter, and which cache instruction each routine loops over. It prints
addresses and instruction names only.
"""
import struct
import sys

BASE = 0x8C010000
OPS = {0x0093: "ocbi", 0x00A3: "ocbp", 0x00B3: "ocbwb", 0x00C3: "movca.l"}


def loop_op(data, address):
    start = address - BASE
    for at in range(start, start + 0x80, 2):
        word = struct.unpack_from("<H", data, at)[0]
        if (word & 0xF0FF) in OPS:
            return OPS[word & 0xF0FF], BASE + at
    return None, 0


def main():
    for path in sys.argv[1:]:
        data = open(path, "rb").read()
        key = struct.pack("<II", 0x1FFFFFFF, 0xA0000000)
        at = data.find(key)
        found = 0
        while at >= 0:
            wrapper, first, second = struct.unpack_from("<III", data, at + 8)
            if all(BASE <= x < BASE + len(data) for x in (wrapper, first, second)):
                found += 1
                print("%s: literal pool %08X, REQUEST wrapper %08X" % (
                    path.split("/")[-2], BASE + at, wrapper))
                for name, routine in (("aligned buffer", first), ("other buffer", second)):
                    op, where = loop_op(data, routine)
                    print("  %s: routine %08X, first cache instruction %s at %08X" % (
                        name, routine, op, where))
            at = data.find(key, at + 4)
        if not found:
            print("%s: builder literal pool not found" % path.split("/")[-2])


if __name__ == "__main__":
    main()
