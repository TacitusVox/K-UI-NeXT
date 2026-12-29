# SPDX-License-Identifier: GPL-3.0-only
"""allocator_run.py SDO.BIN: the European program's own memory allocator, run on the host by tests/sh4_mini.py, beside
the reader's block. It gets the requests the program makes at boot in the program's order, as the US study's script of
this name does (../cdda-speed-devils-online-study), with the race block as the disc has it and as the reader makes it.
Then the small blocks the study counted for menus and for a race, and the disc's one plain 512 x 256 picture. Prints addresses and sizes only."""
import os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tests'))
import sh4_mini
data = open(sys.argv[1], 'rb').read()
INIT, ALLOCATE, RELEASE = 0x8C010080, 0x8C010150, 0x8C01021C
POOL, SIZE = 0x8C30A320, 13589728


class Machine(sh4_mini.Machine):
    """the two status-register moves the allocator uses to hold interrupts off, which sh4_mini does not know"""
    sr = 0x700000F0

    def _execute(self, op, in_slot):
        if op & 0xF0FF == 0x0002: self.r[op >> 8 & 15] = self.sr | self.t
        elif op & 0xF0FF == 0x400E: v = self.r[op >> 8 & 15]; self.sr, self.t = v & ~1, v & 1
        else: return sh4_mini.Machine._execute(self, op, in_slot)
        if not in_slot: self.pc = self.pc + 2 & 0xFFFFFFFF


class Game:
    def __init__(self):
        ram = bytearray(0x1000000); ram[0x10000:0x10000 + len(data)] = data
        self.m = Machine(); self.m.map(0x8C000000, ram); self.call(INIT, POOL, SIZE)

    def call(self, f, *a): return self.m.call(f, *a, stack=0x8C00F000, limit=400_000_000)

    def allocate(self, n, name=''):
        p = self.call(ALLOCATE, n) & 0xFFFFFFFF
        if name: print('  %-38s %8d  %s' % (name, n, '%08X..%08X' % (p, p + n) if p else 'NO ROOM'))
        return p

    def release(self, p): self.call(RELEASE, p)

    def largest(self, what):
        low, high = 0, SIZE
        while high - low > 4:
            n = (low + high) // 2; p = self.allocate(n)
            if p: self.release(p); low = n
            else: high = n
        print('  the biggest block left %s: about %d' % (what, low))


def start(race_block):
    g = Game()
    def take(n): p = g.allocate(n); assert p, n; return p
    # as the reader takes its block: at the pool's bottom, under a filler of the rest that it gives back
    filler = take(SIZE - 0x47000 - 64); lease = take(0x47000); g.release(filler); assert lease == POOL + 32
    for n in (16, 16, 4, 4, 8, 8, 4, 8, 16, 16): take(n)
    g.release(take(8)); take(8); take(8)
    for n in (8668, 12, 131072): take(n)
    for n in (0x66800, race_block, 0x100000): take(n)
    take(3077120)  # the picture work area, mode 1
    take(32); take(15360); g.release(take(33288))  # the sound start
    return g


for block in (0x800000, 0x7E0000):
    for what, small in (('menus', 33500), ('a race', 50048)):
        g = start(block); print('race block %d bytes, %s: %d bytes of small blocks' % (block, what, small))
        for _ in range(small // 1564): assert g.allocate(1500)  # 1,564 with the pool's own 64
        g.largest('then')
        p = g.allocate(512 * 256 * 2, 'the plain 512 x 256 picture')
        print('  left over with it in: ', end='') if p else print('  short by: ', end='')
        low, high = 0, SIZE
        while high - low > 4:
            n = (low + high) // 2; q = g.allocate(n)
            if q: g.release(q); low = n
            else: high = n
        print(low if p else 262144 - low)
