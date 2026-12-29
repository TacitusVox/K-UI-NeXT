#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""music_place.py : where the CD music may lie in Guilty Gear X's sound memory (second read, 25 December 2026).

1. The sound packs that are in sound memory together, scene by scene, from the disc's file list, and where they end. The
   sets were read at the callers of the game's loaders (8C073C48 a tune, 8C073CC6 STD, 8C073F38 a fight's four, 8C074388
   the sound test's, 8C074484 the main menu's) and of what takes packs away (8C073C94 the tune, 8C0740A8 the four, 8C073C9E
   all). Packs lie one after another from 0x10000, in slot order; the library copies the length that stands in a
   pack's header, in whole words and without rounding (8C090A40, 8C0902F0) [program]. That length is taken here as the
   file's length.
2. Where the driver's echo memory begins, by the size byte (0x13) in the header of the first pack. The game's own driver
   runs on the ARM model of pool_model.py and gets made-up packs in the order in which the game's library hands them over.
3. The fullest scene, the character select, on the same model: the tune first, then STD, which makes the driver move the
   tune up. Every access of the driver from 0x1DB000 up is watched.
4. The start-up and 6,400 random commands, watched the same way.

Rerun: B2_CORPUS=<the unpacked bundle> python3 -B music_place.py . Needs the Python package unicorn. The packs are not on
hand, so what byte 0x13 of the game's first pack (BGM24.BIN) holds is not known. A host model, not a console result."""
import os, random, struct, sys
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_WRITE
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pool_model as pm
from prog import CORPUS, FOLDERS, inventory

PACKS, OLD, PLACE, END = 0x10000, (0x1E8000, 0x1EC000), 0x1DC400, 0x1E0000
size = inventory("ggx")
image = open(os.path.join(CORPUS, "games", FOLDERS["ggx"], "AICADRV.BIN"), "rb").read()
build = dict(pm.BUILDS[pm.le(image, 0xC4) & 0xFFFF])
build.update(pm.places(image))
good = True


def check(what, ok):
    global good
    good = good and ok
    print("  %s: %s" % ("ok" if ok else "NOT ok", what))


def tune(n):
    return size["BGM%02d.BIN" % n]


STD = size["STD.BIN"]
voices = sorted(b for n, b in size.items() if len(n) == 8 and n[2] == "S" and n[3] in "ABC" and n.endswith(".BIN"))
effects = sorted(b for n, b in size.items() if len(n) == 8 and n[2:4] == "SD" and n.endswith(".BIN"))
print("1. Packs together, scene by scene")
top = 0
for scene, total in (("character select: tune 23, then STD", tune(23) + STD),
                     ("stage select, profile: the largest of tunes 24, 29, 30, and STD", max(tune(24), tune(29), tune(30)) + STD),
                     ("versus: tune 27 alone", tune(27)),
                     ("the main menu: STD, the largest voice pack twice", STD + 2 * voices[-1]),
                     ("the sound test: STD, the largest voice pack, the largest effects pack", STD + voices[-1] + effects[-1]),
                     ("a fight: STD, the largest voice pack twice, the largest effects pack twice", STD + 2 * voices[-1] + 2 * effects[-1])):
    print("  %-75s %8d bytes, end %06x" % (scene, total, PACKS + total))
    top = max(top, PACKS + total)
print("  %-75s %8d bytes, end %06x" % ("(never together: tune 27 and STD)", tune(27) + STD, PACKS + tune(27) + STD))
check("the packs end at %06x, below the music's place %06x" % (top, PLACE), top <= PLACE)


def command(m, word):
    m.w32(0x400 + (m.u32(0x44) & 0xFF), word)


def wait(m, test, what):
    for _ in range(200000):
        m.tick()
        m.run(1500)
        if m.fault:
            sys.exit("%s: fault %s" % (what, m.fault))
        if test():
            return
    sys.exit(what + ": never")


def pack(n, echo, name, fill=0):
    p = bytearray([fill]) * n
    p[0:0x60] = bytes(0x60)
    p[0:4] = b"DTPK"
    struct.pack_into("<II", p, 4, name, n)
    p[0x13] = echo
    struct.pack_into("<I", p, 0x20, 0x40)
    return bytes(p)


def hand_over(m, slot, at, data, move=None):
    """the library's order: the slot's word, the hold command, [the move,] the bytes, the release"""
    m.w32(0x60 + 4 * slot, at if move is None else 0x100)
    command(m, 0x18A0)
    wait(m, lambda: m.u32(0xB4), "hold")
    if move:
        for a, v in zip((0x90, 0x94, 0x98), move):
            m.w32(a, v)
        command(m, 0x2000A0)
        wait(m, lambda: not m.u32(0x98), "move")
    m.mu.mem_write(at, data)
    m.w32(0xB0, 1)
    wait(m, lambda: not m.u32(0xB4), "release")
    m.w32(0xB0, 0)
    for _ in range(50):
        m.tick()
        m.run(1500)


def echo_begin(m):
    """where the driver's own "clear the echo memory" begins and ends"""
    m.mu.mem_write(0x1C0000, b"\x11" * 0x40000)
    assert m.call(0x5CE8)[0]
    mem = bytes(m.mu.mem_read(0x1C0000, 0x40000))
    hit = [i for i in range(0, 0x40000, 4) if mem[i:i + 4] != b"\x11" * 4]
    return (0x1C0000 + hit[0], 0x1C0000 + hit[-1] + 4) if hit else (0, 0)


def reserved(m):
    return not {62, 63} & set(m.free_list())


print("2. The echo memory, by the first pack's size byte")
lowest = 0x200000
for echo in range(4):
    m = pm.start(image, build, "store")
    hand_over(m, 7, PACKS, pack(0x4000, echo, 0x700))
    first = echo_begin(m)
    hand_over(m, 0, PACKS, pack(0x4000, echo + 1 & 3, 0x101))
    second = echo_begin(m)
    lowest = min(lowest, first[0])
    print("  byte %d: %06x-%06x; after a later pack with byte %d: %06x-%06x; channels 62 and 63 stay out: %s" %
          ((echo,) + first + (echo + 1 & 3,) + second + (reserved(m),)))
    good = good and first == second and reserved(m)
check("at its largest the echo memory begins at %06x, where the music's place ends" % lowest, lowest == END)
check("the first place of the study, %06x-%06x, lies inside it" % OLD, OLD[0] >= lowest)


def watched(m, begin, seen):
    def touch(mu, access, address, width, value, data):
        seen.append((address, access == UC_MEM_WRITE))
    m.mu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, touch, begin=begin, end=0x1FFFFF)


print("3. The character select on the driver")
for echo in (2, 3):
    m = pm.start(image, build, "store")
    hand_over(m, 7, PACKS, pack(tune(23), echo, 0x700, 0x22))
    seen = []
    watched(m, 0x1DB000, seen)
    hand_over(m, 0, PACKS, pack(STD, 0, 0x100), move=(PACKS, PACKS + STD, tune(23)))
    mem = bytes(m.mu.mem_read(0x1D0000, 0x30000))
    last = 0x1D0000 + max(i for i in range(0, 0x30000, 4) if mem[i:i + 4] == b"\x22" * 4) + 4
    above = [a for a, w in seen if a >= PLACE]
    print("  byte %d: the moved tune ends at %06x; accesses from 1DB000 up: %d, the highest at %06x; from %06x up: %d; "
          "channels stay out: %s" % (echo, last, len(seen), max(a for a, w in seen), PLACE, len(above), reserved(m)))
    good = good and last == top and not above and reserved(m)
check("the driver's own move does not reach the music's place", good)

print("4. Start-up and 6,400 random commands")
seen, plain, rng, stops = [], pm.Model.__init__, random.Random(5), 0


def init(self, *a):
    plain(self, *a)
    watched(self, PLACE, seen)


pm.Model.__init__ = init
m = pm.start(image, build, "store")
for n in range(6400):
    at = m.u32(0x44) & 0xFF
    m.w32(0x400 + at, 0x80 + n % 0x80 | rng.randrange(1 << 24) << 8)
    ok = True
    for _ in range(3):
        m.tick()
        ok = ok and m.run(2500)
    if not (ok and (m.u32(0x44) == at + 4 & 0xFF or m.run(100000)) and m.u32(0x44) == at + 4 & 0xFF):
        stops += 1
        m = pm.start(image, build, "store")
inside = [a for a, w in seen if PLACE <= a < END]
print("  %d commands without sense stopped the driver, which was then started again" % stops)
check("accesses in %06x-%06x: %d (above it, the echo memory: %d)" % (PLACE, END, len(inside), len(seen) - len(inside)), not inside)
print("all good" if good else "FAILED")
sys.exit(0 if good else 1)
