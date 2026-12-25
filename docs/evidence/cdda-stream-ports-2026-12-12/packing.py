#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Find, in a game's sound library, the routine that turns one queued command
into the sound driver's 16-byte record, and print how it packs it.

usage: python3 -I packing.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses and instruction words, no game bytes.

The routine is known by its shape: it stores one byte at the record's start
(the command's code, from the queue entry's word at +8) and copies 14 bytes
from the entry's +12 to the record's +2 ("mov #14,r6", "add #12,r5",
"add #2,r4" around one call). So the three counts the split routine writes at
+4, +5 and +6 of its command lie at +2, +3 and +4 of the driver's record,
where the driver's handler of command 0x8D reads them.
"""
import hashlib
import struct
import sys

BASE = 0x8C010000


def main():
    for path in sys.argv[1:]:
        data = open(path, "rb").read()
        words = struct.unpack_from("<%dH" % (len(data) // 2), data)
        found = []
        for i, word in enumerate(words):
            if word != 0xE60E:          # mov #14,r6
                continue
            near = words[max(0, i - 12):i + 20]
            if 0x750C in near and 0x7402 in near:   # add #12,r5 ; add #2,r4
                lo = max(0, i - 12)
                stores = [BASE + 2 * (lo + k) for k, w in enumerate(near) if w & 0xF00F == 0x2000]   # mov.b Rm,@Rn
                loads = [BASE + 2 * (lo + k) for k, w in enumerate(near) if w & 0xF00F == 0x5002]    # mov.l @(8,Rm),Rn
                found.append((BASE + 2 * i, stores, loads))
        print("%s %d bytes" % (hashlib.sha256(data).hexdigest(), len(data)))
        if not found:
            print("  no such routine")
        for at, stores, loads in found:
            print("  mov #14,r6 at %08x, with add #12,r5 and add #2,r4 beside it; byte store at %s; load of the entry's +8 at %s" % (
                at, " ".join("%08x" % a for a in stores) or "none", " ".join("%08x" % a for a in loads) or "none"))


if __name__ == "__main__":
    main()
