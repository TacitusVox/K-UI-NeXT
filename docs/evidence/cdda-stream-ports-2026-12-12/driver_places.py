#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The sound memory MANATEE 2.00.09's own code names, and whether any of it
lies where the CD music reader keeps its ring (0x16000 to 0x17FFF).

usage: python3 -I driver_places.py MANATEE.DRV

MANATEE.DRV is the driver the seven programs load (36,160 bytes, the
owner's file: read, never copied). Printed: addresses the code names and
how often. No driver bytes.

The file is a 32-byte header ("SDRV") and then the image, ARM7 code that
runs from address 0 of the sound memory. An address is named either by a
literal word that an `ldr rN,[pc,#k]` loads, or by a `mov rN,#value`.
Both are listed for 0x12800 to 0x1FFFF.

What it shows: the one-shot port records begin at 0x12800 and the stream
port records at 0x13800, 64 records of 0x40 bytes apart, whatever the
split; a one-shot command checks its port against the count first, and
the check is one too wide: a port equal to the count passes, and that
port's channel registers are the first stream port's (the games' library
refuses such a port before any command: library-run.txt); the three areas
named above the records are not indexed by a port: a table at 0x14000
indexed by a command byte times 8, a ring at 0x14800 whose index is masked
with 0x7FF, and a ring at 0x15000 whose index is masked with 0xFFF, the
highest; nothing names 0x16000 to 0x17FFF, and no aligned word of the
image holds such a value at all; 0x18000 is named three times: stored
once, where the driver tells the game free memory begins, and compared
twice with a pointer, which is not used when it is lower.

A static reading. It does not see an address the code computes from a
lower base and an index; driver_split.py's model run is the complement.
"""
import hashlib
import struct
import sys


def main():
    whole = open(sys.argv[1], "rb").read()
    print("driver %s, %d bytes" % (hashlib.sha256(whole).hexdigest(), len(whole)))
    if whole[:4] != b"SDRV":
        print("not a driver file: no SDRV header")
        return 1
    data = whole[0x20:]
    words = struct.unpack_from("<%dI" % (len(data) // 4), data)
    print("version %d.%02x.%02x, image %d bytes" % (data[0x20], data[0x21], data[0x22], len(data)))

    literal, moved, queue, free, table, ring = {}, {}, [], [], [], []
    for i, w in enumerate(words):
        at = 4 * i
        if w & 0x0F7F0000 == 0x051F0000:            # ldr rN,[pc,#+-k]
            offset = w & 0xFFF
            target = at + 8 + (offset if w & 0x00800000 else -offset)
            if 0 <= target <= len(data) - 4:
                value = struct.unpack_from("<I", data, target)[0]
                literal[value] = literal.get(value, 0) + 1
        elif w & 0xFFE00000 == 0xE3A00000:          # mov rN,#value
            turn, low = 2 * (w >> 8 & 15), w & 255
            value = (low >> turn | low << (32 - turn)) & 0xFFFFFFFF if turn else low
            moved[value] = moved.get(value, 0) + 1
            if value == 0x15000:
                queue.append(at)
            if value == 0x18000:
                free.append(at)
            if value == 0x14000:
                table.append(at)
            if value == 0x14800:
                ring.append(at)

    def show(name, table):
        near = sorted(v for v in table if 0x12800 <= v < 0x20000)
        print("%s, 0x12800 to 0x1ffff: %s" % (name, " ".join("%05x(%d)" % (v, table[v]) for v in near)))
        return near

    named = show("literals loaded", literal) + show("mov values", moved)
    good = True

    fine = 0x12800 in named and 0x13800 in named and 0x13800 - 0x12800 == 64 * 0x40
    good &= fine
    print("the one-shot records at 12800 and the stream records at 13800 are named, 64 x 0x40 bytes apart: %s" % (
        "yes" if fine else "NO"))

    def loaded(i):
        """The literal an `ldr rN,[pc,#k]` at word i loads, or None."""
        w = words[i]
        if w & 0x0F7F0000 != 0x051F0000:
            return None
        offset = w & 0xFFF
        target = 4 * i + 8 + (offset if w & 0x00800000 else -offset)
        return struct.unpack_from("<I", data, target)[0] if 0 <= target <= len(data) - 4 else None

    # A one-shot command: the count (the byte at 0x12061, r4), the port
    # (r0) against it, then the port's record.
    shots = [4 * i for i in range(4, len(words) - 5)
             if words[i] == 0xE1540000 and words[i + 1] == 0x43A01010 and words[i + 2] & 0xFF000000 == 0x4A000000
             and words[i + 3] == 0xE3A04B4A and words[i + 4] == 0xE3A05040 and words[i + 5] == 0xE0254590]
    counted = [a for a in shots if loaded(a // 4 - 4) == 0x12061 and words[a // 4 - 3] == 0xE5D44000
               and words[a // 4 - 2] == 0xE31400FF and words[a // 4 - 1] == 0x01A0F00E]
    fine = len(shots) >= 1 and counted == shots
    good &= fine
    print("cmp r4,r0; movmi r1,#0x10; bmi; mov r4,#0x12800; mov r5,#0x40; mla r5,r0,r5,r4 at: %s" % (
        " ".join("%05x" % a for a in shots)))
    print("  before each: ldr r4,=0x12061; ldrb r4,[r4]; tst r4,#0xff; moveq pc,lr (the one-shot count; none: leave): %s" % (
        "yes" if counted == shots else "NO, only at %s" % " ".join("%05x" % a for a in counted)))
    print("  a one-shot command refuses a port above the count with error 0x10, and its record is 12800 + 0x40 x port: %s" % (
        "yes" if fine else "NOT FOUND"))
    print("  a port equal to the count passes: count - port is not negative there. The check is one too wide")
    # The port's channel registers: [0x12064] + 0x80 x port.
    reach = [a for a in shots if any(
        loaded(a // 4 + k) == 0x12064 and words[a // 4 + k + 1] == 0xE5988000 and words[a // 4 + k + 2] == 0xE0888380
        for k in range(6, 16))]
    fine = len(reach) >= 1
    good &= fine
    print("  then ldr r8,=0x12064; ldr r8,[r8]; add r8,r8,r0,lsl #7 (the port's channel registers: the one-shot base"
          " + 0x80 x port) at %d of them: %s" % (len(reach), " ".join("%05x" % a for a in reach)))
    print("  so the port equal to the count has the first stream port's registers: %s" % ("yes" if fine else "NOT FOUND"))

    below = [v for v in named if v < 0x18000]
    fine = bool(below) and max(below) == 0x15000 and len(queue) == 1
    mask = None
    if fine:
        # The queue's read: ldr r1,[r0,r2] with r0 = 0x15000, then the index
        # stepped by 4 and masked with a literal.
        at = queue[0]
        for k in range(1, 12):
            w = words[at // 4 + k]
            if w & 0x0F7F0000 == 0x051F0000 and words[at // 4 + k + 1] == 0xE2822004 and words[at // 4 + k + 2] == 0xE0022000:
                offset = w & 0xFFF
                mask = struct.unpack_from("<I", data, at + 4 * k + 8 + (offset if w & 0x00800000 else -offset))[0]
        fine = mask == 0xFFF
    good &= fine
    print("the highest work area named is 15000, once, at %s; its index is stepped by 4 and masked with %s: it ends at 15fff: %s" % (
        " ".join("%05x" % q for q in queue), "%x" % mask if mask is not None else "?", "yes" if fine else "NO"))

    # The two areas between the records and that queue, and what indexes
    # them. 0x14000: cleared at the start (0x20 words, and 0x20 more at
    # 0x14080), then read at a byte of the command shifted left by 3.
    cleared = [a for a in table if words[a // 4 + 1] == 0xE3A00000 and words[a // 4 + 2] == 0xE3A01020
               and words[a // 4 + 3] == 0xE48C0004]
    indexed = [a for a in table if words[a // 4 - 1] & 0xFFFF0FF0 == 0xE1A00180     # lsl rN,rN,#3
               and (words[a // 4 + 1] & 0xFFF00FF0 == 0xE0800000                     # add rA,rA,rN
                    or words[a // 4 + 1] & 0xFFF00FF0 == 0xE7900000)]                # ldr rA,[rB,rN]
    fine = len(table) == 3 and len(cleared) == 1 and len(indexed) == 2
    good &= fine
    print("14000 is moved at %s: cleared at %s (0x20 words), read at %s at an index shifted left by 3"
          " (a byte: 147f8 at most): %s" % (" ".join("%05x" % a for a in table), " ".join("%05x" % a for a in cleared),
                                             " ".join("%05x" % a for a in indexed), "yes" if fine else "NO"))
    # 0x14800: a ring of 0x10-byte entries; the index is stepped by 0x10
    # and masked with a literal.
    step = [a for a in ring if any(words[a // 4 - k] == 0xE2877010 for k in range(1, 5))
            and any(words[a // 4 - k] == 0xE0077005 and loaded(a // 4 - k - 1) == 0x7FF for k in range(1, 4))]
    fine = len(ring) == 2 and len(step) == 1
    good &= fine
    print("14800 is moved at %s: a ring of 0x10-byte entries, its index stepped by 0x10 and masked with 7ff (at %s):"
          " it ends at 14fff: %s" % (" ".join("%05x" % a for a in ring), " ".join("%05x" % a for a in step),
                                    "yes" if fine else "NO"))

    inside = [v for v in named if 0x16000 <= v < 0x18000]
    fine = not inside and 0x18000 in named
    good &= fine
    print("nothing in the image names an address from 16000 to 17fff, and 18000 is named: %s" % ("yes" if fine else "NO %s" % inside))

    held = [4 * i for i, w in enumerate(words) if 0x16000 <= w < 0x18000]
    fine = not held
    good &= fine
    print("aligned words of the image, code or data, with a value from 16000 to 17fff: %d: %s" % (
        len(held), "none" if fine else "AT " + " ".join("%05x" % a for a in held)))

    # What the code does with 0x18000: `str rN,[rM]` two words on, or
    # `cmp rA,rN` next and then a conditional (mi) way out.
    stored = [a for a in free if words[a // 4 + 2] & 0x0FF00FFF == 0x05800000
              and words[a // 4 + 2] >> 12 & 15 == words[a // 4] >> 12 & 15]
    compared = [a for a in free if words[a // 4 + 1] & 0x0FF0FFF0 == 0x01500000
                and words[a // 4 + 1] & 15 == words[a // 4] >> 12 & 15
                and words[a // 4 + 2] >> 28 == 4]
    fine = len(free) == 3 and len(stored) == 1 and len(compared) == 2
    good &= fine
    print("18000 is moved at %s: stored at %s, and at %s compared with a pointer that is not used when lower: %s" % (
        " ".join("%05x" % a for a in free), " ".join("%05x" % a for a in stored),
        " ".join("%05x" % a for a in compared), "yes" if fine else "NO"))
    print("as expected: %s" % ("yes" if good else "NO"))
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
