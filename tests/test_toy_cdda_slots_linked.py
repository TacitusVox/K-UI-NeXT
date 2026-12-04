#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 100 (slots 62 and 63 reserved in Toy Commander's own table) as linked,
against the owner's own programs.

usage: test_toy_cdda_slots_linked.py native-worker.elf [PAL-1GUTH.BIN [US-1GUTH.BIN]]

Runs slots() of src/loader/toy_cdda_output.c as linked into the worker, with
the small interpreter of tests/sh4_mini.py, the program's file mapped where
the game runs it (0x8c010000, its tables' memory behind it zero as at its
start) and the worker's record of the program's verified SHA-256 set to the
file's own. It holds every store into the game's memory to the rule
(docs/cdda-toy-commander-port-study.md):

- the program's own digest: slots 62 and 63 get their owner word -1 and
  their flag byte 0xFF, four stores, and a second call stores nothing;
- a slot whose wanted entry has a number is left alone;
- the other program's digest over this program's code, or any other digest:
  no store at all.

Without a program file only the last case runs (a zero digest). The
programs are the owner's: they are read in place and nothing of them is
printed or kept. It checks the code as linked. It does not check the
Dreamcast.
"""
import hashlib
import struct
import sys

from sh4_mini import Machine

GAME = 0x8C010000
GAME_END = 0x8C100000
FLAGS, WANTED, OWNERS = 0x8C0D9068, 0x8C0D99A8, 0x8C0DA2B4
KNOWN = {'cb9bdedd499c43d288a35fbd5d272e4ac05ff7d535172595d4eff47799d8f59b': 'PAL V1.021',
         'ee68a326da964fec5892b7226311f2293fd3a0bbf5bac496ec82991964d49bbd': 'US V1.022'}


class Worker(Machine):
    def __init__(self, elf):
        super().__init__()
        self.load_elf(elf)
        self.sym = Machine.symbols(elf)
        self.game_stores = []

    def write(self, address, value, width):
        p = Machine.physical(address)
        if Machine.physical(GAME) <= p < Machine.physical(GAME_END):
            self.game_stores.append((address & 0xFFFFFFFF, value & ((1 << 8 * width) - 1), width))
        return super().write(address, value, width)


def machine(elf, image, digest):
    m = Worker(elf)
    sym = m.sym
    stack_lo, stack_hi = sym['__vmu_native_worker_stack_bottom'], sym['__vmu_native_worker_stack_top']
    if not any(base <= m.physical(stack_lo) < base + len(store) for base, store in m.regions):
        m.map(stack_lo, bytes(stack_hi - stack_lo))
    lowest = min(base for base, _ in m.regions)
    assert lowest >= Machine.physical(GAME_END), 'the worker lies inside the memory mapped for the game'
    m.map(GAME, image + bytes(GAME_END - GAME - len(image)))
    # Where the worker keeps the digest: each word of its config names itself, and the accessor says which it reads.
    config = sym['_config']
    for i in range(0, 0x940, 4):
        Machine.write(m, config + i, i, 4)
    at = m.call(sym['_kui_vmu_native_passive_image_word'], stack=stack_hi - 64) & 0xFFFFFFFF
    assert at < 0x940 and not at & 3, 'the digest is not where the accessor was expected to read it'
    for i in range(0, 0x940, 4):
        Machine.write(m, config + i, 0, 4)
    for i in range(32):
        Machine.write(m, config + at + i, digest[i], 1)
    m.game_stores = []
    return m, stack_hi - 64


def run(m, stack):
    m.game_stores = []
    m.call(m.sym['_slots'], stack=stack)
    return list(m.game_stores)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    elf = sys.argv[1]
    m, stack = machine(elf, b'', bytes(32))
    assert run(m, stack) == [], 'a store into the game\'s memory for a program with another digest'
    print('PASS no program of Toy Commander\'s (a zero digest): no store into the game\'s memory')
    want = [(OWNERS + 4 * 62, 0xFFFFFFFF, 4), (FLAGS + 62, 0xFF, 1), (OWNERS + 4 * 63, 0xFFFFFFFF, 4), (FLAGS + 63, 0xFF, 1)]
    images = {}
    for path in sys.argv[2:]:
        image = open(path, 'rb').read()
        digest = hashlib.sha256(image).digest()
        name = KNOWN.get(digest.hex())
        assert name, 'not one of the two programs the rule knows: %s' % path
        images[name] = (image, digest)
        m, stack = machine(elf, image, digest)
        assert run(m, stack) == want, '%s: the stores are not the rule\'s four' % name
        assert run(m, stack) == [], '%s: a store to slots already reserved' % name
        # The game takes slot 62 (a numbered wanted entry, its own flag and owner) and lets 63 go: only 63 is reserved.
        m, stack = machine(elf, image, digest)
        Machine.write(m, WANTED + 36 * 62, 7, 4)
        Machine.write(m, FLAGS + 62, 0xFF, 1)
        Machine.write(m, OWNERS + 4 * 62, 0x1E3E, 4)
        assert run(m, stack) == want[2:], '%s: a slot the game holds was stored to, or the free one was not reserved' % name
        # Its commit lets 62 go (entry cleared, flag 0): reserved at the next call.
        Machine.write(m, WANTED + 36 * 62, 0, 4)
        Machine.write(m, FLAGS + 62, 0, 1)
        assert run(m, stack) == want[:2], '%s: a slot the game let go was not reserved' % name
        print('PASS %s as the owner supplied it: owner -1 and flag 0xFF for slots 62 and 63, four stores and no more; '
              'a slot the game holds left until it lets go' % name)
    if len(images) == 2:
        (a, da), (b, db) = images.values()
        for image, digest in ((a, db), (b, da)):
            m, stack = machine(elf, image, digest)
            assert run(m, stack) == [], 'a store for one program\'s digest over the other program\'s code'
        print('PASS each program\'s digest over the other\'s code: the allocator\'s words are not there, no store')
    print('linked code against %d original program(s); not a Dreamcast' % len(images))


if __name__ == '__main__':
    main()
