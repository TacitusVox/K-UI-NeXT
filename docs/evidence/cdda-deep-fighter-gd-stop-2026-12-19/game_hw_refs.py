#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter GD STOP study: which on-chip registers that K-UI's card bus
depends on the game names by address.

usage: python3 -I game_hw_refs.py <games folder> <sh-elf-objdump>

Reads each 1ST_READ.BIN in place. Counts PC-relative literal loads (mov.l
@(disp,PC),Rn) whose value is one of the watched register addresses. An
address built by arithmetic, or passed in from outside, is not seen. Then
prints a few decoded instructions (no bytes) around three places in 226.
"""
import hashlib
import os
import struct
import subprocess
import sys

GAMES, OBJDUMP = sys.argv[1], sys.argv[2]
BASE = 0x8C010000
PROGRAMS = {
    "226": ("226-T17704D-05-DEEP-FIGHTER", "6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193"),
    "228": ("228-T17704D-09-DEEP-FIGHTER", "36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953"),
    "230": ("230-T17704D-18-DEEP-FIGHTER", "2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641"),
    "232": ("232-T17705N-DEEP-FIGHTER", "c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3"),
}
WATCH = {}
for a in range(0xFFE00000, 0xFFE00020, 4):
    WATCH[a] = "SCI+%02X" % (a - 0xFFE00000)        # K-UI's card bus
for a in range(0xFFE80000, 0xFFE80028, 4):
    WATCH[a] = "SCIF+%02X" % (a - 0xFFE80000)
WATCH.update({0xFFC00004: "STBCR", 0xFFC00010: "STBCR2", 0xFF80002C: "PCTRA", 0xFF800030: "PDTRA",
              0xFFD00000: "ICR", 0xFFD00004: "IPRA", 0xFFD00008: "IPRB", 0xFFD0000C: "IPRC",
              0xFFA00010: "SAR1", 0xFFA00014: "DAR1", 0xFFA00018: "DMATCR1", 0xFFA0001C: "CHCR1",
              0xFFA00020: "SAR2", 0xFFA00024: "DAR2", 0xFFA00028: "DMATCR2", 0xFFA0002C: "CHCR2",
              0xFFA00040: "DMAOR"})
VALUES = {0x8201: "0x8201 (DMAOR value)", 0x12C1: "0x12C1 (CHCR2 value)"}
EXCERPTS = [
    ("PDTRA: the only literal use; a 16-bit read masked with 0x300", 0x8C162996, 0x8C1629A2),
    ("channel 2 set-up: CHCR2 = 0x12C1, DMAOR = 0x8201", 0x8C1B0E98, 0x8C1B0EA2),
    ("ICR, IPRA, IPRB, IPRC written with 0", 0x8C186D2C, 0x8C186D3E),
    ("the SCI+00 literal: 0xFFE00000 used as a mask (and), not as an address", 0x8C18A83C, 0x8C18A842),
]
INTC_ZERO = 0x8C186D2C  # 226: the routine that zeroes the four INTC registers

for gid, (folder, digest) in PROGRAMS.items():
    path = os.path.join(GAMES, folder, "1ST_READ.BIN")
    b = open(path, "rb").read()
    if hashlib.sha256(b).hexdigest() != digest:
        sys.exit("%s differs from the hash this study read" % path)
    found, values = {}, {}
    for o in range(0, len(b) - 1, 2):
        op = b[o] | b[o + 1] << 8
        pc = BASE + o
        if op & 0xF000 == 0xD000:
            at = (pc & ~3) + 4 + (op & 0xFF) * 4
            if at - BASE + 4 <= len(b):
                v = struct.unpack_from("<I", b, at - BASE)[0]
                if v in WATCH:
                    found.setdefault(WATCH[v], []).append(pc)
                if v in VALUES:
                    values.setdefault(VALUES[v], []).append(pc)
        elif op & 0xF000 == 0x9000:
            at = pc + 4 + (op & 0xFF) * 2
            if at - BASE + 2 <= len(b):
                v = struct.unpack_from("<H", b, at - BASE)[0]
                if v in VALUES:
                    values.setdefault(VALUES[v], []).append(pc)
    print("## %s" % gid)
    for name in sorted(WATCH.values(), key=lambda n: list(WATCH.values()).index(n)):
        if name in found:
            print("  %-8s %2d  %s" % (name, len(found[name]), " ".join("%08X" % a for a in found[name][:8])))
    absent = [n for n in ("SCIF+00", "STBCR", "STBCR2", "PCTRA", "SAR1", "DAR1", "DMATCR1", "CHCR1") if n not in found]
    sci = [n for n in found if n.startswith("SCI+")]
    print("  none: %s; SCI registers other than SCI+00: %s" % (" ".join(absent), "none" if sci == ["SCI+00"] or not sci else " ".join(sci)))
    for name, where in sorted(values.items()):
        print("  value %-22s %2d  %s" % (name, len(where), " ".join("%08X" % a for a in where[:8])))

b = open(os.path.join(GAMES, PROGRAMS["226"][0], "1ST_READ.BIN"), "rb").read()
calls = []
for o in range(0, len(b) - 1, 2):
    op = b[o] | b[o + 1] << 8
    if op & 0xF000 == 0xB000:
        d = op & 0xFFF
        if BASE + o + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == INTC_ZERO:
            calls.append("bsr %08X" % (BASE + o))
    elif op & 0xF000 == 0xD000:
        at = ((BASE + o) & ~3) + 4 + (op & 0xFF) * 4
        if at - BASE + 4 <= len(b) and struct.unpack_from("<I", b, at - BASE)[0] == INTC_ZERO:
            calls.append("literal load %08X" % (BASE + o))
print("\n226: references to the INTC-zeroing routine %08X: %s" % (INTC_ZERO, ", ".join(calls) or "none"))

print("\n## 226 excerpts (decoded, no bytes)")
for title, begin, end in EXCERPTS:
    out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "sh4", "-EL", "--no-show-raw-insn",
                          "--adjust-vma=0x%08x" % BASE, "--start-address=0x%08x" % begin,
                          "--stop-address=0x%08x" % (end + 2),
                          os.path.join(GAMES, PROGRAMS["226"][0], "1ST_READ.BIN")],
                         check=True, capture_output=True, text=True).stdout
    print("\n# %s" % title)
    for line in out.splitlines():
        line = line.strip()
        if line[:1] in "0123456789abcdef" and ":" in line and "\t" in line:
            print("  " + line.replace("\t", " "))
