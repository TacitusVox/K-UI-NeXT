#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ggs_edits.py : the memory edits for Guilty Gear X's sample disc (Taikenban, 6107937), held here and tested on the owner's
own program.

B2_CORPUS=<the unpacked bundle> REPO_TREE=<a K-UI tree, for tests/sh4_mini.py> python3 ggs_edits.py [list]

list prints the rows, offset and new value (this study's own code, not the game's). Without list: static checks on the
whole program, then the game's own functions before and after the edits, with the file loader and the sound upload stubbed.
"""
import hashlib, json, os, struct, sys, zlib
BASE, SIZE, CRC = 0x8C010000, 1419392, 0x3D6E0E02
SHA = "b9126b5f"
FOLDER = "games/525-6107937-GUILTY-GEAR-X-SAMPLE/"
LOADER, UPLOAD, HEAPINIT, WRITE, START = 0x8C024C6E, 0x8C0806A0, 0x8C024BCC, 0x8C07FF30, 0x8C080490
TUNE, SOUND, FRAME_TIMER, NAMES, COPY = 0x8C06CDF4, 0x8C06D3EE, 0x8C07A9F0, 0x8C0929D0, 0x8C083ED4
HEAP, HEAPBYTES, B23, B24, PLACE, VERTEX_AT = 0x0C190000, 0x170000, 0x0CD0D000, 0x0CE3D800, 0x0CF78000, 0x0CFBF000
# The reader refuses a disc read that touches its lease or the 32 bytes under it (native_resident_lease in
# src/loader/vmu_native_background_resident.c). The first build missed this: a file ended right at the lease.
GUARD = 32


def row(at, words):
    return {at + 2 * i: int(w, 16) for i, w in enumerate(words.split())}


# 1. the picture library's vertex buffer: the pointer's literal, 0CF9C000 -> 0CFBF000 (same size, 0x40000)
VERTEX = row(0x310, "f000 0cfb")
# 2. the tune loader (../cdda-ggs-build/tune27.s): tune 27 through the game's own empty heap; one literal of an error text now holds the heap
TUNES = {**row(0x5CE0A, "de32 60d3 8817 8907 de31 881b 8b04 de32 50e2 2008 8b19 7e20 64d3 4408 34fc 65e3 d22c 420b 6442 "
                        "d32b e507 430b 64e3 60d3 881b 8b0a d429 e517 d302 430b 4528 a004 0009 4bcc 8c02 0009 0009"),
         **row(0x5CEE4, "0000 0c19")}
# 3. the end of sound_Init: 4B003E02 to A080B300, channels 62 and 63 out of the driver's list for good
CHANNELS = row(0x5D402, "d302 d402 d503 432b 4f26 ff30 8c07 3e02 4b00 b300 a080")
# 4. the main loop's timer routine: timer 0 is not stopped and its count is not set back
CLOCK = {0x6AA0A: 0x0009, 0x6AA1E: 0x0009}
EDITS = {**VERTEX, **TUNES, **CHANNELS, **CLOCK}


def fail(text):
    sys.exit("FAILED: " + text)


def main():
    if sys.argv[1:] == ["list"]:
        for o in sorted(EDITS):
            print("%06x %04x" % (o, EDITS[o]))
        return
    corpus = os.environ["B2_CORPUS"]
    sys.path.insert(0, os.path.join(os.environ["REPO_TREE"], "tests"))
    import sh4_mini
    image = open(os.path.join(corpus, FOLDER, "1ST_READ.BIN"), "rb").read()
    if len(image) != SIZE or zlib.crc32(image) != CRC or not hashlib.sha256(image).hexdigest().startswith(SHA):
        fail("another program")
    files = json.load(open(os.path.join(corpus, FOLDER, "startup-info.json")))["inventory"]
    files = files.get("files", files) if isinstance(files, dict) else files
    size = {f["path"].upper(): (f["bytes"] + 2047) // 2048 * 2048 for f in files}
    edited, changed = bytearray(image), 0
    for o, v in EDITS.items():
        changed += struct.unpack_from("<H", image, o)[0] != v
        struct.pack_into("<H", edited, o, v)
    edited = bytes(edited)
    print("%d halfwords, %d of them differ from the program's: vertex pointer %d, tune loader %d, sound_Init %d, timer 0 %d" % (
        len(EDITS), changed, len(VERTEX), len(TUNES), len(CHANNELS), len(CLOCK)))
    word = lambda a, d=image: struct.unpack_from("<I", d, a - BASE)[0]
    if (word(0x8C010310), word(0x8C06CED4), word(0x8C06CED8), word(0x8C06CEDC), word(0x8C06CEE0)) != (0x0CF9C000, B23, B24, LOADER, UPLOAD):
        fail("the literals")

    # --- static: who else reaches the edited places
    ranges, run = [], None
    for o in sorted(EDITS):
        if run and o == run[1]:
            run[1] = o + 2
        else:
            run = [o, o + 2]
            ranges.append(run)
    ranges = [(BASE + a, BASE + b) for a, b in ranges]
    words = struct.unpack("<%dH" % (len(image) // 2), image)
    inside = lambda a: any(lo <= a < hi for lo, hi in ranges)
    # what leaves a changed stretch or enters it: the tune loader's own first instructions fall into it; its end falls out
    branches, loads, literals = [], [], []
    for i, op in enumerate(words):
        pc = BASE + 2 * i
        if inside(pc) or (not i & 1 and i + 1 < len(words) and 0x8C01 <= words[i + 1] < 0x8C17):
            continue
        if op >> 12 in (0xA, 0xB):
            to = pc + 4 + 2 * ((op & 0xFFF ^ 0x800) - 0x800)
        elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            to = pc + 4 + 2 * ((op & 0xFF ^ 0x80) - 0x80)
        else:
            to = 0
            at = pc + 4 + 2 * (op & 0xFF) if op >> 12 == 9 else (pc & ~3) + 4 + 4 * (op & 0xFF) if op >> 12 == 13 or op >> 8 == 0xC7 else 0
            if inside(at):
                loads.append((pc, at))
        if inside(to):
            branches.append((pc, to))
    for o in range(0, len(image) - 3, 2):
        v = struct.unpack_from("<I", image, o)[0]
        if inside((v & 0x1FFFFFFF) | 0x80000000) and not inside(BASE + o):
            literals.append((BASE + o, v))
    print("from outside the edited places: branches into them %s; loads of a word inside them: %s; words that hold an address "
          "inside them: %s" % (["%x->%x" % b for b in branches] or "none", ", ".join("%x reads %x" % l for l in loads) or "none",
                               ["%x holds %x" % l for l in literals] or "none"))
    if branches or literals or loads != [(0x8C01021C, 0x8C010310)]:
        fail("something else reaches the edited places")

    class Game(sh4_mini.Machine):
        """Stubs log r4-r6, clobber r1-r7 as a callee may, and return a set value."""
        def step(self):
            if self.pc == COPY and COPY not in self.stubs:          # the compiler's own copy: r2 to r1, r0 bytes
                for i in range(0, self.r[0], 4):
                    self.write(self.r[1] + i, self.read(self.r[2] + i, 4), 4)
                self.pc = self.pr
                return
            stub = self.stubs.get(self.pc)
            if stub is None:
                op = self.read_code(self.pc)
                if op in (0x0002, 0x400E, 0xF308, 0xF33A):
                    if op == 0x0002:
                        self.r[0] = self.sr
                    elif op == 0x400E:
                        self.sr = self.r[0]
                    elif op == 0xF308:
                        self.fr3 = self.read(self.r[0], 4)
                    else:
                        self.write(self.r[3], self.fr3, 4)
                    self.pc += 2
                    return
                return super().step()
            self.log.append((self.pc, self.r[4], self.r[5], self.r[6]))
            for r in range(1, 8):
                self.r[r] = 0xDEAD0000 + r
            self.r[0] = stub
            self.pc = self.pr

    def machine(program, stubs):
        m = Game()
        m.stubs, m.log = stubs, []
        m.map(0x8C010000, bytearray(program))
        m.stack = m.map(0x8C00E000, bytearray(0x1400))
        m.heap = m.map(HEAP, bytearray(HEAPBYTES))
        return m

    text = lambda a: image[a - BASE:image.index(b"\0", a - BASE)].decode()
    m = machine(image, {})
    m.heap[:] = b"\xA5" * HEAPBYTES
    m.call(HEAPINIT, HEAP, HEAPBYTES, stack=0x8C00F3C0)
    fresh = bytes(m.heap)
    print("the game's heap start fills all %x bytes, header words %s" % (HEAPBYTES, " ".join("%08x" % v for v in struct.unpack_from("<5I", fresh))))
    if any(fresh[0x14:]) or struct.unpack_from("<I", fresh, 8)[0]:
        fail("the heap's start is not what the edit relies on")
    for n in (23, 24, 27):
        want_at = {23: B23, 24: B24, 27: HEAP + 0x20}[n]
        for result in ((0, 0), (0, 7), (1, 0)):
            seen = []
            for program in (image, edited):
                real = n == 27 and program is edited
                m = machine(program, {LOADER: result[0], UPLOAD: result[1], 0x8C024A50: 0})
                m.heap[:] = fresh
                if real:
                    m.heap[0x20:] = b"\x5A" * (HEAPBYTES - 0x20)            # the tune lies there
                m.call(TUNE, n, stack=0x8C00F3C0)
                if bytes(m.heap) != fresh:
                    fail("the heap is not as its own start leaves it")
                seen.append([x[:3] for x in m.log if x[0] != 0x8C024A50])
            name = seen[0][0][1]
            old = B23 if n == 23 else B24
            if seen[0] != [(LOADER, name, old), (UPLOAD, old, 7)] or seen[1] != [(LOADER, name, want_at), (UPLOAD, want_at, 7)]:
                fail("tune %d: %s" % (n, seen))
        b = size[text(name).split("\\")[-1].upper()]
        print("tune %d (%s): loaded and handed over at %08x, ends %08x; before %08x, ended %08x" % (n, text(name), want_at, want_at + b, old, old + b))
        if want_at + b > (HEAP + HEAPBYTES if n == 27 else PLACE):
            fail("tune %d does not fit" % n)
    m = machine(edited, {LOADER: 0, UPLOAD: 0})
    struct.pack_into("<I", m.heap, 8, 1)
    m.call(TUNE, 27, stack=0x8C00F3C0)
    if m.log:
        fail("the guard")
    print("tune 27 with one block in the heap: nothing is loaded")

    for program, what in ((image, "before"), (edited, "after")):
        for started in (0, 0xFFFFFFFF):
            m = machine(program, {LOADER: 0, START: started, 0x8C024A50: 0})
            busy, stores = [0x11, 0x20, 0x10, 0x01, 0], []
            m.devices[0xA05F688C] = (lambda width: busy.pop(0) if len(busy) > 1 else busy[0], None)
            m.devices[0xA080B300] = (None, lambda value, width: stores.append((width, value)))
            m.call(SOUND, stack=0x8C00F3C0)
            print("sound_Init %s, driver start returns %x: calls %s, stores to A080B300 %s" % (
                what, started, " ".join("%x" % x[0] for x in m.log), ["%d bytes %08x" % s for s in stores] or "none"))
            if (program is edited) != (stores == [(4, 0x4B003E02)]):
                fail("sound_Init")
    for program, what in ((image, "before"), (edited, "after")):
        m = machine(program, {})
        m.map(0x8C11D7C0, bytearray(0x20))
        unit, stores = {0x00: 0, 0x04: 1, 0x08: 0xFFFFFFFF, 0x0C: 0x12345678, 0x10: 2}, []
        for o in unit:
            m.devices[0xFFD80000 + o] = (lambda width, o=o: unit[o],
                                         lambda value, width, o=o: (stores.append((o, value)), unit.__setitem__(o, value)))
        m.sr = 0x40000000
        for frame in range(2):
            m.call(FRAME_TIMER, stack=0x8C00F3C0)
        count = [v for o, v in stores if o == 0x0C]
        stopped = [v for o, v in stores if o == 0x04 and not v & 1]
        print("timer routine %s, two frames: stops %d, count set back %d times, rate %d, reload %08x, runs %d" % (
            what, len(stopped), len(count), unit[0x10], unit[0x08], unit[0x04] & 1))
        if (len(count), len(stopped)) != ((0, 0) if program is edited else (2, 2)) or unit[0x10] != 2 or not unit[0x04] & 1:
            fail("the timer routine")
    # everything a file loads high up, against the reader's place
    print("the reader's place %08X-%08X, the picture buffer %08X-%08X, 0D000000 is the end" % (PLACE, PLACE + 0x47000, VERTEX_AT, VERTEX_AT + 0x40000))
    for f, at in (("BGM24.BIN", B24), ("PROFILE.BIN", B24), ("WINNER.BIN", B24), ("SELECT.BIN", 0x0CE97A00), ("CP.BIN", 0x0CE97A00), ("STD.BIN", B24),
                  ("PC2.BIN", 0x0CEF4800), ("PC2.BIN", 0x0CF24800), ("MYSC.BIN", B24), ("SLSA.BIN", B24)):
        print("  %-12s %08X-%08X" % (f, at, at + size[f]))
        if at + size[f] > PLACE - GUARD:
            fail(f)
    # sound memory: packs lie one after another from 0x10000; the driver file is the full game's, byte for byte, so
    # ../cdda-unknown-sound-driver-study/music_place.py's run of it holds here: the music's place is 1DC400-1E0000
    raw = {f["path"].upper(): f["bytes"] for f in files}
    voice = max(b for n, b in raw.items() if len(n) == 8 and n[2] == "S" and n[3] in "ABC" and n.endswith(".BIN"))
    effect = max(b for n, b in raw.items() if len(n) == 8 and n[2:4] == "SD" and n.endswith(".BIN"))
    std, driver = raw["STD.BIN"], open(os.path.join(corpus, FOLDER, "AICADRV.BIN"), "rb").read()
    print("sound driver %s" % hashlib.sha256(driver).hexdigest())
    if driver != open(os.path.join(corpus, "games/524-T-2402M-GUILTY-GEAR-X/AICADRV.BIN"), "rb").read():
        fail("another sound driver")
    for scene, total in (("character select: tune 23 alone, all packs were taken away before", raw["BGM23.BIN"]),
                         ("profile: tune 24 alone, likewise", raw["BGM24.BIN"]), ("versus: tune 27 alone, likewise", raw["BGM27.BIN"]),
                         ("start-up: tune 24, taken away, then STD", raw["BGM24.BIN"]),
                         ("a fight: STD, the largest voice pack twice, the largest effects pack twice", std + 2 * voice + 2 * effect)):
        print("  %-78s ends %06x" % (scene, 0x10000 + total))
        if 0x10000 + total > 0x1DC400:
            fail(scene)
    print("all good")


if __name__ == "__main__":
    main()
