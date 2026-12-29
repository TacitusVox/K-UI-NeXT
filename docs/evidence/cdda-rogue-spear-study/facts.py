#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The facts of docs/cdda-rogue-spear-study.md that a script can check, read from the files in place.

usage: facts.py [--corpus=FOLDER] TREE RS_FOLDER GINXFER.BIN [GINXFER.BIN ...]
RS_FOLDER holds IP.BIN, 1ST_READ.BIN, RELEASE.BIN, AUDIO64.DRV and disc.gdi of the disc. The GINXFER.BIN files are other
discs' copies. FOLDER holds one folder for each program of the owner's library (section 8's counts). Prints addresses,
sizes, counts, hashes and yes/no; never program bytes."""
import array, hashlib, os, struct, sys, zlib
corpus = [a[9:] for a in sys.argv[1:] if a.startswith("--corpus=")]
args = [a for a in sys.argv[1:] if not a.startswith("--corpus=")]
tree, rs, xfers = args[0], args[1], args[2:]
sys.path.insert(0, os.path.join(tree, "tests"))
import sh4_mini
BASE = 0x8C010000
b = open(os.path.join(rs, "RELEASE.BIN"), "rb").read()
END = BASE + len(b)
hw = array.array("H")
hw.frombytes(b)
h = lambda a: hw[(a - BASE) // 2]
w = lambda a: struct.unpack_from("<I", b, a - BASE)[0]
X = lambda s: " ".join("%08X" % v for v in s) if s else "none"
yes = lambda v: "yes" if v else "NO"
LOADS = {}
for i, op in enumerate(hw):
    if op & 0xF000 == 0xD000:                                  # mov.l @(disp,pc),rn
        pc = BASE + 2 * i
        la = ((pc + 4) & ~3) + 4 * (op & 255)
        if la + 4 <= END:
            LOADS.setdefault(w(la), []).append((pc, la))
loads = lambda v: [pc for pc, _ in LOADS.get(v, [])]


def words(v):                                                  # every place, aligned or not, that holds the value
    p, r = struct.pack("<I", v), []
    o = b.find(p)
    while o >= 0:
        r.append(BASE + o)
        o = b.find(p, o + 1)
    return r


def users(la):                                                 # the instructions that load the literal at la
    return [pc for v in LOADS.values() for pc, l in v if l == la]


def branches(lo, hi):                                          # branches from outside lo..hi into it
    r = []
    for i, op in enumerate(hw):
        pc = BASE + 2 * i
        if lo <= pc < hi:
            continue
        if op & 0xE000 == 0xA000:
            d = op & 0xFFF
            t = pc + 4 + 2 * (d - 4096 if d & 2048 else d)
        elif op & 0xF900 == 0x8900:
            d = op & 255
            t = pc + 4 + 2 * (d - 256 if d & 128 else d)
        else:
            continue
        if lo <= t < hi:
            r.append(pc)
    return r


print("1. The files")
for n in ("IP.BIN", "1ST_READ.BIN", "RELEASE.BIN", "AUDIO64.DRV"):
    d = open(os.path.join(rs, n), "rb").read()
    print("  %-13s %9d bytes  CRC-32 %08X  SHA-256 %s" % (n, len(d), zlib.crc32(d), hashlib.sha256(d).hexdigest()))
seen = set()
for p in xfers:
    d = open(p, "rb").read()
    seen.add(d)
    print("  GINXFER.BIN of another disc: %d bytes  CRC-32 %08X  SHA-256 %s" % (len(d), zlib.crc32(d), hashlib.sha256(d).hexdigest()))
print("  the other discs' copies are one file:", yes(len(seen) == 1))
ip = open(os.path.join(rs, "IP.BIN"), "rb").read()
f = lambda o, n: ip[o:o + n].decode("ascii").strip()
print("  IP.BIN: product %s, version %s, area %s, date %s, boot file %s" % (f(0x40, 10), f(0x4A, 6), f(0x30, 8), f(0x50, 16), f(0x60, 16)))
tracks = [l.split() for l in open(os.path.join(rs, "disc.gdi")).read().splitlines()[1:] if l.strip()]
audio = [int(t[0]) for t in tracks if t[2] == "0"]
print("  disc.gdi: %d tracks; data %s; audio %d (%d to %d in the game's area)" % (
    len(tracks), " ".join(t[0] for t in tracks if t[2] != "0"), len(audio), min(a for a in audio if a > 2), max(audio)))
drv = open(os.path.join(rs, "AUDIO64.DRV"), "rb").read()
print("  AUDIO64.DRV version bytes at 20h: %d.%d build %s" % (drv[0x20], drv[0x21], chr(drv[0x22])))

print("2. Where the program and its heap lie")
print("  image %08X-%08X; the word the heap's start is made from, at 8C313F54: %08X" % (BASE, END, w(0x8C313F54)))
for name, la in (("borrowed call's address", 0x8C212BAC), ("heap start's pointer", 0x8C212BB0), ("heap end", 0x8C212BBC),
                 ("relaunch helper", 0x8C01069C), ("completion function", 0x8C2F2D6C), ("driver initializer", 0x8C2F29EC)):
    print("  literal %08X = %08X (%s), loaded by %s" % (la, w(la), name, X(users(la))))
print("  8C313F54 is named by", X(words(0x8C313F54)))
for name, edit in (("as on the disc", None), ("with the spare word 8C4204E0", 0x8C4204E0)):
    m = sh4_mini.Machine()
    ram = m.map(0x8C000000, bytes(0x1000000))
    ram[0x10000:0x10000 + len(b)] = b
    if edit:
        struct.pack_into("<I", ram, 0x10710, edit)
        struct.pack_into("<I", ram, 0x212BB0, 0x8C010710)
    m.pc, m.r[15] = 0x8C212A9E, 0x8C00F000
    while m.pc != 0x8C22900C:
        m.step()
    print("  heap start-up %s: start %08X, %08X bytes, end %08X" % (name, m.r[4], m.r[5], m.r[4] + m.r[5]))

# the hardware start-up runs before the reader starts; it must have set the interrupt table up by then
table, vector = 0x8C2F9818, 0x8C2F9A28                         # the table's set-up; the serial route's vector in the image
print("  the borrowed call 8C2F90A4 itself calls the interrupt table's set-up %08X (loaded at %s): %s; the vector %08X is loaded only there: %s" % (
    table, X(loads(table)), yes(any(0x8C2F90A4 <= a < 0x8C2F90CC for a in loads(table))), vector,
    yes(all(table <= a < 0x8C2F99F0 for a in loads(vector)) and loads(vector))))
print("3. The reader's place 8C3D9500-8C420500 and everything the program names above its own data")
rows = {}
for v, l in LOADS.items():
    p = v & 0x1FFFFFFF
    if v >> 29 in (0, 4, 5) and 0x0C3D94E0 <= p < 0x0E000000:
        rows.setdefault(p | 0x80000000 if p < 0x0D000000 else v, []).extend(pc for pc, _ in l)
# Read by hand: which of these loads are instructions. The others are words between routines, tables, or numbers of a hash.
CODE = {0x8C212AB0: "the heap's end", 0x8C2F9F02: "the memory map set-up", 0x8C01032E: "the relaunch: disc library's work area",
        0x8C01033A: "the relaunch: disc library's work area", 0x8C06EBDC: "the kept state: save",
        0x8C06EDEA: "the kept state: restore", 0x8C2F449A: "controller bus: allowed range", 0x8C2FA60C: "sound bus: DMA range"}
for v in sorted(rows):
    for pc in rows[v]:
        if pc in CODE:
            print("  %08X loaded at %08X: %s" % (v, pc, CODE[pc]))
print("  %d other loads are not instructions, or numbers: %s" % (sum(pc not in CODE for l in rows.values() for pc in l),
      X(sorted(pc for l in rows.values() for pc in l if pc not in CODE))))
inside = [v for v in rows if 0x8C3D9500 <= v < 0x8C420500]
print("  inside the reader's place, loaded directly:", X(inside))
# Added at the second read. Code can also read a word through mova, so every aligned word is looked at too. Five of them, read
# by hand, are no addresses: four are pairs of instructions and one is a number in a table of texts.
numbers = (0x8C0CE998, 0x8C1CC908, 0x8C1CD468, 0x8C1FE7DC, 0x8C2C64F8)
named = [a for a in range(BASE, END - 3, 4) if w(a) >> 29 in (0, 4, 5) and 0x0C3D9500 <= w(a) & 0x1FFFFFFF < 0x0C420500]
print("  inside the reader's place, any aligned word: %s; and %d that are instructions or a number" % (
    " ".join("%08X at %08X" % (w(a), a) for a in named if a not in numbers), sum(a in numbers for a in named)))
start, loop = 0x8C24A408, 0x8C24A438                           # the start routine that takes that word as its stack, and its endless loop
print("  that word is read at %s only; its routine %08X-%08X: words that point into it: %s; branches from outside: %s" % (
    X([pc for pc in range(BASE, END, 2) if h(pc) & 0xFF00 == 0xC700 and ((pc + 4) & ~3) + 4 * (h(pc) & 255) == 0x8C24A448] + users(0x8C24A448)),
    start, loop, X([a for v in range(start, loop) for t in (v, v & 0x1FFFFFFF, v | 0x20000000) for a in words(t)]), X(branches(start, loop))))
print("  loads of an address in 8C004000-8C007E7F (one, a read):", X(sorted(a for v in range(0x8C004000, 0x8C007E80, 4) if v in LOADS for a in loads(v))))

print("4. The relaunch")
print("  the relaunch routine 8C01030A is loaded by %s only, in the main routine" % X(loads(0x8C01030A)))
hdr = (0x8CFE0000 - 8436) & 0xFFFF0000
staged = (hdr - len(b)) & 0xFFFF0000
print("  GINXFER.BIN is read to %08X, the fresh program to %08X-%08X (1571 sectors); above the reader's place by %X bytes" % (
    hdr, staged, staged + 1571 * 2048, staged - 0x8C420500))
print("  the routine that sets the relaunch flag, 8C071D48, is loaded by %s; the plan loader 8C1FB850 by %s" % (
    X(loads(0x8C071D48)), X(loads(0x8C1FB850))))
print("  the briefing's accept routine 8C145FE8 is named by %s; the quit request 8C070104 is loaded by %s" % (
    X(words(0x8C145FE8)), X(loads(0x8C070104))))
print("  the argument text in the file (8C25E100, 100h bytes) is empty: %s; read by 8C010768 (loads %s)" % (
    yes(not any(b[0x24E100:0x24E200])), X(loads(0x8C25E100))))
print("  free range 8C0106A0-8C010740: words that point into it: %s; branches from outside: %s" % (
    X([a for v in range(0x8C0106A0, 0x8C010740) for t in (v, v & 0x1FFFFFFF, v | 0x20000000) for a in words(t)]), X(branches(0x8C0106A0, 0x8C010740))))

print("5. The CD tracks and the sound ports")
print("  play a track (stub 8C2F123C) loaded by", X(loads(0x8C2F123C)), "; stop (stub 8C2F126C) by", X(loads(0x8C2F126C)))
print("  AUDIO64 play 8C2150E6 loaded by %s; open 8C2157BE by %s; play of two ports at once 8C21562E by %s" % (
    X(loads(0x8C2150E6)), X(loads(0x8C2157BE)), X(loads(0x8C21562E))))
print("  looping sounds: first free of %d and %d ports from port %d on (8C131F02, 8C132392): ports %d-%d" % (
    h(0x8C131F02) & 255, h(0x8C132392) & 255, h(0x8C131F22) & 255, h(0x8C131F22) & 255, (h(0x8C131F22) & 255) + (h(0x8C131F02) & 255) - 1))
print("  a third search, 8C1324A8 (%d ports from port %d on), is loaded by %s only, which takes the answer modulo %d: ports 0-%d" % (
    h(0x8C1324AC) & 255, h(0x8C1324BE) & 255, X(loads(0x8C1324A8)), h(0x8C0B4AE4) & 255, (h(0x8C1324AC) & 255) - 1))
print("  other sounds: a running count modulo %d and %d (8C131F68, 8C1323EC): ports 0-%d" % (h(0x8C131F68) & 255, h(0x8C1323EC) & 255, (h(0x8C131F68) & 255) - 1))
print("  the movie player's own table starts at port %d and counts down (8C2D5F26)" % (h(0x8C2D5F26) & 255))
print("  the music's ports in the reader: 62 and 63")
print("  the disc's level: the driver's CD start (acCdInit, 8C216706) is loaded by %s and its level routine (acCdSetVolume, 8C216636) by %s:"
      " %d of 127 when the music object is made, %d after every play" % (X(loads(0x8C216706)), X(loads(0x8C216636)), h(0x8C12D13A) & 255, h(0x8C12D116) & 255))
sound = sorted({v & 0x1FFFFF for v in LOADS if v >> 29 in (4, 5) and 0x00800000 <= v & 0x1FFFFFFF < 0x00A00000 for pc in loads(v) if pc >= 0x8C213800 and pc < 0x8C218000 or pc == 0x8C2D5F34})
print("  sound memory named by the sound library and the movie player: %s; the reader's ring D040-FFFF: not named" % " ".join("%06X" % v for v in sound))
print("  serial port registers FFE8000x: loaded by %s; that routine (8C2F9578) is named by %s, inside the SDK's trap report 8C2F91BC" % (
    X(loads(0xFFE80000) + loads(0xFFE80008)), X(words(0x8C2F9578))))

print("6. The picture and the sound files")
print("  main's display mode: %02Xh after a VGA box (8C212374, 8C2123AC: %02Xh), else %02Xh (8C212380, 8C2123BE: %02Xh); both answers other"
      " than VGA go there" % (h(0x8C212374) & 255, h(0x8C2123AC) & 255, h(0x8C212380) & 255, h(0x8C2123BE) & 255))
print("  the cable check 8C2F6EFE is loaded by", X([a for a in loads(0x8C2F6EFE) if 0x8C212334 <= a < 0x8C212450]), "in main")
print("  the test for sound memory 8C21703A (A0800000-A0A00000) is loaded by %s; the sound library's two file reads refuse such a buffer" % X(loads(0x8C21703A)))

print("7. The Ginsu bytes at 8C0080F0-8C0080FF: does a direct start change the disc library's folder or its track numbers?")
lb = open(os.path.join(rs, "1ST_READ.BIN"), "rb").read()
# The launcher's copy routine is the same library routine, 340h higher: equal but for its address words.
pool = set()
for a in range(0x8C0102C0, 0x8C010654, 2):                     # two of the words belong to the routine just before it
    op = struct.unpack_from("<H", b, a - BASE)[0]
    if op >> 12 == 0xD:
        lit = (a & ~3) + 4 + 4 * (op & 255)
        pool |= {lit, lit + 2}
apart = [a for a in range(0x8C01030A, 0x8C010654, 2) if b[a - BASE:a - BASE + 2] != lb[a - BASE + 0x340:a - BASE + 0x342]]
print("  the launcher's copy routine (8C01064A) equals the game's in %d of %d halfwords; the other %d are address words: %s" % (
    (0x8C010654 - 0x8C01030A) // 2 - len(apart), (0x8C010654 - 0x8C01030A) // 2, len(apart), yes(set(apart) <= pool)))
print("  IP.BIN's bytes F0h-FFh are all spaces:", yes(ip[0xF0:0x100] == b" " * 16))
print("  8C0080F0 is loaded by %s; 8C0080FC by %s; 8C0080FD by %s" % (X(loads(0x8C0080F0)), X(loads(0x8C0080FC)), X(loads(0x8C0080FD))))
tail = b[0x620:0x64E]                                          # the loop over the path and the two small writers' calls
twin = lb.find(tail)
for name, data, at in (("the launcher", lb, BASE + twin), ("the game's own relaunch", b, 0x8C010620)):
    m = sh4_mini.Machine()
    ram = m.map(0x8C000000, bytes(0x1000000))
    ram[0x10000:0x10000 + len(data)] = data
    ram[0x80F0:0x8100] = ip[0xF0:0x100]
    ram[0x80FC] = 0x20                                         # what the routine's first instructions write (8C01033E)
    ram[0xC000:0xC002] = b"\\\0"                               # the path both hand over: the root folder
    m.pc, m.r[11], m.r[14], m.r[15] = at, 0x8C00C000, 0x8C00D000, 0x8C00F000    # [r15+10h] = 0: first track 0
    while m.pc != at + 0x2C:
        m.step()
    print("  after %s (path the root, first track 0; loop at %08X): bytes F0h-FFh still all spaces: %s" % (
        name, at, yes(bytes(ram[0x80F0:0x8100]) == b" " * 16)))
for flag in (0x20, 0, 1):                                      # 0: K-UI's stage clears bit 20h of this byte before the start
    m = sh4_mini.Machine()
    ram = m.map(0x8C000000, bytes(0x1000000))
    ram[0x10000:0x10000 + len(b)] = b
    ram[0x80F0:0x8100] = b" " * 16
    ram[0x80FC] = flag
    m.pc, m.r[3], m.r[13], m.r[15] = 0x8C2F1838, 0x8C00D000, 0, 0x8C00F000
    while m.pc not in (0x8C2F1878, 0x8C2F1850):
        m.step()
    print("  the disc library's start with %02Xh at 8C0080FC: folder and track shift %s" % (flag, "on" if m.pc == 0x8C2F1850 else "off"))

print("8. The timers, and the builds of Sega's disc and controller libraries")
lib = (0x8C2F7DE4, 0x8C2F8060)                                 # the timer library's routines for the second and third timer
near = [a for r in range(0xFFD80014, 0xFFD8002C, 4) for a in loads(r)]
print("  registers of the second and third timer (FFD80014-FFD80028): %d loads, all inside the timer library %08X-%08X: %s" % (
    len(near), lib[0], lib[1], yes(all(lib[0] <= a < lib[1] for a in near))))
into = [a for v in range(lib[0], lib[1], 2) for x in (v, v & 0x1FFFFFFF, v | 0x20000000) for a in words(x) if not lib[0] <= a < lib[1]]
seen = [a for a in branches(*lib) if not 0xA0710000 <= w(a & ~3) <= 0xA0710008]    # upper halves of the clock chip's addresses
print("  that part is called from outside: words that point into it: %s; branches: %s" % (X(into), X(seen)))
print("  the first timer: started by 8C2F7D60, which the hardware start-up loads at %s" % X(loads(0x8C2F7D60)))
marks = {"disc library gdFs 1.09, 25 November 1999": b"gdFs Ver 1.09 Build:Nov 25 1999 22:59:21",
         "controller library pd 1.50, 30 July 1999": b"pd Ver 1.50 Build:Jul 30 1999 15:01:33"}
for name, mark in marks.items():
    line = "  %s: in RELEASE.BIN: %s" % (name, yes(mark in b))
    if corpus:
        have = []
        for d in sorted(os.listdir(corpus[0])):
            for root, _, files in os.walk(os.path.join(corpus[0], d)):
                if any(mark in open(os.path.join(root, f), "rb").read() for f in files):
                    have.append(d)
                    break
        line += "; in %d of the %d programs of the owner's library, UEFA Dream Soccer (E) among them: %s" % (
            len(have), len(os.listdir(corpus[0])), yes(any(d.startswith("1370-") for d in have)))
    print(line)
