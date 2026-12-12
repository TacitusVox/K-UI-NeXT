#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Give a MANATEE 2 sound driver the host command that sets its port split,
on an ARM7 model, and print what the driver then holds.

usage: python3 -I driver_split.py REPO_ROOT DRIVER_FILE

The driver file is the owner's (a game's MANATEE.DRV). It is read and never
copied: what is printed is addresses, counts and hashes, no driver bytes.
Needs the Python packages unicorn and capstone. The model is tools/
manatee_read.py's (class Run): the image at 0, the sound chip's registers at
0x00800000, the driver started at its reset vector and given timer interrupts.

For each split asked for, one fresh run: start-up, then one record written in
the driver's host command buffer (0x12200, 16 bytes a record: the code in
byte 0, its three counts in bytes 2, 3 and 4), the buffer's flag byte
0x12400 set, and timer interrupts until the driver clears the flag. Printed:
the split bytes 0x12060..62, the two base words 0x12064 and 0x12068, whether
the CD-music output's rule for MANATEE 2 holds (records() in
src/loader/toy_cdda_output.c, written again here), the first word of the two
stream-port records the output would take, the chip registers written while
the command ran and in 882 timer interrupts after it, and whether anything
from 0x16000 to 0x17FFF (the ring's place) was touched.

Last, one run with two commands one after the other, as a game's start
gives them: the library's own (48, 8, 8) from its initializer, then the
game's.

What this is not: a console result, or the driver under a game's sound data.
No bank is loaded and no sound is played.
"""
import hashlib
import importlib.util
import os
import struct
import sys


def load_tool(root):
    spec = importlib.util.spec_from_file_location("manatee_read", os.path.join(root, "tools", "manatee_read.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def rule(memory):
    """records() for MANATEE 2: 1 a pair is proved, 2 proved and no pair, 0 not proved."""
    word = struct.unpack_from("<I", memory, 0x12060)[0]
    other = struct.unpack_from("<I", memory, 0x12068)[0]
    streams = word >> 16 & 255
    if streams > 16 or (word & 255) + (word >> 8 & 255) + streams != 64:
        return 0, None
    if streams < 2:
        return 2, None
    if other != 0x00800000 + 0x80 * (64 - streams):
        return 0, None
    return 1, [0x13800 + 0x40 * (streams - 2 + side) for side in range(2)]


def one(tool, image, split):
    from unicorn.arm_const import UC_ARM_REG_PC
    run = tool.Run(image)
    if not run.go(0, 3000000) or run.fault:
        return "start-up did not run (fault %s)" % (run.fault,)
    mu = run.mu
    lines = []
    start = bytes(mu.mem_read(0, 0x20000))
    lines.append("  after start-up: split %d/%d/%d, bases %08x %08x" % (
        start[0x12060], start[0x12061], start[0x12062],
        struct.unpack_from("<I", start, 0x12064)[0], struct.unpack_from("<I", start, 0x12068)[0]))
    if split is not None:
        record = bytearray(16)
        record[0] = 0x8d
        record[2], record[3], record[4] = split
        mu.mem_write(0x12200, bytes(record))
        mu.mem_write(0x12400, b"\x01")
    run.phase = "timer"
    run.touched["timer"] = set()
    mark = len(run.chip_writes)
    taken = 0
    done = None
    for count in range(4000):
        if not run.interrupt(2):
            # The driver has interrupts masked: let it run on.
            if not run.go(mu.reg_read(UC_ARM_REG_PC), 2000) or run.fault:
                break
            continue
        taken += 1
        if not run.go(mu.reg_read(UC_ARM_REG_PC), 4000) or run.fault:
            break
        if split is not None and done is None and bytes(mu.mem_read(0x12400, 1)) == b"\x00" and \
                bytes(mu.mem_read(0x12200, 1)) == b"\x00":
            done = taken
            during = run.chip_writes[mark:]
            mark = len(run.chip_writes)
            left = 882
        if done is not None or split is None:
            if split is None and done is None:
                done, during, left = 0, [], 882
            left -= 1
            if not left:
                break
    if run.fault:
        return "\n".join(lines + ["  FAULT at %x (pc %x)" % run.fault])
    if done is None:
        return "\n".join(lines + ["  the driver did not take the command in %d interrupts" % taken])
    after = bytes(mu.mem_read(0, 0x20000))
    proved, records = rule(after)
    lines.append("  the command was taken within %d timer interrupts" % done if split is not None else "  no command sent")
    lines.append("  split %d/%d/%d, bases %08x %08x, counts at 0x12484/8c/94: %d %d %d" % (
        after[0x12060], after[0x12061], after[0x12062],
        struct.unpack_from("<I", after, 0x12064)[0], struct.unpack_from("<I", after, 0x12068)[0],
        struct.unpack_from("<I", after, 0x12484)[0], struct.unpack_from("<I", after, 0x1248c)[0],
        struct.unpack_from("<I", after, 0x12494)[0]))
    text = {0: "NOT proved", 1: "a pair is proved", 2: "proved, and no two stream ports (reason 4, detail 1)"}[proved]
    lines.append("  the output's rule: %s" % text)
    if records:
        lines.append("  its two records: %s, first words %s; channels %s" % (
            " ".join("%05x" % r for r in records),
            " ".join("%08x" % struct.unpack_from("<I", after, r)[0] for r in records),
            " ".join("%d" % ((struct.unpack_from("<I", after, 0x12068)[0] - 0x800000) // 0x80 + (r - 0x13800) // 0x40) for r in records)))
    def channels(writes):
        seen = {}
        for phase, register, value in writes:
            if register < 0x2000:
                seen.setdefault(register >> 7, set()).add(register & 0x7f)
        return seen
    for name, writes in (("while the command ran", during), ("in 882 timer interrupts after it", run.chip_writes[mark:])):
        seen = channels(writes)
        top = {c: sorted(r) for c, r in seen.items() if c >= 62}
        lines.append("  channel registers written %s: %d channels%s" % (
            name, len(seen), "".join("; channel %d registers %s" % (c, " ".join("+%02x" % r for r in rs)) for c, rs in sorted(top.items()))))
    ring = sorted(a for a in run.touched["timer"] if 0x16000 <= a < 0x18000)
    lines.append("  0x16000..0x17fff touched: %s" % ("no" if not ring else "YES, first at %x" % ring[0]))
    return "\n".join(lines)


def sequence(tool, image, splits):
    """One run, the commands one after the other: the split after each."""
    from unicorn.arm_const import UC_ARM_REG_PC
    run = tool.Run(image)
    if not run.go(0, 3000000) or run.fault:
        return "start-up did not run (fault %s)" % (run.fault,)
    mu = run.mu
    run.phase = "timer"
    run.touched["timer"] = set()
    lines = []
    for split in splits:
        record = bytearray(16)
        record[0] = 0x8d
        record[2], record[3], record[4] = split
        mu.mem_write(0x12200, bytes(record))
        mu.mem_write(0x12400, b"\x01")
        taken = 0
        for count in range(4000):
            if not run.interrupt(2):
                if not run.go(mu.reg_read(UC_ARM_REG_PC), 2000) or run.fault:
                    break
                continue
            taken += 1
            if not run.go(mu.reg_read(UC_ARM_REG_PC), 4000) or run.fault:
                break
            if bytes(mu.mem_read(0x12400, 1)) == b"\x00" and bytes(mu.mem_read(0x12200, 1)) == b"\x00":
                break
        if run.fault:
            return "\n".join(lines + ["  FAULT at %x (pc %x)" % run.fault])
        after = bytes(mu.mem_read(0, 0x20000))
        proved, records = rule(after)
        text = {0: "NOT proved", 1: "a pair is proved", 2: "proved, and no two stream ports"}[proved]
        lines.append("  after (%d, %d, %d), taken within %d timer interrupts: split %d/%d/%d, bases %08x %08x; the output's rule: %s%s" % (
            split + (taken, after[0x12060], after[0x12061], after[0x12062],
                     struct.unpack_from("<I", after, 0x12064)[0], struct.unpack_from("<I", after, 0x12068)[0], text,
                     ", records %s" % " ".join("%05x" % r for r in records) if records else "")))
    return "\n".join(lines)


def main():
    root, path = sys.argv[1:3]
    tool = load_tool(root)
    whole = open(path, "rb").read()
    print("driver %s, %d bytes" % (hashlib.sha256(whole).hexdigest(), len(whole)))
    # The file's 32-byte header ("SDRV") comes before the image the library loads at 0.
    data = whole[32:] if whole[:4] == b"SDRV" else whole
    print("version %d.%02x.%02x, date %s" % (data[0x20], data[0x21], data[0x22], data[0x50:0x5a].decode("ascii", "replace")))
    for split in (None, (48, 8, 8), (0, 64, 0), (0, 62, 2), (0, 56, 8), (2, 62, 2), (0, 0, 0)):
        print("split asked for: %s" % ("none" if split is None else "%d MIDI, %d one-shot, %d stream" % split))
        print(one(tool, data, split))
    for name, splits in (("as shipped", ((48, 8, 8), (0, 64, 0))), ("with the row's edits", ((48, 8, 8), (0, 62, 2)))):
        print("two commands in one run, %s:" % name)
        print(sequence(tool, data, splits))


if __name__ == "__main__":
    main()
