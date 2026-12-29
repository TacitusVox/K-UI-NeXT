# SPDX-License-Identifier: GPL-3.0-only
"""allocator_run.py SDO.BIN (second reader): the game's own memory allocator, run on the host by tests/sh4_mini.py. It
gets the requests the program makes at boot, in the program's order (outputs/startup-blocks.txt), once without and once
with the reader's block, then pictures of the sizes the page talks about. Prints addresses and sizes only."""
import os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tests'))
import sh4_mini
data = open(sys.argv[1], 'rb').read()
INIT, ALLOCATE, RELEASE = 0x8C010080, 0x8C010150, 0x8C01021C
POOL, SIZE = 0x8C30A1A0, 13590112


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


for reader in (False, True):
    g = Game(); print('beside the reader' if reader else 'alone')
    if reader:  # as the reader takes it: at the bottom of the pool, by way of a filler that it gives back
        filler = g.allocate(0xCAEE20); g.allocate(0x47000, "the reader's block"); g.release(filler)
    small = [g.allocate(n) for n in (16, 16, 4, 4, 8, 8, 4, 8, 16, 16)]
    g.release(g.allocate(8)); small += [g.allocate(8), g.allocate(8)]
    print('  %d small blocks, the lowest at %08X' % (len(small), min(small)))
    for n in (8668, 12, 131072): g.allocate(n, 'a block made at boot')
    for n in (0x66800, 0x800000, 0x100000): g.allocate(n, 'a channel, kept from boot on')
    g.allocate(3077120, 'the picture work area, mode 1'); g.largest('after that')
    g.allocate(32, 'the sound start: a table'); g.allocate(15360, 'the sound start: a block')
    g.release(g.allocate(33288, 'the sound driver file, given back')); g.largest('after that')
    for w, h in ((256, 256), (512, 256), (512, 512)):
        p = g.allocate(w * h * 2, 'a plain %d x %d picture' % (w, h))
        if p: g.release(p)
    p = g.allocate(67584, 'a compressed picture, 512 wide')
    if p: g.release(p)
