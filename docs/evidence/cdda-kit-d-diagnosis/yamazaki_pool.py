#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gakkyuu-ou Yamazaki (J, HDR-0050 V1.005): its SDK pool and the four
requests it makes of it at start-up, with and without a reader's lease.

Usage: python3 -I yamazaki_pool.py <1ST_READ.BIN>

Reads the owner's program in place and prints only digests, addresses and
values (literal words, mov.w constants and the immediates of a few
instructions). No program bytes are written anywhere.

The allocator is the Katana 32-byte tail allocator (TAIL32,
docs/lease-starves-pool.md): a request of n bytes takes ceil(n/32)+1
units of 32 bytes from the end of a free block, and returns 0 when no
block is large enough. The lease is placed the way the CD music reader's
stage places it at the pool's initializer return (a placeholder for the
rest of the pool, the lease, then the placeholder released), so the lease
is the pool's lowest block.
"""
import hashlib
import struct
import sys
import zlib

BASE = 0x8C010000
UNIT = 32
POOL_TOP = 0x8D000000


def word(b, a):
    return struct.unpack_from('<I', b, a - BASE)[0]


def half(b, a):
    return struct.unpack_from('<H', b, a - BASE)[0]


def imm8(b, a):
    """The immediate of mov #imm,Rn (0xEnii) at a, sign-extended."""
    op = half(b, a)
    assert op >> 12 == 0xE, hex(op)
    v = op & 0xFF
    return v - 256 if v & 0x80 else v


def bsr(b, a):
    """The target of bsr at a."""
    op = half(b, a)
    assert op >> 12 == 0xB, hex(op)
    d = op & 0xFFF
    d = d - 0x1000 if d & 0x800 else d
    return a + 4 + 2 * d


def naming(b, value):
    """Every 4-byte aligned literal word equal to value."""
    return [BASE + i for i in range(0, len(b) - 3, 4) if struct.unpack_from('<I', b, i)[0] == value]


def units(n):
    return -(-n // UNIT) + 1


def tail_alloc(free, n):
    """free: [header, units] of the one free block. Returns the address or 0."""
    u = units(n)
    if free[1] < u:
        return 0
    free[1] -= u
    return free[0] + free[1] * UNIT + UNIT


def show(addrs):
    return ' '.join('%08X' % a for a in addrs) if addrs else 'none'


def main():
    b = open(sys.argv[1], 'rb').read()
    print('1ST_READ.BIN %d bytes crc32 %08X sha256 %s' % (len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
    print('program image %08X..%08X' % (BASE, BASE + len(b)))

    print('\n== The pool (initializer call inside 8C013724, called once)')
    for a in (0x8C011D08,):
        print('literal %08X = %08X (the system set-up routine)' % (a, word(b, a)))
    print('words naming 8C013724:', show(naming(b, 0x8C013724)))
    end_word = word(b, 0x8C013838)
    end = word(b, end_word)
    print('literal 8C013838 = %08X; its word = %08X (image end, with BSS)' % (end_word, end))
    for a in (0x8C013834, 0x8C01383C, 0x8C013840, 0x8C013830, 0x8C013844):
        print('literal %08X = %08X' % (a, word(b, a)))
    pool = (((end & 0xE0000000) | 0x0D000000) + word(b, 0x8C013840)) & 0xFFFFFFFF
    size = word(b, 0x8C013830)
    print('pool %08X..%08X, %d bytes, %d units; initializer returns to 8C013760' %
          (pool, pool + size, size, size // UNIT))
    print('gap between image end and pool %08X..%08X, %d bytes' % (end, pool, pool - end))
    print('words naming the image-end word 8C0D7174: %d' % len(naming(b, 0x8C0D7174)))
    print('load-area sizing at 8C010684: literal 8C0106DC = %08X, mov.w 8C0106AC = %04X (-%d)' %
          (word(b, 0x8C0106DC), half(b, 0x8C0106AC), 0x10000 - half(b, 0x8C0106AC)))

    print('\n== The allocator')
    print('literal 8C06DB90 = %08X (default table); literal 8C06DB8C = %08X (table pointer)' %
          (word(b, 0x8C06DB90), word(b, 0x8C06DB8C)))
    t = word(b, 0x8C06DB90)
    print('table %08X = %s' % (t, ' '.join('%08X' % word(b, t + 4 * i) for i in range(4))))
    for name, v in (('allocate stub', 0x8C06DB1E), ('second allocate stub', 0x8C06DB28),
                    ('release stub', 0x8C06DBEC), ('second release stub', 0x8C06DBF6),
                    ('table[2] stubs', 0x8C06DDC6), ('table[2] stub', 0x8C06DDE0),
                    ('table[3] stubs', 0x8C06DC9A), ('table[3] stub', 0x8C06DCA4),
                    ('allocate body', 0x8C06DB32), ('release body', 0x8C06DC00)):
        print('words naming %08X (%s): %s' % (v, name, show(naming(b, v))))

    print('\n== Request 1: the vertex buffer (8C07128E, called once from 8C011C94)')
    print('words naming 8C07128E:', show(naming(b, 0x8C07128E)))
    op, tp = word(b, 0x8C011D1C), word(b, 0x8C011D18)
    small = imm8(b, 0x8C011C8E)
    print('literal 8C011D1C = %08X (first), literal 8C011D18 = %08X (third), mov #%d at 8C011C8E (the other three)' %
          (op, tp, small))
    extra = half(b, 0x8C0713D6)
    total = (op + tp + 3 * small) * 4 + extra
    print('size = (sum of the five) * 4 + mov.w 8C0713D6 (%04X) = %d (%08X); allocate stub named at %s' %
          (extra, total, total, show([a for a in naming(b, 0x8C06DB1E) if a == 0x8C071404])))
    print('the block is kept with bit 20000000 set (literal 8C071408 = %08X) at @(36, literal 8C071308 = %08X)' %
          (word(b, 0x8C071408), word(b, 0x8C071308)))

    print('\n== Requests 2 to 4 (8C012118, called once from 8C010AA6)')
    print('words naming 8C012118:', show(naming(b, 0x8C012118)), '; words naming 8C010A8A:', show(naming(b, 0x8C010A8A)))
    print('bsr at 8C01211C -> %08X (the routine above; the pool is set up inside it)' % bsr(b, 0x8C01211C))
    r2, r3, r4 = half(b, 0x8C012172), word(b, 0x8C012180), half(b, 0x8C012174)
    print('mov.w 8C012172 = %04X; literal 8C012180 = %08X; mov.w 8C012174 = %04X' % (r2, r3, r4))
    print('results kept at literal 8C01217C = %08X, 8C012184 = %08X, 8C012194 = %08X' %
          (word(b, 0x8C01217C), word(b, 0x8C012184), word(b, 0x8C012194)))
    print('then: literal 8C012188 = %08X (with the first block), literal 8C012190 = %08X with the second block '
          'and literal 8C01218C = %08X' % (word(b, 0x8C012188), word(b, 0x8C012190), word(b, 0x8C01218C)))

    print('\n== Where the second block goes (8C074774)')
    print('literal 8C0747F0 = %08X (base kept), literal 8C0747F4 = %08X (count kept)' %
          (word(b, 0x8C0747F0), word(b, 0x8C0747F4)))
    users = naming(b, 0x8C2B4E8C)
    print('words naming %08X: %d, %08X..%08X' % (0x8C2B4E8C, len(users), users[0], users[-1]))
    # Instructions mov.l @(disp,PC),Rn whose literal slot is one of those words.
    slots = set(users)
    loads = [BASE + i for i in range(0, len(b) - 1, 2)
             if struct.unpack_from('<H', b, i)[0] >> 12 == 0xD and
             ((BASE + i) & ~3) + 4 + (struct.unpack_from('<H', b, i)[0] & 0xFF) * 4 in slots]
    print('mov.l loads of those words: %d, %08X..%08X' % (len(loads), loads[0], loads[-1]))
    print('count * 64 = %08X (the block asked for: %08X)' % (word(b, 0x8C01218C) * 64, r3))

    print('\n== Fixed addresses into the gap or the pool bottom')
    words = [(BASE + i, struct.unpack_from('<I', b, i)[0]) for i in range(0, len(b) - 3, 4)]
    # Literal slots that some mov.l @(disp,PC),Rn in the program loads.
    loaded = set()
    for i in range(0, len(b) - 1, 2):
        op = struct.unpack_from('<H', b, i)[0]
        if op >> 12 == 0xD:
            loaded.add(((BASE + i) & ~3) + 4 + (op & 0xFF) * 4)
    for lo, hi, what in ((end, pool, 'gap'), (pool, pool + 0x47000 + 64, 'lease and its headers')):
        n, aligned = {}, []
        for form, top in (('P1', 0x80000000), ('P2', 0xA0000000), ('P0', 0x00000000)):
            hits = [(a, w) for a, w in words if w & 0xE0000000 == top and lo <= ((w & 0x1FFFFFFF) | 0x80000000) < hi]
            n[form] = len(hits)
            aligned += [(a, w) for a, w in hits if not w & 3]
        used = [(a, w) for a, w in aligned if a in loaded]
        print('words into the %s %08X..%08X: P1 %d, P2 %d, P0 %d; 4-byte aligned %d; of those loaded by a mov.l: %s' %
              (what, lo, hi, n['P1'], n['P2'], n['P0'], len(aligned),
               ' '.join('%08X->%08X' % x for x in used) if used else 'none'))
    print('(the image-end word itself is read through literal 8C0D7174 by %d mov.l loads)' %
          len([a for a in naming(b, 0x8C0D7174) if a in loaded]))

    print('\n== The four requests in order')
    asks = [total, r2, r3, r4]
    print('units: ' + ', '.join('%d -> %d' % (n, units(n)) for n in asks) + '; sum %d of %d' %
          (sum(units(n) for n in asks), size // UNIT))
    spare = size // UNIT - sum(units(n) for n in asks)
    print('spare after the four without a lease: %d units (%d bytes in the free block)' % (spare, spare * UNIT))
    print('largest lease that leaves room for all four: %d bytes' % ((spare - 1) * UNIT))
    for lease in (0, 0x37000, 0x47000):
        free = [pool, size // UNIT]
        if lease:
            free = [pool + units(lease) * UNIT, size // UNIT - units(lease)]
            print('lease %05X: %08X..%08X (header at %08X), %d units' %
                  (lease, pool + UNIT, pool + UNIT + lease, pool, units(lease)))
        else:
            print('no lease')
        for n in asks:
            got = tail_alloc(free, n)
            print('  ask %08X -> %08X' % (n, got))
        print('  free left %d bytes; short by %d bytes' % (free[1] * UNIT, max(0, sum(units(n) for n in asks) -
                                                                              (size // UNIT - (units(lease) if lease else 0))) * UNIT))

    print('\n== Kit D and the standard reader inside this lease (lease at %08X)' % (pool + UNIT))
    lease = pool + UNIT
    for label, span, mapb in (('standard 78b9fec622e6 / E1b', 0x11000, 2172), ('kit D 1926a68fb9b8', 0x10D00, 2940)):
        print('%s: worker %08X..%08X (stack %08X..%08X), map %08X..%08X, shared %08X..%08X' %
              (label, lease, lease + span, lease + span - 0x7C0, lease + span, lease + span, lease + span + mapb,
               lease + 0x11880, lease + 0x11880 + 0x760))
    print('both: auxiliary front page %08X, auxiliary %08X, its stack %08X..%08X, data %08X..%08X' %
          (lease + 0x12000, lease + 0x13000, lease + 0x19900, lease + 0x1A000, lease + 0x1A000, lease + 0x47000))

    print('\n== Literals a memory-fit edit would touch (fix options Y2 and Y2b)')

    def loads_of(slot):
        return [BASE + i for i in range(0, len(b) - 1, 2)
                if struct.unpack_from('<H', b, i)[0] >> 12 == 0xD and
                ((BASE + i) & ~3) + 4 + (struct.unpack_from('<H', b, i)[0] & 0xFF) * 4 == slot]

    for slot, what in ((0x8C012180, 'request 3'), (0x8C01218C, 'the count passed to 8C074774'),
                       (0x8C013830, 'the pool size'), (0x8C013840, 'minus the pool size'),
                       (0x8C0106DC, 'minus the pool size, for the load area')):
        print('literal %08X = %08X (%s): loaded at %s' % (slot, word(b, slot), what, show(loads_of(slot))))
    for value in (word(b, 0x8C012180), word(b, 0x8C01218C)):
        print('aligned words equal to %08X: %d (common constants; the edit touches only the slot above)' %
              (value, len(naming(b, value))))
    for value in (size, (-size) & 0xFFFFFFFF):
        print('aligned words equal to %08X: %s' % (value, '; '.join(
            '%08X loaded at %s' % (slot, show(loads_of(slot))) for slot in naming(b, value))))
    print('the pool start kept by 8C010A8A: literal 8C010B04 = %08X; words naming it: %s' %
          (word(b, 0x8C010B04), show(naming(b, word(b, 0x8C010B04)))))


if __name__ == '__main__':
    main()
