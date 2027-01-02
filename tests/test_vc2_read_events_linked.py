#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The wake-up of an ordinary read under Windows CE (src/loader/native_ce_dma_events.inc,
KUI_NATIVE_CE_READ_EVENTS), in Virtua Cop 2's finished low reader, run by the
interpreter of tests/sh4_mini.py. A status check on a read still under way must
answer "the drive is at work" in word 3 and queue the drive's interrupt (SYSINTR
20) in CE's own list, once, and mark a reschedule. Every other status check must
do neither. The CE dispatch block at VBR+0x600 is an authored one of the shape
the reader asks for; no game file is used.

It checks the code. It does not check the Dreamcast.

usage: test_vc2_read_events_linked.py BUILD_DIR [--before]   (--before: the reader as it was)
"""
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from sh4_mini import Fault, Machine

ROOT = Path(__file__).resolve().parents[1]
VBR, PENDING, HEAD, FLAGS = 0x8C012000, 0x8C1D0100, 0x8C1D0200, 0x8C1D0300
STATUS, PARAM, TOKEN = 0x00012000, 0x00012040, 0x77
PIO, DMA, STREAM = 16, 17, 38
FIELDS = "initialized ops.map guest_begin guest_end token command status pending completed_bytes request_bytes error " \
         "cpu_mmu sector_bytes sector_part".split()


def check(ok, what):
    if not ok:
        raise SystemExit("FAIL " + what)


def offsets(build):
    """Where the service's fields lie in the reader's region, from its own flags."""
    log = subprocess.run(["make", "-n", "-B", "-f", "Makefile.smash-vc2-child", f"BUILD={build}", "VC2_MUSIC=1",
                          "SMASH_CARD_SESSION=1", "BUILD_ID=cc81e63ca4d2", "all"], cwd=ROOT, capture_output=True, text=True).stdout
    line = next(x for x in log.splitlines() if " -c src/loader/retail_async.c" in x)
    flags = [x for x in line.split() if x.startswith(("-D", "-I", "-m4", "-ml", "-std"))]
    flags = [x.replace("'", "") for x in flags]
    body = ('#include <stddef.h>\n#include "retail_async.h"\nconst unsigned o[]={' +
            ",".join(f"offsetof(kui_retail_async_region_type,shared.service.{f})" for f in FIELDS) + "};\n")
    with tempfile.TemporaryDirectory() as d:
        Path(d, "o.c").write_text(body)
        out = subprocess.run(["sh-elf-gcc", *flags, "-S", "-o", "-", f"{d}/o.c"], cwd=ROOT,
                             capture_output=True, text=True, check=True).stdout
    values = [int(x) for x in re.findall(r"\.long\s+(\d+)", out)]
    check(len(values) == len(FIELDS), "field offsets")
    return dict(zip(FIELDS, values))


def dispatch_block():
    """CE's interrupt dispatch, as include/kui/native_ce_dma_events.h asks for it."""
    source = (ROOT / "include/kui/native_ce_dma_events.h").read_text()
    words = [int(x, 16) for x in re.findall(r"0x([0-9a-f]{4}),", source[source.index("pattern[]"):source.index("};", source.index("pattern[]"))])]
    check(len(words) == 36, "dispatch pattern")
    code = bytearray(struct.pack("<36H", *words) + bytes(64))
    at = 0x26
    for step, value, slot in ((14, PENDING, 80), (18, HEAD, 84), (22, FLAGS, 88)):
        code[at] = (slot - ((at & ~3) + 4)) // 4
        struct.pack_into("<I", code, slot, value)
        at += step
    return code


class Reader:
    def __init__(self, elf, fields):
        m = self.m = Machine()
        m.load_elf(elf)
        self.sy = Machine.symbols(elf)
        self.at = {f: self.sy["__standalone_reader_region"] + o for f, o in fields.items()} if \
            "__standalone_reader_region" in self.sy else {f: self.sy["_standalone_reader_region"] + o for f, o in fields.items()}
        m.map(0x8C700000, bytes(0x4000))
        m.map(STATUS & ~0xFFF, b"\xa5" * 0x1000)
        m.map(VBR + 0x600, dispatch_block())
        m.map(PENDING, bytes(0x400))
        self.put("ops.map", self.sy["_map_guest"])
        for f, v in (("initialized", 1), ("guest_begin", 0x8C010000), ("guest_end", 0x8D000000),
                     ("sector_bytes", 2048), ("sector_part", 0x2000), ("request_bytes", 1 << 19)):
            self.put(f, v)
        m.write(self.sy["_kui_retail_hook_source"], 1, 4)
        m.write(self.sy["_kui_retail_hook_sr"], 0x400000F0, 4)
        self.trace(13, VBR)

    def put(self, field, value):
        self.m.write(self.at[field], value, 4)

    def trace(self, word, value):
        self.m.write(self.sy["_kui_native_ocram_trace"] + 4 * word, value, 4)

    def call(self, r4, r5, r7):
        self.trace(1, r4), self.trace(4, r7)
        return self.m.call(self.sy["_kui_retail_resident_dispatch"], r4, r5, 0, r7, stack=0x8C703F00, limit=200000)

    def words(self):
        return [self.m.read(STATUS + 4 * i, 4) for i in range(4)]

    def queue(self):
        m = self.m
        return m.read(PENDING, 4), m.read(HEAD, 4), m.read(HEAD + 4, 1), m.read(FLAGS, 1)

    def bound(self):
        return [self.m.read(self.cells + 4 * i, 4) for i in range(3)]


def main():
    build, before = Path(sys.argv[1]), "--before" in sys.argv[2:]
    elf = str(build / "resident-sci.elf")
    fields = offsets(build)
    runs = 0
    # A request binds the kernel's cells before anything touches the card.
    cells = None
    for command, mmu in ((PIO, 1), (DMA, 1), (STREAM, 1), (DMA, 0)):
        r = Reader(elf, fields)
        r.trace(11, mmu)
        for i, v in enumerate((45150, 20, 0x0C100000, 0)):
            r.m.write(PARAM + 4 * i, v, 4)
        wanted = command == STREAM or (mmu and not before)
        try:
            r.call(command, PARAM, 0)
        except Fault:
            pass  # the request goes on to the card, which is not here
        found = [a for a in range(r.sy["_kui_native_boot_state"], r.sy["_kui_native_boot_state"] + 0x33C, 4)
                 if r.m.read(a, 4) == PENDING and r.m.read(a + 4, 4) == HEAD and r.m.read(a + 8, 4) == FLAGS]
        check(bool(found) == bool(wanted), f"command {command}, MMU {mmu}: cells bound {found}")
        if found:
            cells = found[0]
        runs += 1
    # The status check.
    for command in (PIO, DMA, STREAM):
        for mmu in (1, 0):
            for state, status in (("under way", 1), ("done", 2)):
                r = Reader(elf, fields)
                for i, v in enumerate((PENDING, HEAD, FLAGS)):
                    r.m.write(cells + 4 * i, v, 4)
                r.trace(11, mmu)
                r.put("command", command), r.put("token", TOKEN), r.put("completed_bytes", 20480)
                r.put("status", status if command != STREAM or status == 2 else 3)
                r.put("pending", int(status == 1))
                status_at = STATUS if mmu else 0x8C700100
                if not mmu:
                    answer = lambda: [r.m.read(status_at + 4 * i, 4) for i in range(4)]
                else:
                    answer = r.words
                result = r.call(TOKEN, status_at, 1)
                check(result == (status if command != STREAM or status == 2 else 3), "the answer itself")
                wake = not before and command != STREAM and mmu and status == 1
                check(answer() == [0, 0, 20480, 0 if status == 2 else 1 if wake else 4],
                      f"{command} {state} MMU {mmu}: words {answer()}")
                check(r.queue() == ((1 << 12, 1, 12, 1) if wake else (0, 0, 0, 0)),
                      f"{command} {state} MMU {mmu}: queue {r.queue()}")
                if wake:  # not taken yet: a second check adds nothing
                    r.m.write(r.sy["_kui_retail_hook_source"], 1, 4)
                    r.call(TOKEN, status_at, 1)
                    check(r.queue() == (1 << 12, 1, 12, 1), "queued twice")
                runs += 1
    print(f"PASS {build}: {runs} requests and status checks, {'the reader as it was' if before else 'read events'}")


if __name__ == "__main__":
    main()
