#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ggx_edits.py : Guilty Gear X's four memory edits (53 halfwords), held here and tested on the owner's own program.

B2_CORPUS=<the unpacked bundle> REPO_TREE=<a K-UI tree, for tests/sh4_mini.py> python3 ggx_edits.py [list]

list prints the 53 rows, offset and new value (this study's own code, not the game's). The game's bytes that a row expects
are read from the program at build time; they are not here. Without list: static checks on the whole program, then the
game's own functions run before and after the edits in tests/sh4_mini.py with the file loader and the sound upload stubbed.
"""
import hashlib, json, os, struct, sys, zlib
BASE, SIZE, CRC = 0x8C010000, 1480640, 0x8E04D305
SHA = "bfd800e913e3940a"
FOLDER = "games/524-T-2402M-GUILTY-GEAR-X/"
LOADER, UPLOAD, HEAPINIT, WRITE, START = 0x8C025FE6, 0x8C090A40, 0x8C025F10, 0x8C0902D0, 0x8C090830
FRAME_TIMER = 0x8C08AD90
TUNE, SOUND, NAMES, HEAP, HEAPBYTES = 0x8C073C48, 0x8C07422A, 0x8C0A3F48, 0x0C190000, 0x170000

# 1. the picture library's vertex buffer: the pointer's literal, 0CF9C000 -> 0CFB9000 (same size, 0x40000)
VERTEX = {0x318: 0x9000, 0x31A: 0x0CFB}
# 2. the tune loader: through the game's own empty heap, then the heap's own start again
TUNES = {0x63C48 + 2 * i: int(w, 16) for i, w in enumerate(
    "2fe6 4f22 d030 4408 044e 2448 8917 9e1a 4e28 50e2 2008 8b12 d32e 65e3 430b 7520 2008 8b04 d32c 64e3 7420 430b e507 "
    "2f06 d305 64e3 e517 430b 4528 a001 60f6 e000 4f26 000b 6ef6 0c19 5f10 8c02".split())}
# 3. the end of sound_Init: 4B003E02 to A080B300, channels 62 and 63 out of the driver's list for good
CHANNELS = {0x6423E + 2 * i: int(w, 16) for i, w in enumerate(
    "d302 d402 d503 432b 4f26 02d0 8c09 3e02 4b00 b300 a080".split())}
# 4. the main loop's timer routine: timer 0 is not stopped (TSTR) and its count is not set back (TCNT0), 27 December 2026
CLOCK = {0x7ADAA: 0x0009, 0x7ADBE: 0x0009}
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
    info = json.load(open(os.path.join(corpus, FOLDER, "startup-info.json")))
    files = info["inventory"]
    files = files.get("files", files) if isinstance(files, dict) else files
    size = {f["path"].upper(): f["bytes"] for f in files}
    edited = bytearray(image)
    changed = 0
    for o, v in EDITS.items():
        changed += struct.unpack_from("<H", image, o)[0] != v
        struct.pack_into("<H", edited, o, v)
    edited = bytes(edited)
    print("%d halfwords, %d of them differ from the program's: vertex pointer %d, tune loader %d, sound_Init %d, timer 0 %d" % (
        len(EDITS), changed, len(VERTEX), len(TUNES), len(CHANNELS), len(CLOCK)))

    # --- static: who else reaches the edited places
    ranges = [(BASE + min(d), BASE + max(d) + 2) for d in (VERTEX, TUNES, CHANNELS)] + [(BASE + o, BASE + o + 2) for o in CLOCK]
    entries = {TUNE}                                                # the one edited address that callers use
    words = struct.unpack("<%dH" % (len(image) // 2), image)
    inside = lambda a: any(lo <= a < hi for lo, hi in ranges)
    branches, loads, literals, pool = [], [], [], []
    for i, op in enumerate(words):
        pc = BASE + 2 * i
        if inside(pc):
            continue
        if not i & 1 and i + 1 < len(words) and 0x8C01 <= words[i + 1] < 0x8C18:   # half of a stored address, not code
            pool.append(pc)
            continue
        if op >> 12 in (0xA, 0xB):
            d = op & 0xFFF
            to = pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d)
            if inside(to) and to not in entries:
                branches.append((pc, to))
        elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            d = op & 0xFF
            to = pc + 4 + 2 * (d - 0x100 if d & 0x80 else d)
            if inside(to) and to not in entries:
                branches.append((pc, to))
        elif op >> 12 == 0x9 and inside(pc + 4 + 2 * (op & 0xFF)):
            loads.append((pc, pc + 4 + 2 * (op & 0xFF)))
        elif op >> 12 == 0xD and inside((pc & ~3) + 4 + 4 * (op & 0xFF)):
            loads.append((pc, (pc & ~3) + 4 + 4 * (op & 0xFF)))
        elif op >> 8 == 0xC7 and inside((pc & ~3) + 4 + 4 * (op & 0xFF)):
            loads.append((pc, (pc & ~3) + 4 + 4 * (op & 0xFF)))
    for o in range(0, len(image) - 3, 2):
        v = struct.unpack_from("<I", image, o)[0]
        if inside((v & 0x1FFFFFFF) | 0x80000000) and v not in entries and not inside(BASE + o):
            literals.append((BASE + o, v))
    print("(%d halfwords skipped: each is the low half of a stored address of the program)" % len(pool))
    print("from outside the edited places: branches into them %s" % (["%x->%x" % b for b in branches] or "none"))
    print("  loads of a word inside them: %s" % ", ".join("%x reads %x" % l for l in loads))
    print("  words that hold an address inside them: %s" % (["%x holds %x" % l for l in literals] or "none"))
    if branches or literals or loads != [(0x8C01022C, 0x8C010318)]:
        fail("something else reaches the edited places")
    calls = [BASE + o for o in range(0, len(image) - 3, 4) if struct.unpack_from("<I", image, o)[0] == TUNE]
    print("  literals that name the tune loader itself: %d" % len(calls))

    # --- the literals the new code uses are the ones the old code used, untouched
    for a, v in ((0x8C073D10, NAMES), (0x8C073D1C, LOADER), (0x8C073D20, UPLOAD)):
        if struct.unpack_from("<I", edited, a - BASE)[0] != v:
            fail("literal %x" % a)

    # --- run the game's own functions
    class Game(sh4_mini.Machine):
        """Stubs log r4-r6, clobber r1-r7 as a callee may, and return a set value."""
        def step(self):
            stub = self.stubs.get(self.pc)
            if stub is None:
                op = self.read_code(self.pc)                              # four that sh4_mini.py has not: SR and a constant's copy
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
            result = stub() if callable(stub) else stub
            for r in range(1, 8):
                self.r[r] = 0xDEAD0000 + r
            self.r[0] = result
            self.pc = self.pr

    def machine(program, stubs):
        m = Game()
        m.stubs, m.log = stubs, []
        m.map(0x8C010000, bytearray(program))
        m.stack = m.map(0x8C00E000, bytearray(0x1400))
        m.heap = m.map(HEAP, bytearray(HEAPBYTES))
        return m

    name = lambda n: struct.unpack_from("<I", image, NAMES - BASE + 4 * n)[0]
    text = lambda a: image[a - BASE:image.index(b"\0", a - BASE)].decode()
    # the heap's state after the game's own start of it, run for real
    m = machine(image, {})
    m.heap[:] = b"\xA5" * HEAPBYTES
    m.call(HEAPINIT, HEAP, HEAPBYTES, stack=0x8C00F3C0)
    fresh = bytes(m.heap)
    print("the game's heap start fills all %x bytes, then writes the header words %s; block count word %d" % (
        HEAPBYTES, " ".join("%08x" % v for v in struct.unpack_from("<5I", fresh)), struct.unpack_from("<I", fresh, 8)[0]))
    if any(fresh[0x14:]) or struct.unpack_from("<I", fresh, 8)[0]:
        fail("the heap's start is not what the edit relies on")
    good = errors = largest = 0
    for n in range(34):
        for load_result, upload_result in ((0, 0), (0, 7), (1, 0), (2, 0), (3, 0)):
            seen = []
            for program in (image, edited):
                real = n == 27 and load_result == 0 and upload_result == 0      # once with the heap's start run for real
                stubs = {LOADER: load_result, UPLOAD: upload_result}
                if not real:
                    stubs[HEAPINIT] = 0
                m = machine(program, stubs)
                m.heap[:0x40] = fresh[:0x40]
                if real and program is edited:
                    m.heap[0x20:] = b"\x5A" * (HEAPBYTES - 0x20)                # the tune lies there
                result = m.call(TUNE, n, stack=0x8C00F3C0)
                if real and program is edited and bytes(m.heap) != fresh:
                    fail("the heap is not as its own start leaves it")
                seen.append((result, m.log))
            (old, a), (new, b) = seen
            if not name(n):
                if a or b or new:
                    fail("tune %d has no name" % n)
                continue
            want = [(LOADER, name(n), HEAP + 0x20)] + ([(UPLOAD, HEAP + 0x20, 7)] if not load_result else [])
            if load_result or upload_result or n != 27:
                want.append((HEAPINIT, HEAP, HEAPBYTES))
            if [x[:3] for x in b] != want or new != old or [x[0] for x in a] != [LOADER] + ([UPLOAD] if not load_result else []):
                fail("tune %d: %s / %s, results %x %x" % (n, a, b, old, new))
            good += not load_result and not upload_result
            errors += bool(load_result or upload_result)
        if name(n):
            largest = max(largest, HEAP + 0x20 + (size[text(name(n)).upper()] + 2047) // 2048 * 2048)
    print("tune loader, before and after: %d tunes with a name give the same calls to loader and upload (slot 7) and the same "
          "result; %d runs with an error give the same error; the heap is started again each time" % (good, errors))
    print("the largest tune ends at %08x, the heap at %08x" % (largest, HEAP + HEAPBYTES))
    m = machine(edited, {LOADER: 0, UPLOAD: 0, HEAPINIT: 0})
    struct.pack_into("<I", m.heap, 8, 1)
    if m.call(TUNE, 27, stack=0x8C00F3C0) != 0 or m.log:
        fail("the guard")
    print("with one block in the heap the edited loader returns 0 and loads nothing")

    # sound_Init: the write function itself runs, with the bus busy for a while
    for program, what in ((image, "before"), (edited, "after")):
        for started in (0, 0xFFFFFFFF):
            m = machine(program, {LOADER: 0, START: started, 0x8C025D54: 0})
            busy = [0x11, 0x20, 0x10, 0x01, 0]
            stores = []
            m.devices[0xA05F688C] = (lambda width: busy.pop(0) if len(busy) > 1 else busy[0], None)
            m.devices[0xA080B300] = (None, lambda value, width: stores.append((width, value)))
            result = m.call(SOUND, stack=0x8C00F3C0)
            print("sound_Init %s, driver start returns %x: calls %s, stores to A080B300 %s, returns %x" % (
                what, started, " ".join("%x" % x[0] for x in m.log), ["%d bytes %08x" % s for s in stores] or "none", result))
            if (program is edited) != (stores == [(4, 0x4B003E02)]) or (program is edited and result):
                fail("sound_Init")
    # the timer routine, called twice as two frames, on a model of the timer unit that logs every store
    for program, what in ((image, "before"), (edited, "after")):
        m = machine(program, {})
        m.map(0x8C12C100, bytearray(0x20))
        unit, stores = {0x00: 0, 0x04: 1, 0x08: 0xFFFFFFFF, 0x0C: 0x12345678, 0x10: 2}, []
        for o in unit:
            m.devices[0xFFD80000 + o] = (lambda width, o=o: unit[o],
                                         lambda value, width, o=o: (stores.append((o, value)), unit.__setitem__(o, value)))
        m.sr = 0x40000000
        for frame in range(2):
            m.call(FRAME_TIMER, stack=0x8C00F3C0)
        count = [v for o, v in stores if o == 0x0C]
        stopped = [v for o, v in stores if o == 0x04 and not v & 1]
        print("timer routine %s, two frames: stops %d, count set back %d times, rate %d, reload %08x, runs %d, interrupts %s" % (
            what, len(stopped), len(count), unit[0x10], unit[0x08], unit[0x04] & 1, "open" if not m.sr & 0xF0 else "shut"))
        if (len(count), len(stopped)) != ((0, 0) if program is edited else (2, 2)) or unit[0x10] != 2 or \
                unit[0x08] != 0xFFFFFFFF or not unit[0x04] & 1 or m.sr & 0xF0:
            fail("the timer routine")
    print("all good")


if __name__ == "__main__":
    main()
