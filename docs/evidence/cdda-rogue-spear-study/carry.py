#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The memory-fit edits of docs/cdda-rogue-spear-study.md, and a host run of the relaunch with them.

usage: carry.py TREE RELEASE.BIN GINXFER.BIN SCRATCH [--port62 [--tv60]] [--rows]

Assembles carry.S, makes the halfword edits, puts them and marker values for the reader's other changes into a copy of
RELEASE.BIN in memory, and lets tests/sh4_mini.py run the program's own last instructions of the relaunch, the stub and
GINXFER.BIN's copy and scan, twice over. Prints addresses, counts and hashes. --port62 adds the two edits of the page's
commit R4. --tv60 adds the two places of the 60 Hz picture to the list (docs/wince-pal-60hz.md). --rows also writes the edits as catalog text to SCRATCH/rows.inc (it holds halfwords of the program: keep it
out of the page and the evidence)."""
import hashlib, os, struct, subprocess, sys
tree, prog, xfer, scratch = sys.argv[1:5]
here = os.path.dirname(os.path.abspath(__file__))
port62, tv60 = "--port62" in sys.argv, "--tv60" in sys.argv
sys.path.insert(0, os.path.join(tree, "tests"))
import sh4_mini
BASE, STAGED, HEAD, SECTORS = 0x8C010000, 0x8CCB0000, 0x8CFD0000, 1571
SHA = "d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d"
orig = open(prog, "rb").read()
assert len(orig) == 3215524 and hashlib.sha256(orig).hexdigest() == SHA
gx = open(xfer, "rb").read()
B = os.path.join(tree, ".deps/sh-elf/bin/sh-elf-")
o = os.path.join(scratch, "carry")
subprocess.run([B + "as", "-little", "--isa=sh4"] + (["--defsym", "PORT62=1"] if port62 else []) +
               (["--defsym", "TV60=1"] if tv60 else []) +
               [os.path.join(here, "carry.S"), "-o", o + ".o"], check=True)
subprocess.run([B + "ld", "-EL", "-Ttext=0x8c0106a0", "-e", "_carry", o + ".o", "-o", o + ".elf"], check=True)
subprocess.run([B + "objcopy", "-O", "binary", "-j", ".text", o + ".elf", o + ".bin"], check=True)
stub = open(o + ".bin", "rb").read()
sym = sh4_mini.Machine.symbols(o + ".elf", B + "nm")
print("%s; stub, list and spare word: %d bytes at 8C0106A0 (room to 8C010740: 160); spare word at %08X" %
      ("with the two edits for sound port 62" if port62 else "without the edits for sound port 62", len(stub), sym["_spare"]))
assert len(stub) <= 160 and sym["_carry"] == 0x8C0106A0 and sym["_tail"] - sym["_carry"] == len(stub)


def put(b, a, data):
    b[a - BASE:a - BASE + len(data)] = data


W = lambda v: struct.pack("<I", v)
fit = bytearray(orig)
put(fit, 0x8C0106A0, stub)
put(fit, 0x8C01069C, W(sym["_carry"]))
put(fit, 0x8C212BB0, W(sym["_spare"]))
PORTS = (0x8C131F02, 0x8C132392)    # "mov #20,r3": how many ports the looping sounds share, from port 43 on
assert all(orig[a - BASE:a - BASE + 2] == b"\x14\xE3" for a in PORTS)
if port62:
    for a in PORTS:
        put(fit, a, b"\x13\xE3")
edits = [(i, struct.unpack_from("<H", orig, i)[0], struct.unpack_from("<H", fit, i)[0]) for i in range(0, len(orig), 2)
         if orig[i:i + 2] != fit[i:i + 2]]
print("memory-fit edits: %d halfwords, from offset %06X to %06X" % (len(edits), edits[0][0], edits[-1][0]))
SPOTS = [(0x69C, 0x6A0), (0x6A0, 0x740), (0x202BB0, 0x202BB4)] + ([(a - BASE, a - BASE + 2) for a in PORTS] if port62 else [])
for lo, hi in SPOTS:
    print("  in %06X-%06X: %d" % (lo, hi, sum(lo <= e[0] < hi for e in edits)))
assert all(any(lo <= e[0] < hi for lo, hi in SPOTS) for e in edits)
if "--rows" in sys.argv:
    with open(os.path.join(scratch, "rows.inc"), "w") as f:
        for i in range(0, len(edits), 4):
            f.write("    " + " ".join("{0x%06xu, 0x%04xu, 0x%04xu}," % e for e in edits[i:i + 4]) + "\n")
    print("rows written; sha256 of the text", hashlib.sha256(open(os.path.join(scratch, "rows.inc"), "rb").read()).hexdigest())

# The reader's other changes, as marker values: the jumps (12 bytes each) and the three addresses.
live = bytearray(fit)
reader = [(0x8C2F4278, 12), (0x8C2F6F50, 12), (0x8C2CFE8E, 12), (0x8C24A408, 12), (0x8C2F2D6C, 4), (0x8C2F29EC, 4)]
for n, (a, size) in enumerate(reader):
    put(live, a, bytes((0xA0 + n) ^ i for i in range(size)))
changed = {i for i in range(len(orig)) if live[i] != orig[i]}
assert 0x8C212BAC - BASE not in changed    # the borrowed call's address is not among them

image = bytes(live)
for turn in (1, 2):
    m = sh4_mini.Machine()
    ram = m.map(0x8C000000, bytes(0x1000000))
    ram[0x10000:0x10000 + len(image)] = image
    pad = SECTORS * 2048 - len(orig)
    ram[STAGED - 0x8C000000:STAGED - 0x8C000000 + len(orig) + pad] = orig + b"\x5A" * pad
    ram[HEAD - 0x8C000000:HEAD - 0x8C000000 + len(gx)] = gx
    struct.pack_into("<II", ram, HEAD - 0x8C000000 + 16, STAGED, SECTORS)
    m.r[14], m.r[9], m.r[13], m.r[15] = HEAD, HEAD, 0x8C2F10CA, 0x8C00F000
    struct.pack_into("<I", ram, 0xF000 + 16, 0)
    m.pc, end = 0x8C010646, None
    lease = bytes(ram[0x3D9500:0x420500])
    while end is None:
        try:
            m.step()
        except sh4_mini.Fault as e:
            end = str(e)
    new = bytes(ram[0x10000:0x10000 + len(orig)])
    diff = {i for i in range(len(orig)) if new[i] != orig[i]}
    head = 0x8C25DF00 - BASE
    other = {i for i in diff if not (head <= i < head + 0x2000)}
    low, high = m.physical(BASE), m.physical(BASE) + SECTORS * 2048
    print("relaunch %d: %d instructions, stops at %s" % (turn, m.executed, end))
    print("  the new program differs from RELEASE.BIN in %d bytes outside the Ginsu block; the same bytes as the reader's and"
          " the fit's changes: %s; same values: %s" % (len(other), other == changed, all(new[i] == image[i] for i in changed)))
    print("  the borrowed call's address is the program's own: %s; the reader's place untouched: %s; highest address"
          " written by the copy: %08X" % (new[0x202BAC:0x202BB0] == orig[0x202BAC:0x202BB0],
          bytes(ram[0x3D9500:0x420500]) == lease, high - 1 | 0x80000000))
    image = new
