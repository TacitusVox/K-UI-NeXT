# SPDX-License-Identifier: GPL-3.0-only
"""Shutokou Battle (Japan, trial): the facts that docs/cdda-shutokou-trial-study.md rests on, read from the owner's
program in place. Prints addresses, sizes, hashes, library names and answers, never program bytes.
usage: python3 -I facts.py CORPUS   (CORPUS holds games/)"""
import glob
import hashlib
import json
import re
import struct
import sys
import zlib

BASE = 0x8C010000
corpus = sys.argv[1]


def folder(number):
    return glob.glob(corpus + "/games/%s-*" % number)[0]


class Program:
    def __init__(self, number):
        self.folder = folder(number)
        self.data = open(self.folder + "/1ST_READ.BIN", "rb").read()
        self.end = BASE + len(self.data)

    def half(self, a):
        return struct.unpack_from("<H", self.data, a - BASE)[0]

    def word(self, a):
        return struct.unpack_from("<I", self.data, a - BASE)[0]

    def literal(self, a):
        """(place, value) of the long that the load at a takes from its literal pool."""
        op = self.half(a)
        at = ((a + 4) & ~3) + 4 * (op & 255)
        return (at, self.word(at)) if op >> 12 == 0xD and at + 4 <= self.end else None

    def loads(self, value):
        return [a for a in range(BASE, self.end - 1, 2) if self.half(a) >> 12 == 0xD and
                (self.literal(a) or (0, None))[1] == value]

    def branch(self, a):
        op = self.half(a)
        if op >> 12 not in (0xA, 0xB):
            return None
        d = op & 0xFFF
        return a + 4 + 2 * (d - 0x1000 if d & 0x800 else d)

    def callers(self, routine):
        """BSR and BRA to the routine, and loads of its address."""
        return sorted([a for a in range(BASE, self.end - 1, 2) if self.branch(a) == routine] + self.loads(routine))


def hx(values):
    values = list(values)
    return " ".join("%08X" % v for v in values) or "none"


trial, retail = Program(1146), Program(1147)
print("== The programs")
for name, p in (("trial", trial), ("retail", retail)):
    info = json.load(open(p.folder + "/startup-info.json"))
    print("%s: %s %s %s, %d bytes, CRC-32 %08X, SHA-256 %s" % (name, info["product"], info["version"], info["region"],
          len(p.data), zlib.crc32(p.data), hashlib.sha256(p.data).hexdigest()))
names = re.findall(rb"([A-Za-z][A-Za-z0-9]+) Ver(?:sion)? ?([0-9][0-9.]*[a-z]?) ?(?:Build:([A-Z][a-z]{2} [0-9 ]\d \d{4}))?", trial.data)
print("libraries in the trial:", ", ".join("%s %s (%s)" % (n.decode(), v.decode(), d.decode() or "no date") for n, v, d in names))

print("\n== The two copies of the start-up code (trial)")
A, B, SELECT = 0x8C0101A0, 0x8C010340, 0x8C0106A0
same = differ = literals = 0
a, b = A, B
while True:
    x, y = trial.half(a), trial.half(b)
    if x >> 12 == 0xD:
        assert x == y and trial.literal(a)[1] == trial.literal(b)[1]
        literals += 1
    if trial.branch(a) is not None and x >> 12 == 0xB:
        assert trial.branch(a) == trial.branch(b), "a call to another place"
    elif x != y:
        differ += 1
    same += 1
    if x == 0x000B:
        break
    a, b = a + 2, b + 2
print("copy A %08X, copy B %08X: %d instructions each, %d that differ in what they do; %d literals, all with equal values, "
      "each copy from its own pool" % (A, B, same, differ, literals))
for name, copy in (("A", A), ("B", B)):
    print("copy %s is called from: %s (the selector is %08X)" % (name, hx(trial.callers(copy)), SELECT))
print("the selector is called from:", hx(trial.callers(SELECT)))
INIT = 0x8C0A9784
for name, slot in (("A", 0x8C010278), ("B", 0x8C010418)):
    load = trial.loads(INIT)
    mine = [x for x in load if trial.literal(x)[0] == slot]
    pr = next(x for x in range(mine[0], mine[0] + 40, 2) if trial.half(x) & 0xF0FF == 0x400B) + 4
    print("copy %s: heap start %08X from slot %08X, loaded at %08X into R%d, call %08X, return %08X" % (
        name, INIT, slot, mine[0], trial.half(mine[0]) >> 8 & 15, pr - 4, pr))
print("every load of the heap start's address in the program:", hx(trial.loads(INIT)))
print("every load of the controller driver's start (8C044880):", hx(trial.loads(0x8C044880)))

print("\n== The pool")
for name, p, cell, bytes_ in (("trial", trial, 0x8C10C3CC, None),):
    end = p.word(cell)
    begin = (end + 31 & ~31) + 32 if end & 31 else end + 32
    size = 0x8D000000 - begin
    lease = (begin + 32, begin + 32 + 0x47000)
    print("%s: program end %08X (cell %08X); pool %08X + %X = %d bytes up to %08X" % (name, end, cell, begin, size, size, begin + size))
    print("  the reader's memory (0x47000 bytes, the pool's lowest block): %08X-%08X; %d bytes stay for the game" % (
        lease[0], lease[1], size - 0x47000 - 64))
    b1 = (0x8CD59000, 0x8CDA0000)
    print("  round B1's place for the retail version, %08X-%08X, lies %s the trial's own pool" % (
        b1[0], b1[1], "inside" if begin <= b1[0] and b1[1] <= begin + size else "outside"))
print("  most of the pool that the retail family used on the console (memory maps of 19 December): Shutokou Battle "
      "8C241260-8CC00000 = %d, Tokyo Xtreme Racer (US) 8C22F1A0-8CD20000 = %d bytes" % (0x8CC00000 - 0x8C241260, 0x8CD20000 - 0x8C22F1A0))


def writes_through(p, cell, span=1200):
    """Follows the register that holds *cell from each load of the cell's address, in straight line up to the
    routine's end (or 1,200 bytes); returns the writes of a changed first word (address, what was done to it). It is a
    search, not a proof: a pointer kept in a structure is not followed."""
    out = {}
    for start in p.loads(cell):
        r = {p.half(start) >> 8 & 15: "cell"}
        a = start + 2
        while a < min(start + span, p.end - 1):
            op = p.half(a)
            n, m, hi, lo = op >> 8 & 15, op >> 4 & 15, op >> 12, op & 15
            if hi == 0xD:
                v = (p.literal(a) or (0, None))[1]
                r[n] = "cell" if v == cell else ("mask", v - (1 << 32) if v is not None and v >> 31 else v)
            elif hi == 0xE:
                r[n] = ("mask", (op & 255) - (256 if op & 128 else 0))
            elif hi == 0x9:
                v = p.half(a + 4 + 2 * (op & 255))
                r[n] = ("mask", v - 65536 if v & 0x8000 else v)
            elif hi == 6 and lo == 2:
                r[n] = {"cell": "block", "block": "flags"}.get(r.get(m)) if isinstance(r.get(m), str) else None
            elif hi == 6 and lo == 3:
                r[n] = r.get(m)
            elif hi == 0xC and n in (9, 11):
                r[0] = ("sets" if n == 11 else "keeps only", op & 255) if r.get(0) == "flags" else None
            elif hi == 2 and lo in (9, 11):
                x, y = r.get(n), r.get(m)
                other = y if x == "flags" else x if y == "flags" else None
                r[n] = (("sets" if lo == 11 else "keeps only"), other[1] if isinstance(other, tuple) else None) if "flags" in (x, y) else None
            elif hi == 2 and lo == 2 and r.get(n) == "block" and isinstance(r.get(m), tuple):
                out[a] = r[m]
            elif op == 0x000B:
                break
            elif hi in (3, 5, 6, 7) or (hi == 4 and lo in (0, 1, 4, 5, 8, 9)) or (hi == 0 and lo in (12, 13, 14)):
                r[n] = None
            elif (hi == 4 and op & 255 == 0x0B) or hi == 0xB:
                for k in range(8):
                    r.pop(k, None)
            elif (hi == 8 and n in (4, 5)) or (hi == 0xC and n in (4, 5, 6, 7)):
                r[0] = None
            a += 2
    return out


print("\n== What starts the hardware again (trial)")
for name, cell in (("the game's own flags", 0x8C04FC88), ("the race's flags", 0x8C05B2B8)):
    w = writes_through(trial, cell)
    sets = {a: w[a] for a in w if w[a][0] == "sets" and w[a][1] is not None}
    print("%s (*%08X = %08X): %d writes found; mask 4 set at %s; mask 2 set at %s; all that set a mask: %s" % (
        name, cell, trial.word(cell), len(w), hx(a for a in sorted(sets) if sets[a][1] & 4), hx(a for a in sorted(sets) if sets[a][1] & 2),
        ", ".join("%08X %X" % (a, sets[a][1] & 0xFFFFFFFF) for a in sorted(sets))))
print("the race's end 8C01A072 (it sets mask 4 at 8C01A1AE) is reached from:", hx(trial.callers(0x8C01A072)))
print("main loop: soft reset -> restart at 8C01058C; mask 4 at a frame's end -> restart at 8C01065C; both enter the selector with 1, copy B")
limit = lambda at: trial.half(at + 4 + 2 * (trial.half(at) & 255)) if trial.half(at) >> 12 == 9 else None
print("the title's demo: the 'press start' screen counts frames against %s at 8C040CD4 and then starts a race of mode 6; the "
      "race routine counts such a race against %s at 8C01A264 and then goes to the race's end" % (limit(0x8C040CD4), limit(0x8C01A264)))
words = re.findall(rb"(?:[A-Z] ){3,}[A-Z](?:  +(?:[A-Z] )*[A-Z])?", trial.data[0x3D500:0x3D8F0])
print("words of the pause menu and the result menu (first letters stand apart in the program):", ", ".join(
    re.sub(r"(?<=\w) (?=\w)", "", w.decode()).replace("  ", " ") for w in words))
offers = [2 in struct.unpack_from("<4H", trial.data, 0x3D844 + 8 * m) for m in range(6)]
print("the result menu's answers by race mode (table 8C04D844): END RACE is answer 2, which the race routine takes to 8C01A3C8; "
      "modes that offer it: %s; not offered in: %s" % (" ".join(str(m) for m in range(6) if offers[m]), " ".join(str(m) for m in range(6) if not offers[m])))

print("\n== The disc")
for name, p in (("trial", trial), ("retail", retail)):
    info = json.load(open(p.folder + "/startup-info.json"))
    music = [t for t in info["tracks"] if t["control"] == 0 and t["start_lba"] >= 45000]
    length = lambda t: (t["end_lba"] - t["start_lba"]) // 75
    print("%s: %d tracks, %d of CD music, %d:%02d in all: %s" % (name, len(info["tracks"]), len(music),
          sum(t["end_lba"] - t["start_lba"] for t in music) // 75 // 60, sum(t["end_lba"] - t["start_lba"] for t in music) // 75 % 60,
          " ".join("%d=%d:%02d" % (t["number"], length(t) // 60, length(t) % 60) for t in music)))
    print("  %d files; the largest: %s" % (len(info["inventory"]), ", ".join("%s %d" % (f["path"], f["bytes"]) for f in
          sorted(info["inventory"], key=lambda f: -f["bytes"])[:3])))
for number in (1146, 1147, 1322, 1324):
    for f in glob.glob(folder(number) + "/SOUND/MANATEE.DRV"):
        d = open(f, "rb").read()
        info = json.load(open(folder(number) + "/startup-info.json"))
        print("SOUND/MANATEE.DRV of %d (%s, %s): %d bytes, SHA-256 %s" % (number, info["product"], info["region"], len(d), hashlib.sha256(d).hexdigest()))
