#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter GD STOP study: the game's own read routine, which builds the
read request the GD STOP pages show.

usage: python3 -I game_read_routine.py <games folder> <sh-elf-objdump>

Reads each 1ST_READ.BIN in place. The routine was read by hand in 226 at
8C18F566. Its 68 bytes there, with PC-relative literal displacements
masked, are the pattern searched for in the other three programs; no game
bytes are stored in this script or its output. Prints, for each program,
where the routine is, which GD entry it calls, what refers to it, and its
decoded instructions without their bytes.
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
ANCHOR, LENGTH = 0x8C18F566, 0x44   # in 226, read by hand
CALL = 0x40                          # offset of the jsr to the GD entry stub

data = {}
for gid, (folder, digest) in PROGRAMS.items():
    path = os.path.join(GAMES, folder, "1ST_READ.BIN")
    data[gid] = open(path, "rb").read()
    if hashlib.sha256(data[gid]).hexdigest() != digest:
        sys.exit("%s differs from the hash this study read" % path)


def words(b, offset, count):
    return [b[offset + 2 * i] | b[offset + 2 * i + 1] << 8 for i in range(count)]


def masked(op):
    # mov.l @(disp,PC),Rn and mov.w @(disp,PC),Rn: keep the opcode and register only
    return op & 0xFF00 if (op & 0xF000) in (0xD000, 0x9000) else op


def literal(b, pc):
    op = b[pc - BASE] | b[pc - BASE + 1] << 8
    if op & 0xF000 == 0xD000:
        at = (pc & ~3) + 4 + (op & 0xFF) * 4
        return struct.unpack_from("<I", b, at - BASE)[0]
    if op & 0xF000 == 0x9000:
        at = pc + 4 + (op & 0xFF) * 2
        return struct.unpack_from("<H", b, at - BASE)[0]
    return None


pattern = [masked(w) for w in words(data["226"], ANCHOR - BASE, LENGTH // 2)]
print("# pattern: 226 %08X..%08X (%d instructions), PC-relative displacements masked" % (
    ANCHOR, ANCHOR + LENGTH - 1, LENGTH // 2))
for gid, b in data.items():
    hits = [BASE + o for o in range(0, len(b) - LENGTH, 2)
            if [masked(w) for w in words(b, o, LENGTH // 2)] == pattern]
    print("\n## %s: routine found at %s" % (gid, " ".join("%08X" % h for h in hits) or "nowhere"))
    if len(hits) != 1:
        sys.exit("expected one match in %s" % gid)
    r = hits[0]
    consts = [literal(b, r + 2 * i) for i in range(LENGTH // 2)]
    lits = sorted({c for c in consts if c is not None})
    stub = literal(b, r + CALL - 2)
    print("PC-relative constants used: %s" % " ".join("%X" % c for c in lits))
    # The stub: which BIOS vector and which r7 (GD function) it passes.
    s_consts = [literal(b, stub + 2 * i) for i in range(6)]
    s_ops = words(b, stub - BASE, 6)
    r7 = [c for c, op in zip(s_consts, s_ops) if op & 0xFF00 == 0xD700]
    vector = [c for c in s_consts if c in (0x8C0000BC, 0xAC0000BC)]
    print("calls the stub at %08X: BIOS vector %s, r7 (GD function) = %s" % (
        stub, " ".join("%08X" % v for v in vector) or "?", " ".join(str(v) for v in r7) or "?"))
    loads = [BASE + o for o in range(0, len(b) - 1, 2)
             if (b[o + 1] & 0xF0) == 0xD0 and literal(b, BASE + o) == r]
    bsrs = []
    for o in range(0, len(b) - 1, 2):
        op = b[o] | b[o + 1] << 8
        if op & 0xF000 == 0xB000:
            d = op & 0xFFF
            if BASE + o + 4 + 2 * (d - 0x1000 if d & 0x800 else d) == r:
                bsrs.append(BASE + o)
    table = [BASE + o for o in range(0, len(b) - 3, 4) if struct.unpack_from("<I", b, o)[0] == r]
    print("referred to by: literal loads %s; bsr %s; aligned data words %s" % (
        " ".join("%08X" % a for a in loads) or "none", " ".join("%08X" % a for a in bsrs) or "none",
        " ".join("%08X" % a for a in table) or "none"))
    out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "sh4", "-EL", "--no-show-raw-insn",
                          "--adjust-vma=0x%08x" % BASE, "--start-address=0x%08x" % r,
                          "--stop-address=0x%08x" % (r + LENGTH), os.path.join(GAMES, PROGRAMS[gid][0], "1ST_READ.BIN")],
                         check=True, capture_output=True, text=True).stdout
    print("decoded (no bytes):")
    for line in out.splitlines():
        line = line.strip()
        if line[:1] in "0123456789abcdef" and ":" in line and "\t" in line:
            print("  " + line.replace("\t", " "))
