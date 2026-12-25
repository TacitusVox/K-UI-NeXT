# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes Space Race (EU) SPACERACE.BIN: what the game does right after
# its SDK pool is set up, and whether that request fits beside the CD music
# reader's lease. Reads the program in place; prints addresses, values,
# counts and short mnemonics only.
#
#   python3 -I lt_first_request.py <folder holding SPACERACE.BIN>
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sh4lite  # noqa: E402

SHA = '9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10'
LEASE = 0x47000 + 64          # the CD music reader's lease with its headers
UNIT = 32                     # syMalloc 2.01 counts 32-byte units


def main():
    path = os.path.join(sys.argv[1], 'SPACERACE.BIN')
    img = sh4lite.Image(path)
    print('== identity')
    print('SPACERACE.BIN bytes %d CRC-32 %08X SHA-256 %s' % (img.size, img.crc32, img.sha256))
    if img.sha256 != SHA:
        sys.exit('not the program this diagnosis read')

    print('\n== main 8C02F4C4: calls in order')
    for pc, kind, t in sh4lite.calls(img, 0x8C02F4C4, 0x8C02F58E):
        print('  %08x %s %s' % (pc, kind, '%08x' % t if t is not None else '?'))

    print('\n== start-up 8C078E78 (main\'s second call): calls in order')
    for pc, kind, t in sh4lite.calls(img, 0x8C078E78, 0x8C078EA4):
        print('  %08x %s %08x' % (pc, kind, t))
    print('  (8C078C9C is the pool set-up; 8C078DCC, the next call, reads the cable'
          ' and sets the display [inference from its calls])')

    print('\n== pool set-up 8C078C9C: the SDK initializer call and what follows')
    for line in sh4lite.listing(img, 0x8C078CB6, 0x8C078D18):
        print(line)
    end = img.h32(img.h32(0x8C078D28))
    begin = ((end | 0x80000000) & ~31) + 32
    size = ((end & 0xE0000000) | 0x0D000000) - begin
    print('  BSS end word %08x -> pool begin %08x, bytes %#x (%d)' % (end, begin, size, size))
    print('  the initializer 8C09F100 is called at 8C078CD0; the stage takes control'
          ' at its return (COLD 20) and takes its lease before 8C078CD4 runs [code]')

    print('\n== 8C0788E0, called at 8C078D0E: the game\'s first request')
    for line in sh4lite.listing(img, 0x8C0788E0, 0x8C07894E):
        print(line)
    lit = img.h32(0x8C078954)
    delta = lit - (1 << 32) if lit & 0x80000000 else lit
    req = size + delta
    print('  literal 8C078954 = %08x (%d); words equal to it in the image: %s' % (
        lit, delta, ' '.join('%08x' % a for a in img.words_equal(lit))))
    print('  request = pool bytes %+d = %#x (%d)' % (delta, req, req))
    table = 0x8C15C9C4
    print('  8C09F1D0 jumps through the table cell 8C218CC0; the initializer sets it'
          ' to %08x: allocate %08x, release %08x' % (table, img.h32(table), img.h32(table + 4)))
    print('  the returned address goes to 8C0CD0BC as the game\'s own heap base with'
          ' no zero check (8C0788F2..8C0788F8)')
    for word, role in ((0x8C225538, 'the pool size word'), (0x8C21FDF0, 'the heap base word'),
                       (0x8C21FDF8, 'the heap size word'), (0x8C0788E0, 'the request routine')):
        hits = img.words_equal(word)
        print('  words naming %s %08x: %d (%s)' % (role, word, len(hits), ' '.join('%08x' % a for a in hits)))

    print('\n== allocate 8C09F1E4: units and the zero return')
    for line in sh4lite.listing(img, 0x8C09F1FE, 0x8C09F218):
        print(line)
    for line in sh4lite.listing(img, 0x8C09F272, 0x8C09F290):
        print(line)

    print('\n== the game\'s own heap 8C0CD0BC: the base it is given is stored at 8C21FDF0')
    for line in sh4lite.listing(img, 0x8C0CD0BC, 0x8C0CD0CE):
        print(line)

    print('\n== after the heap: self-test 8C078898 and its failure path 8C078E4C')
    for pc, kind, t in sh4lite.calls(img, 0x8C078898, 0x8C0788D2):
        print('  %08x %s %08x' % (pc, kind, t))
    flag = 0x8C17F830
    print('  flag byte %08x = %d; words naming it: %s' % (
        flag, img.u8(flag), ' '.join('%08x' % a for a in img.words_equal(flag))))
    for line in sh4lite.listing(img, 0x8C078E4C, 0x8C078E6C):
        print(line)
    print('  8C1B5C3C is exit entry 1 of family 19 (the reader hooks it) [record]')
    print('\n== the out-of-memory routine 8C078790 (called by the game\'s allocate wrapper 8C078808)')
    for line in sh4lite.listing(img, 0x8C0787AA, 0x8C0787BC):
        print(line)

    print('\n== arithmetic [count]')
    pool_units = size // UNIT
    need = ((req + 31) >> 5) + 1
    lease_units = (LEASE + UNIT - 1) // UNIT
    print('pool units %d (%d bytes)' % (pool_units, pool_units * UNIT))
    print('request needs %d units (%d bytes)' % (need, need * UNIT))
    print('without a lease: %d units spare (%d bytes)' % (pool_units - need, (pool_units - need) * UNIT))
    left = pool_units - lease_units
    print('with the lease (%d bytes, %d units): %d units free; short by %d units (%d bytes)' % (
        LEASE, lease_units, left, need - left, (need - left) * UNIT))
    print('largest lease with headers that this request leaves room for: %d bytes' % (
        (pool_units - need) * UNIT))
    off = 0x8C078954 - img.base
    for name, new_lit in (('exact cut (the lease with its headers)', (lit - LEASE) & 0xFFFFFFFF),
                          ('one halfword (high half ffff to fffa)', (lit & 0xFFFF) | 0xFFFA0000)):
        new_req = size + (new_lit - (1 << 32))
        new_need = ((new_req + 31) >> 5) + 1
        print('edit, %s: literal %08x -> %08x; halfwords at file offsets %#x: %04x -> %04x,'
              ' %#x: %04x -> %04x' % (name, lit, new_lit, off, lit & 0xFFFF, new_lit & 0xFFFF,
                                      off + 2, lit >> 16, new_lit >> 16))
        print('  request %#x (%d) needs %d units; beside the lease %d units spare (%d bytes);'
              ' the game\'s own heap is %d bytes (%.1f%%) smaller' % (
                  new_req, new_req, new_need, left - new_need, (left - new_need) * UNIT,
                  req - new_req, 100.0 * (req - new_req) / req))


if __name__ == '__main__':
    main()
