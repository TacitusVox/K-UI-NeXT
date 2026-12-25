#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pool_model.py AICADRV.BIN [store|lock] [SEED] : runs a game's own AICADRV sound driver on an ARM7 model and takes two
channels out of its list of 64, in one of two ways:

store  one 32-bit store from the game's side, at the first instruction after the driver has said INIT and before any sound:
       count 2, write index 62, read index 0, fourth byte 4B. Channels 62 and 63 are then never handed out. This is what
       the study's third edit does.
lock   the reader's own way, at any later time: the driver's main loop is held by its own lock byte, the last two channels
       of the list are taken (never channel 0, which the reader's store guard cannot name), and the lock is let go.

Needs the Python package unicorn (pip install unicorn). The driver file is the owner's: it is read in place, and what is
printed is addresses, counts and hashes. The model: the image at 0 of 2 MiB of sound memory, the game's library's own
start-up words, the chip's registers at 0x00800000 as plain memory with a log of every write, and the driver's timer
interrupt raised by hand. The driver calls with `stmdb sp!,{pc}; nop; b target`, which stores the address plus 12 on an
ARM7 and plus 8 here: the model swaps the first two words of each call, which gives the same return and the same sum of
the driver's own check.

What it is not: a console result. No sound data is loaded (the games' packs are not on hand), so no sequence plays.
"""
import hashlib, random, struct, sys
from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_MEM_UNMAPPED
from unicorn.arm_const import *

CALL, NOP = 0xE92D8000, 0xE1A00000
INIT = 0x54494E49
# Functions of the driver the model calls, by its version word (header word 0xC4, low half). Where the list, its three
# counters and the lock byte lie is not here: the model takes them from the driver's own header words, as a reader could.
BUILDS = {
    0x6F4: dict(name="Ver1.78a", records=0xC800, alloc=0x1CB4, voice=0x1C30, free=0x1BF0, link=0x2384),
    0x6A4: dict(name="Ver1.70b", records=0xC000, alloc=0x1B8C, voice=0x1B08, free=0x1AC8, link=0x20C0),
}


def places(image):
    """From header words 0x80 and 0xC0: the driver's variables, the pool's counters, the lock byte and the list."""
    variables, lock = le(image, 0x80) - 0x80, le(image, 0xC0)
    return dict(ip=variables, pool=variables + 0x100, lock=lock, ring=lock + 0xC0,
                lists=(variables + 0x104, variables + 0x108, variables + 0x10C))


def le(b, a):
    return struct.unpack_from("<I", b, a)[0]


class Model:
    def __init__(self, image, build):
        self.b = build
        swapped = bytearray(image)
        self.calls = 0
        for a in range(0x500, len(image) - 7, 4):
            if le(image, a) == CALL and le(image, a + 4) == NOP:
                struct.pack_into("<II", swapped, a, NOP, CALL)
                self.calls += 1
        self.mu = mu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        mu.mem_map(0, 0x200000)
        mu.mem_map(0x800000, 0x10000)
        mu.mem_write(0, bytes(swapped))
        mu.mem_write(len(image), b"\xa5" * (0x20000 - len(image)))
        mu.mem_write(0x50, struct.pack("<I", 0))                    # the library's mode word
        mu.mem_write(0x60, b"\xff" * 32)                            # and its eight empty packs
        self.log, self.touched, self.fault = [], set(), None
        self.watch = (len(image), 0x10000)
        mu.hook_add(UC_HOOK_MEM_WRITE, self.on_chip, begin=0x800000, end=0x80FFFF)
        mu.hook_add(UC_HOOK_MEM_READ, self.on_chip_read, begin=0x800000, end=0x80FFFF)
        mu.hook_add(UC_HOOK_MEM_WRITE | UC_HOOK_MEM_READ, self.on_spare, begin=self.watch[0], end=self.watch[1] - 1)
        mu.hook_add(UC_HOOK_MEM_UNMAPPED, self.on_fault)
        self.level = 0

    def on_fault(self, mu, access, address, size, value, data):
        self.fault = (address, mu.reg_read(UC_ARM_REG_PC))
        return False

    def on_chip(self, mu, access, address, size, value, data):
        self.log.append((address - 0x800000, size, value & 0xFFFFFFFF, mu.reg_read(UC_ARM_REG_PC)))

    def on_chip_read(self, mu, access, address, size, value, data):
        r = address - 0x800000
        if r == 0x2D00:
            mu.mem_write(address, struct.pack("<I", self.level)[:size])
        elif r == 0x2808:
            mu.mem_write(address, struct.pack("<I", 0x900)[:size])

    def on_spare(self, mu, access, address, size, value, data):
        self.touched.add(address)

    def go(self, pc, count, until=0xFFFFFFFF):
        try:
            self.mu.emu_start(pc, until, count=count)
        except UcError:
            return False
        return self.fault is None

    def run(self, count):
        return self.go(self.mu.reg_read(UC_ARM_REG_PC), count)

    def tick(self):
        """One timer interrupt, if the driver lets one in."""
        mu = self.mu
        cpsr = mu.reg_read(UC_ARM_REG_CPSR)
        if cpsr & 0x40:
            return False
        pc = mu.reg_read(UC_ARM_REG_PC)
        self.level = 1
        mu.reg_write(UC_ARM_REG_CPSR, (cpsr & ~0x3F) | 0xD1)
        mu.reg_write(UC_ARM_REG_SPSR, cpsr)
        mu.reg_write(UC_ARM_REG_LR, pc + 4)
        mu.reg_write(UC_ARM_REG_PC, 0x1C)
        return True

    def u8(self, a):
        return self.mu.mem_read(a, 1)[0]

    def u32(self, a):
        return le(bytes(self.mu.mem_read(a, 4)), 0)

    def w32(self, a, v):
        self.mu.mem_write(a, struct.pack("<I", v & 0xFFFFFFFF))

    def pool(self):
        c, w, r, m = self.mu.mem_read(self.b["pool"], 4)
        return c, w, r, m, bytes(self.mu.mem_read(self.b["ring"], 64))

    def free_list(self):
        c, w, r, m, ring = self.pool()
        return [ring[(r + i) & 63] for i in range(64 - c)]

    def call(self, target, r0=0, r1=0, r2=0, r6=0, r7=0, r9=0, r10=0):
        """One of the driver's own functions, called from its main loop's place with its own registers."""
        mu = self.mu
        saved = mu.context_save()
        sp = mu.reg_read(UC_ARM_REG_SP)
        mu.reg_write(UC_ARM_REG_CPSR, (mu.reg_read(UC_ARM_REG_CPSR) & ~0xF0000000) | 0xC0)
        self.w32(sp - 4, 0x1F0000)
        mu.reg_write(UC_ARM_REG_SP, sp - 4)
        for r, v in ((UC_ARM_REG_R0, r0), (UC_ARM_REG_R1, r1), (UC_ARM_REG_R2, r2), (UC_ARM_REG_R6, r6), (UC_ARM_REG_R7, r7),
                     (UC_ARM_REG_R9, r9), (UC_ARM_REG_R10, r10),
                     (UC_ARM_REG_R12, self.b["ip"])):
            mu.reg_write(r, v)
        ok = self.go(target, 200000, 0x1F0000)
        out = (ok and mu.reg_read(UC_ARM_REG_PC) == 0x1F0000, mu.reg_read(UC_ARM_REG_R0), mu.reg_read(UC_ARM_REG_R6),
               bool(mu.reg_read(UC_ARM_REG_CPSR) & 0x40000000))
        mu.context_restore(saved)
        return out


def start(image, build, way=None, rng=None):
    """From the reset vector to INIT. With way 'store' the word is written at the very instruction that follows it."""
    m = Model(image, build)
    m.w32(0x5C, 0)
    ran = 0
    m.go(0, 1)
    while m.u32(0x5C) != INIT:                                      # coarse steps first, then one instruction at a time
        saved, memory = m.mu.context_save(), bytes(m.mu.mem_read(0, 0x200000))
        if not m.run(2000):
            sys.exit("the start-up stopped: %s" % (m.fault,))
        ran += 2000
        if m.u32(0x5C) == INIT:
            m.mu.context_restore(saved)
            m.mu.mem_write(0, memory)
            ran -= 2000
            while m.u32(0x5C) != INIT:
                m.run(1)
                ran += 1
            break
        if ran > 8000000:
            sys.exit("the start-up did not end")
    m.ran = ran
    if way == "store":
        if rng:                                                     # the game's store comes some time after it, not at once
            m.run(rng.randrange(1, 5000))
        m.w32(build["pool"], 0x4B003E02)
    m.run(5000)
    if way == "lock" and not reserve(m):
        sys.exit("the lock way failed")
    return m


def reserve(m):
    """The reader's own step: the main loop held by the driver's lock byte, the list's last two taken, the lock let go."""
    b = m.b
    m.mu.mem_write(b["lock"], b"\x01")
    for steps in range(1, 2000):
        m.run(16)
        if m.u8(b["lock"] + 1) == 0xFF:
            break
    else:
        return None
    c, w, r, mark, ring = m.pool()
    if mark or c > 61 or ((r - w) & 63) != (c & 63):
        m.mu.mem_write(b["lock"], b"\x00")
        return None
    ring = bytearray(ring)
    for i in (1, 2):                                                # channel 0 changes places with the one before the two
        if ring[(w - i) & 63] == 0:
            ring[(w - i) & 63], ring[(w - 3) & 63] = ring[(w - 3) & 63], 0
            m.mu.mem_write(b["ring"] + ((w - i) & 63), bytes([ring[(w - i) & 63]]))
            m.mu.mem_write(b["ring"] + ((w - 3) & 63), b"\x00")
    taken = [ring[(w - 1) & 63], ring[(w - 2) & 63]]
    m.w32(b["pool"], (c + 2) | ((w - 2) & 63) << 8 | r << 16 | 0x4B << 24)
    m.mu.mem_write(b["lock"], b"\x00")
    m.run(200)
    return taken, steps * 16


def channels(log):
    return {a >> 7 for a, s, v, pc in log if a < 0x2000}


def main():
    image = open(sys.argv[1], "rb").read()
    way = sys.argv[2] if len(sys.argv) > 2 else "store"
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    if way not in ("store", "lock"):
        sys.exit(__doc__)
    version = le(image, 0xC4) & 0xFFFF
    build = BUILDS.get(version)
    if build:
        build = dict(build, **places(image))
    print("driver %d bytes, SHA-256 %s, version word %x" % (len(image), hashlib.sha256(image).hexdigest()[:24], version))
    if not build:
        sys.exit("no addresses for this build")
    print("%s: from its header words, counters at %x, list at %x, lock byte at %x" % (build["name"], build["pool"], build["ring"], build["lock"]))
    m = start(image, build)
    print("start-up: 'INIT' at 0x5C after %d instructions; %d calls; image size word %x; id word 0x20 %08x" % (m.ran, m.calls, m.u32(0x54), m.u32(0x20)))
    h = 0x811C9DC5
    for byte in bytes(m.mu.mem_read(0x50, 12)):
        h = ((h ^ byte) * 0x01000193) & 0xFFFFFFFF
    print("the reader's 16-bit hash of 0x50..0x5B: %04x" % ((h ^ h >> 16) & 0xFFFF))
    c, w, r, mark, ring = m.pool()
    print("the list after start-up: count %d, write %d, read %d, fourth byte %d, channels %d..%d in order: %s" % (
        c, w, r, mark, ring[0], ring[63], ring == bytes(range(64))))
    print("the start-up wrote registers of %d channels; bytes %x..%x touched: %d" % (
        len(channels(m.log)), m.watch[0], m.watch[1] - 1, len([a for a in m.touched])))
    print("DSP ring register 0x2804: %x" % (m.u32(0x802804)))
    # idle: a second of ticks
    m.log.clear(); m.touched.clear()
    ticks = 0
    for _ in range(2000):
        ticks += m.tick()
        if not m.run(3000):
            sys.exit("fault while idle: %s" % (m.fault,))
    print("idle, %d timer interrupts: count at 0xB238 %d; channel registers written: %s; spare bytes touched: %d" % (
        ticks, m.u32(build["ip"] + 0x38), sorted(channels(m.log)), len(m.touched)))
    rng = random.Random(seed)
    if way == "store":
        for n in range(20):                                         # at the first instruction after INIT, and 20 times later
            m = start(image, build, way, None if n == 0 else rng)
            c, w, r, mark, ring = m.pool()
            if (c, w, r, mark) != (2, 62, 0, 0x4B) or m.free_list() != list(range(62)):
                sys.exit("the store did not hold: %s" % ((c, w, r, mark),))
        kept = {62, 63}
        print("reserved by one store at INIT, and at 19 later moments: count 2, 62 channels left in the list, 0..61")
    else:
        got = reserve(m)
        print("reserved: channels %s, the main loop held within %d instructions" % got)
        kept = set(got[0])
    # 1. allocations and releases through the driver's own functions: half as sequenced notes (its limit of 32), half as
    #    sound effects (no limit: the list runs dry and a playing one is taken over)
    m.log.clear()
    live, most, taken_over, refused, seen = set(), 0, 0, 0, set()
    for n in range(60000):
        full = n // 5000 % 2                                        # in turn: lists that run dry, and lists that do not
        if rng.random() < (0.80 if full else 0.53) or not live:
            if rng.random() < 0.3:
                ok, r0, r6, none = m.call(build["voice"], 0x80, rng.randrange(256), rng.randrange(256))
            else:
                ok, r0, r6, none = m.call(build["alloc"], 0, 0x80)
                if ok and not none:
                    c = r6 & 0xFF
                    ok, *_ = m.call(build["link"], r6=c, r7=build["lists"][0])
                    m.mu.mem_write(build["records"] + 0x40 * c, b"\x80")
            if not ok:
                sys.exit("the allocation did not return: %s" % (m.fault,))
            c = r6 & 0xFF
            if none:
                refused += 1
            else:
                if c > 63 or c in kept:
                    sys.exit("step %d: channel %d handed out" % (n, c))
                taken_over += c in live
                live.add(c)
                seen.add(c)
            most = max(most, len(live))
        else:
            c = rng.choice(sorted(live))
            live.discard(c)
            ok, *_ = m.call(build["free"], r9=c, r10=build["records"] + 0x40 * c)
            if not ok:
                sys.exit("the release did not return: %s" % (m.fault,))
        now = {c for c in range(64) if m.u8(build["records"] + 0x40 * c) & 0x80}
        if now != live:
            sys.exit("step %d: the driver's records %s, the model's %s" % (n, sorted(now - live), sorted(live - now)))
        if set(m.free_list()) & kept or len(m.free_list()) + len(live) != 62:
            sys.exit("step %d: the list holds %s" % (n, m.free_list()))
    print("60,000 random allocations and releases by the driver's own code: at most %d voices at once, %d channels used, a playing "
          "one taken over %d times, %d refused; the two reserved never in the list, a record or a register write: %s" % (
              most, len(seen), taken_over, refused, not (channels(m.log) & kept)))
    for c in sorted(live):
        m.call(build["free"], r9=c, r10=build["records"] + 0x40 * c)
    print("all released: count %d, the reader's byte %02x, %d channels in the list" % (m.u8(build["pool"]), m.u8(build["pool"] + 3), len(m.free_list())))
    # 2. every command code, with random operands, through the driver's own command ring and main loop. Operands no game
    #    sends stop the driver itself (its tables are indexed unchecked): the model then starts afresh.
    stopped, hit, count = {}, 0, 12800
    m = start(image, build, way)
    spare = 0
    for n in range(count):
        code = 0x80 + n % 0x80
        m.log.clear(); m.touched.clear()
        write = m.u32(0x44) & 0xFF
        m.w32(0x400 + write, code | rng.randrange(1 << 24) << 8)
        ok = True
        for _ in range(3):
            m.tick()
            ok = ok and m.run(2500)
        ok = ok and (m.u32(0x44) == (write + 4) & 0xFF or m.run(200000))
        pc = m.mu.reg_read(UC_ARM_REG_PC)
        write = m.u32(0x44) & 0xFF
        if ok and 0x500 <= pc < 0xB000:                             # it still answers: a word of no command is read
            m.w32(0x400 + write, 0xFE)
            ok = m.run(20000) and m.u32(0x44) == (write + 4) & 0xFF
        else:
            ok = False
        if not ok:
            stopped[code] = stopped.get(code, 0) + 1
            m = start(image, build, way)
            continue
        hit += bool(channels(m.log) & kept)
        spare += len(m.touched)
        c, w, r, mark, ring = m.pool()
        if mark != 0x4B or set(m.free_list()) & kept or c < 2:
            sys.exit("code %02x: the list is no longer reserved (count %d, byte %02x)" % (code, c, mark))
    print("%s random commands of codes 80..FF: %d stopped the driver itself (codes %s); in the others the reserved channels were "
          "written %d times and stayed out of the list; spare bytes touched: %d" % (
              format(count, ","), sum(stopped.values()), " ".join("%02x" % k for k in sorted(stopped)), hit, spare))
    # 3. the library's CD level command, both words of it, at every level
    m = start(image, build, way)
    seen = []
    for level in range(16):
        for side in (0, 1):
            m.log.clear()
            m.w32(0x400 + (m.u32(0x44) & 0xFF), 0xA3 | side << 8 | level << 16)
            m.run(20000)
            seen += [(side, level, a, v) for a, size, v, pc in m.log]
    good = all(a == 0x2041 + 4 * side and v & 0xFF == level for side, level, a, v in seen) and len(seen) == 32
    print("command A3 (the CD's level), 16 levels a side: register 0x2040 takes the first word's level in bits 8-11 and 0x2044 "
          "the second's, one write each: %s" % good)


if __name__ == "__main__":
    main()
