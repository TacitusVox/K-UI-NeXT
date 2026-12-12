#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How MANATEE 1.01.38 gives a playing port its channel, and which of its
ports Jet Coaster Dream plays on.

usage: python3 -I pool_order.py MANATEE.DRV [1ST_READ.BIN]

MANATEE.DRV is the sound driver Jet Coaster Dream names (33,328 bytes) and
1ST_READ.BIN is that game's program (the owner's files: read, never
copied). Printed: addresses and instruction words of the few instructions
named. No other bytes.

The driver file is a 32-byte header ("SDRV") and then the image, ARM7 code
that runs from address 0 of the sound memory: the addresses printed are
the image's. Each place is found by its instruction words, exactly once in
the image:

  - the start-up's loop that fills the pool at 0x12080: 16 entries of 12
    bytes, owner word (+4) cleared, register base (+8) 0x00801800 and 0x80
    more an entry, which is channel 48 and up;
  - the play routine's search: from entry 0 up, the first whose owner word
    is 0, sixteen at most;
  - the take: the entry's index into the record (+3), the record into the
    entry's owner word (+4), and index + 0x30 as the channel's number;
  - the release, which clears the owner word, and its callers; one is the
    timer service's routine for a sound that has played out;
  - the one-shot play: a record of 0x58 bytes a port, eight ports, kind 1;
  - the stream play: a record of 0xB0 bytes a port, two halves of 0x58,
    kinds 2 and 3: a stereo stream owns two entries;
  - the command table: command 17 is the one-shot play, 33 the stream play.

With the program: its play routine sends command 17.

So a one-shot port that plays owns one entry, the lowest free one. A game
that plays on N one-shot ports and opens no stream port never owns an
entry above N - 1. The reader's MANATEE 1 rule takes channels 61 and 62,
entries 13 and 14 (src/loader/toy_cdda_output.c, records()). Read, not
run.
"""
import hashlib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, load  # noqa: E402

POOL = 0x12080


def find(words, pattern):
    """Offsets where the pattern lies; an item is a word, or (word, mask)."""
    out = []
    for i in range(len(words) - len(pattern) + 1):
        for k, want in enumerate(pattern):
            value, mask = want if isinstance(want, tuple) else (want, 0xFFFFFFFF)
            if words[i + k] & mask != value:
                break
        else:
            out.append(4 * i)
    return out


def literal(data, at):
    """The word an ARM `ldr rN,[pc,#+-k]` at `at` loads."""
    word = struct.unpack_from("<I", data, at)[0]
    offset = word & 0xFFF
    return struct.unpack_from("<I", data, at + 8 + (offset if word & 0x00800000 else -offset))[0]


LDR_PC = (0xE51F0000, 0xFF7F0000)   # ldr rN,[pc,#+-k], any register


def main():
    whole = open(sys.argv[1], "rb").read()
    print("driver %s, %d bytes" % (hashlib.sha256(whole).hexdigest(), len(whole)))
    if whole[:4] != b"SDRV":
        print("not a driver file: no SDRV header")
        return 1
    data = whole[0x20:]
    print("version %d.%02x.%02x, dated %s" % (data[0x20], data[0x21], data[0x22], data[0x50:0x5A].decode("ascii", "replace")))
    words = struct.unpack_from("<%dI" % (len(data) // 4), data)
    good = True

    fill = find(words, [LDR_PC, LDR_PC, 0xE3A01010, 0xE58A6000, 0xE58A6004, 0xE58A2008,
                        0xE2511001, (0x08BD0000, 0xFFFF0000), 0x01A0F00E, 0xE28AA00C, 0xE2822080])
    fine = len(fill) == 1 and literal(data, fill[0]) == POOL and literal(data, fill[0] + 4) == 0x00801800
    good &= fine
    if fine:
        at = fill[0]
        print("the start-up fills the pool at %05x:" % at)
        print("  %05x %08x  ldr sl,=%08x            the pool" % (at, words[at // 4], literal(data, at)))
        print("  %05x %08x  ldr r2,=%08x            channel 48's registers" % (at + 4, words[at // 4 + 1], literal(data, at + 4)))
        print("  %05x e3a01010  mov r1,#16                  16 entries" % (at + 8))
        print("  %05x e58a6004  str r6,[sl,#4]              the owner word" % (at + 16))
        print("  %05x e58a2008  str r2,[sl,#8]              the entry's register base" % (at + 20))
        print("  %05x e28aa00c  add sl,sl,#12               the next entry" % (at + 36))
        print("  %05x e2822080  add r2,r2,#0x80             the next channel" % (at + 40))
    print("  found once, with those two literals: %s" % ("yes" if fine else "NO (%d places)" % len(fill)))

    search = find(words, [LDR_PC, 0xE3A09000, 0xE59A6004, 0xE3560000, 0x059AB008, (0x0A000000, 0xFF000000),
                          0xE28AA00C, 0xE2899001, 0xE3590010, 0x1AFFFFF7])
    fine = len(search) == 1 and literal(data, search[0]) == POOL
    good &= fine
    take = None
    if fine:
        at = search[0]
        branch = words[at // 4 + 5] & 0xFFFFFF
        take = at + 20 + 8 + 4 * branch
        print("the play handler's search at %05x:" % at)
        print("  %05x %08x  ldr sl,=%08x            the pool" % (at, words[at // 4], literal(data, at)))
        print("  %05x e3a09000  mov sb,#0                   from entry 0" % (at + 4))
        print("  %05x e59a6004  ldr r6,[sl,#4]              the owner word" % (at + 8))
        print("  %05x e3560000  cmp r6,#0" % (at + 12))
        print("  %05x %08x  beq %05x                   free: take it" % (at + 20, words[at // 4 + 5], take))
        print("  %05x e28aa00c  add sl,sl,#12               else the next entry" % (at + 24))
        print("  %05x e2899001  add sb,sb,#1" % (at + 28))
        print("  %05x e3590010  cmp sb,#16                  sixteen at most" % (at + 32))
        print("  %05x 1afffff7  bne %05x" % (at + 36, at + 8))
    print("  found once, with the pool's literal: %s" % ("yes" if fine else "NO (%d places)" % len(search)))

    taken = find(words, [0xE5CC5002, 0xE5CC9003, 0xE5CA5000, 0xE5CA0001, 0xE58AC004, 0xE5DC6000, 0xE3866001,
                         0xE5CC6000, 0xE2896030])
    fine = len(taken) == 1 and taken[0] == take
    good &= fine
    if fine:
        at = taken[0]
        print("the take at %05x, where the search branches:" % at)
        print("  %05x e5cc9003  strb sb,[ip,#3]             the entry's index into the port's record" % (at + 4))
        print("  %05x e58ac004  str ip,[sl,#4]              the port's record into the owner word" % (at + 16))
        print("  %05x e3866001  orr r6,r6,#1                the port plays" % (at + 24))
        print("  %05x e2896030  add r6,sb,#0x30             the channel: 48 + index" % (at + 32))
    print("  found once, at the search's branch target: %s" % ("yes" if fine else "NO"))

    # The handler reaches the search only for a port that is not playing.
    fine = False
    if search:
        at = search[0]
        for back in range(4, 0x40, 4):
            w = words[(at - back) // 4:(at - back) // 4 + 3]
            if w[0] == 0xE5DC6000 and w[1] == 0xE3160001 and w[2] & 0xFF000000 == 0x0A000000:
                target = at - back + 8 + 8 + 4 * (w[2] & 0xFFFFFF)
                if target == at:
                    fine = True
                    print("before it, at %05x: ldrb r6,[ip]; tst r6,#1; beq %05x: the search runs for a port that is not playing;" % (
                        at - back, at))
                    print("  a port that plays keeps the entry its record names")
                    break
    good &= fine
    print("  so a record owns one entry at most: %s" % ("yes" if fine else "NOT FOUND"))
    test = search[0] - back if fine else None

    def calls(target):
        """Image offsets of the bl instructions that call target."""
        out = []
        for i, w in enumerate(words):
            if w & 0xFF000000 == 0xEB000000:
                step = w & 0xFFFFFF
                if step & 0x800000:
                    step -= 0x1000000
                if 4 * i + 8 + 4 * step == target:
                    out.append(4 * i)
        return out

    # The release: the owner word and the entry's first word cleared.
    freed = find(words, [0xE58C603C, 0xE58C6038, 0xE58C6030, 0xE58A6004, 0xE58A6000])
    users = calls(freed[0]) + calls(freed[0] + 12) if len(freed) == 1 else []
    fine = len(freed) == 1 and len(users) == 6
    good &= fine
    if len(freed) == 1:
        at = freed[0]
        print("the release at %05x (entered there and at %05x):" % (at, at + 12))
        print("  %05x e58a6004  str r6,[sl,#4]              the owner word, with r6 = 0" % (at + 12))
        print("  %05x e58a6000  str r6,[sl]                 the entry's first word" % (at + 16))
        print("  called at: %s" % " ".join("%05x" % u for u in sorted(users)))
    print("  found once, with six calls: %s" % ("yes" if fine else "NO"))

    # The timer service ends a one-shot that has played out, and releases its entry.
    service = find(words, [0xE3A05008, (0xEB000000, 0xFF000000), 0xE3100001, (0x1B000000, 0xFF000000), 0xE5CC0000,
                           0xE28CC058, 0xE2555001, 0x1AFFFFF8])
    fine = len(service) == 1
    if fine:
        at = service[0]
        ended = at + 12 + 8 + 4 * (words[at // 4 + 3] & 0xFFFFFF)
        inside = [u for u in users if ended < u < ended + 0x80]
        fine = len(inside) == 1
        if fine:
            print("the service's loop at %05x: eight records, 0x58 apart; for one that plays it calls %05x," % (at, ended))
            print("  which keys the channel off when the sound has played out and calls the release at %05x" % inside[0])
    good &= fine
    print("  found once: a one-shot that ends gives its entry back: %s" % ("yes" if fine else "NO"))

    # The one-shot play: eight records of 0x58 bytes, kind 1.
    shot = find(words, [0xE92D4000, LDR_PC, 0xE3A07058, 0xE2000007, 0xE02CC097, 0xE3A00001])
    fine = len(shot) == 1 and literal(data, shot[0] + 4) == 0x11000 and test is not None and any(
        shot[0] < c < shot[0] + 0x40 for c in calls(test))
    good &= fine
    if fine:
        at = shot[0]
        print("the one-shot play at %05x:" % at)
        print("  %05x %08x  ldr ip,=00011000            the one-shot records" % (at + 4, words[at // 4 + 1]))
        print("  %05x e3a07058  mov r7,#0x58                0x58 bytes a record" % (at + 8))
        print("  %05x e2000007  and r0,r0,#7                the port, 0..7: eight records" % (at + 12))
        print("  %05x e3a00001  mov r0,#1                   the entry's kind" % (at + 20))
        print("  %05x            bl %05x                    the test and the search above" % (
            [c for c in calls(test) if at < c < at + 0x40][0], test))
    print("  found once: one record, so one entry, a one-shot port: %s" % ("yes" if fine else "NO"))

    # The stream play: eight records of 0xB0 bytes, two halves, kinds 2 and 3.
    stream = find(words, [0xE92D4000, LDR_PC, LDR_PC, 0xE2008007, 0xE02CC798, 0xE3A00002])
    half = find(words, [0xE28CC058, 0xE3A0200F, 0x83A00003, (0x8A000000, 0xFF000000)])
    fine = (len(stream) == 1 and literal(data, stream[0] + 4) == 0x112C0 and literal(data, stream[0] + 8) == 0xB0
            and len(half) == 1)
    good &= fine
    if fine:
        at = stream[0]
        print("the stream play at %05x:" % at)
        print("  %05x %08x  ldr ip,=000112c0            the stream records" % (at + 4, words[at // 4 + 1]))
        print("  %05x %08x  ldr r7,=000000b0            0xB0 bytes a record: two halves of 0x58" % (at + 8, words[at // 4 + 2]))
        print("  %05x e3a00002  mov r0,#2                   the first half's kind" % (at + 20))
        print("  %05x e28cc058  add ip,ip,#0x58             the second half, for a stereo stream" % half[0])
        print("  %05x 83a00003  movhi r0,#3                 its kind: it takes an entry of its own" % (half[0] + 8))
    print("  found once: a stream port can own two entries: %s" % ("yes" if fine else "NO"))

    # The command table: code * 4 added to the table's address.
    table = find(words, [0xE21000FF, 0xE1A00100, 0xE3500C02, (0x2A000000, 0xFF000000), 0xE28F3028, 0xE3500C01,
                         0x21A0F00E, 0xE0833000, 0xE1A0F003])
    fine = len(table) == 1 and len(shot) == 1 and len(stream) == 1
    if fine:
        base = table[0] + 16 + 8 + 0x28

        def handler(code):
            w = words[(base + 4 * code) // 4]
            return base + 4 * code + 8 + 4 * (w & 0xFFFFFF) if w & 0xFF000000 == 0xEA000000 else None

        one, one_end, two, two_end = handler(17), handler(18), handler(33), handler(34)
        fine = (None not in (one, one_end, two, two_end)
                and [c for c in calls(shot[0]) if one <= c < one_end] == calls(shot[0])
                and [c for c in calls(stream[0]) if two <= c < two_end] == calls(stream[0])
                and len(calls(shot[0])) == 1 and len(calls(stream[0])) == 1)
        if fine:
            print("the command table at %05x (the code times 4 is added at %05x):" % (base, table[0] + 28))
            print("  command 17 -> %05x, which calls the one-shot play at %05x" % (one, calls(shot[0])[0]))
            print("  command 33 -> %05x, which calls the stream play at %05x" % (two, calls(stream[0])[0]))
    good &= fine
    print("  each play has one call, in its command's routine: %s" % ("yes" if fine else "NO"))

    if len(sys.argv) > 2:
        good &= program(sys.argv[2])
    print("as expected: %s" % ("yes" if good else "NO"))
    return 0 if good else 1


def program(path):
    """Jet Coaster Dream's play routine sends command 17."""
    image, digest, row = load(path)
    print("program %s, %d bytes" % (digest, len(image)))
    if row is None or row["id"] != "606":
        print("  not the Jet Coaster Dream program of programs.py")
        return False

    def half(address):
        return struct.unpack_from("<H", image, address - BASE)[0]

    def pooled(address):
        """The word a `mov.l @(disp,PC),rN` at address loads."""
        return struct.unpack_from("<I", image, ((address + 4) & ~3) + 4 * (half(address) & 0xFF) - BASE)[0]

    play = row["play"]         # the game's play routine: port-sweep.txt lists its calls
    good = (half(play + 0x2E) == 0xD346 and pooled(play + 0x2E) == row["table"]
            and half(play + 0x34) == 0xD245 and half(play + 0x3C) == 0x420B)
    library = pooled(play + 0x34) if good else 0
    if good:
        print("  the game's play routine %08x loads the handle table %08x and calls %08x first (jsr at %08x)" % (
            play, row["table"], library, play + 0x3C))
        end = library
        while half(end) != 0x000B and end < library + 0x100:
            end += 2
        seventeen = [a for a in range(library, end, 2) if half(a) & 0xF0FF == 0xE011]
        good = (len(seventeen) == 1 and half(seventeen[0]) == 0xE311 and half(seventeen[0] - 2) == 0xD213
                and half(seventeen[0] + 4) == 0x2232)
        if good:
            at = seventeen[0]
            print("    %08x d213  mov.l =%08x,r2       the command record" % (at - 2, pooled(at - 2)))
            print("    %08x e311  mov #17,r3               the command" % at)
            print("    %08x 2232  mov.l r3,@r2             into the record's first word" % (at + 4))
    print("  the game's sounds are command 17, the one-shot play: %s" % ("yes" if good else "NO"))
    if good:
        print("  it opens 8 one-shot ports and no stream port (port-kinds.txt): entries 0..7 at most;")
        print("  the reader's rule takes entries 13 and 14")
    return good


if __name__ == "__main__":
    sys.exit(main())
