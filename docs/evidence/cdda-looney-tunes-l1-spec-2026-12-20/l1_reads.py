# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes Space Race (EU) SPACERACE.BIN, for docs/cdda-looney-tunes-l1-spec.md:
# what fix L1 edits, who else reads it, what the game does with the size it gets,
# and how far the edit lies from every address K-UI's record names. Reads the
# owner's files in place; prints addresses, values, counts and short mnemonics.
#
#   python3 -I -B l1_reads.py <folder holding IP.BIN, 1ST_READ.BIN and SPACERACE.BIN>
import hashlib
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-all-tests-diagnosis-2026-12-19'))
import sh4lite  # noqa: E402

SHA = '9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10'
LAUNCHER_SHA = 'b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7'
LITERAL = 0x8C078954
EDITS = ((0x68954, 0x8800, 0x17C0), (0x68956, 0xFFFF, 0xFFFB))
LEASE = 0x47000             # the CD music reader's lease (KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES)
UNIT = 32                   # syMalloc 2.01 counts 32-byte units, one of them the header


def units(n):
    """syMalloc 2.01's allocate (8C09F1FE..8C09F212): ((n + 31) >> 5) + 1."""
    return ((n + 31) >> 5) + 1


def pc_loads(img, target):
    out = []
    for i in range(0, img.size - 1, 2):
        op = struct.unpack_from('<H', img.d, i)[0]
        pc = img.base + i
        if op >> 12 == 0xD and ((pc + 4) & ~3) + (op & 0xFF) * 4 == target:
            out.append('mov.l %08x' % pc)
        if op >> 8 == 0xC7 and ((pc + 4) & ~3) + (op & 0xFF) * 4 == target:
            out.append('mova %08x' % pc)
    return out


def names(img, word):
    return ' '.join('%08x' % a for a in img.words_equal(word)) or '-'


def main():
    folder = sys.argv[1]
    img = sh4lite.Image(os.path.join(folder, 'SPACERACE.BIN'))
    if img.sha256 != SHA:
        sys.exit('not the program this spec read')
    ip = open(os.path.join(folder, 'IP.BIN'), 'rb').read()
    launcher = open(os.path.join(folder, '1ST_READ.BIN'), 'rb').read()

    print('== identities (the keys the change uses)')
    print('SPACERACE.BIN bytes %d CRC-32 %08X SHA-256 %s' % (img.size, img.crc32, img.sha256))
    print('1ST_READ.BIN (launcher) bytes %d CRC-32 %08X SHA-256 %s' % (
        len(launcher), zlib.crc32(launcher) & 0xFFFFFFFF, hashlib.sha256(launcher).hexdigest()))
    if hashlib.sha256(launcher).hexdigest() != LAUNCHER_SHA:
        sys.exit('not the launcher this spec read')
    print('IP.BIN bytes %d CRC-32 %08X; product %r version %r area field %r' % (
        len(ip), zlib.crc32(ip) & 0xFFFFFFFF, ip[0x40:0x4A].decode(), ip[0x4A:0x50].decode(),
        ip[0x30:0x38].decode()))
    print('  the memory-fit key reads area slot %d (IP byte 0x32) = %r' % (2, chr(ip[0x32])))

    print('\n== the edit: before-bytes in the file')
    for off, old, new in EDITS:
        have = struct.unpack_from('<H', img.d, off)[0]
        print('  file %#07x (address %08x): %04x (expected %04x) -> %04x' % (
            off, img.base + off, have, old, new))
    lit = img.h32(LITERAL)
    new_lit = (EDITS[1][2] << 16) | EDITS[0][2]
    print('  literal %08x: %08x -> %08x; the request moves by %d bytes' % (
        LITERAL, lit, new_lit, ((new_lit - lit) & 0xFFFFFFFF) - (1 << 32)))

    print('\n== who reads the literal and the request\'s inputs [count]')
    print('  PC-relative loads of %08x: %s' % (LITERAL, ' '.join(pc_loads(img, LITERAL))))
    print('  words equal to %08x: %s' % (lit, names(img, lit)))
    print('  words naming the request routine 8c0788e0: %s' % names(img, 0x8C0788E0))
    print('  words naming the pool size word 8c225538: %s' % names(img, 0x8C225538))
    print('  words naming the heap size word 8c21fdf8: %s' % names(img, 0x8C21FDF8))
    print('  words naming the heap base word 8c21fdf0: %s' % names(img, 0x8C21FDF0))
    print('  words naming the SDK allocate stub 8c09f1d0: %s (the request)' % names(img, 0x8C09F1D0))
    print('  words naming the second allocate stub 8c09f1da: %s' % names(img, 0x8C09F1DA))
    print('  words naming the SDK initializer 8c09f100: %s' % names(img, 0x8C09F100))
    print('  words naming allocate 8c09f1e4 / release 8c09f2b0: %s / %s (the SDK table)' % (
        names(img, 0x8C09F1E4), names(img, 0x8C09F2B0)))

    print('\n== the game\'s own heap: what depends on its size [program]')
    print('  8C0CD0BC stores base and size, and writes its end marker at base + size - 8:')
    for line in sh4lite.listing(img, 0x8C0CD0BC, 0x8C0CD0CE):
        print(line)
    print('  the self-test 8C078898: free word, allocate 1 byte, free word again, release;'
          ' it passes when the two free words are equal (no size in it):')
    for pc, kind, t in sh4lite.calls(img, 0x8C078898, 0x8C0788D2):
        print('    %08x %s %08x' % (pc, kind, t))
    print('  the largest-free query 8C0CD07C is named by: %s' % names(img, 0x8C0CD07C))
    print('  its user 8C015C40 asks for 0x25800 if more is free, else 0x12C00 if more is free,'
          ' else nothing:')
    for a, b in ((0x8C015C48, 0x8C015C60), (0x8C015C6C, 0x8C015C80)):
        for line in sh4lite.listing(img, a, b):
            print(line)
    print('  the allocate wrapper 8C078808 is named %d times; on a 0 it calls 8C078790,'
          ' which ends in a loop at 8C0787B8' % len(img.words_equal(0x8C078808)))

    print('\n== the CRT\'s BSS clear and the edit')
    begin = img.h32(0x8C011D98 + 0x44)
    print('  restart routine 8C011D98, begin literal %08x; image end %08x; BSS end word %08x' % (
        begin, img.base + img.size, img.h32(0x8C1BEF94)))
    print('  the edit %s below the clear' % ('lies' if LITERAL + 4 <= begin else 'does NOT lie'))

    print('\n== distance from the edit to every address the record names [count]')
    rows = (('SDK initializer module (stage code hash, 0x270)', 0x8C09F100, 0x270),
            ('release window', 0x8C09F2B0, 20),
            ('exit entry 0', 0x8C1B5C3C, 12), ('exit entry 1', 0x8C1B5C6C, 12),
            ('exit entry 2 (restart, pre-armed)', 0x8C011D98, 12),
            ('exit firmware vector literal', 0x8C1B5C94, 4), ('exit cleanup', 0x8C1B7254, 12),
            ('D13 call', 0x8C078BE0, 4), ('TX slot', 0x8C078BEC, 4), ('RX slot', 0x8C078BF0, 4),
            ('heap call (load to return)', 0x8C078CCE, 6),
            ('upper wrapper', 0x8C1B1364, 12), ('layout initializer', 0x8C1B2724, 12))
    lo, hi = LITERAL, LITERAL + 4
    near = None
    for name, a, n in rows:
        gap = a - hi if a >= hi else lo - (a + n) if a + n <= lo else -1
        print('  %-48s %08x+%-5d gap %s' % (name, a, n, 'OVERLAP' if gap < 0 else '%d bytes' % gap))
        if near is None or gap < near[1]:
            near = (name, gap)
    print('  nearest: %s, %d bytes. Not listed: the Maple submit window (12 bytes), which the'
          ' record names and this read does not decode' % near)

    print('\n== arithmetic [count]')
    pool = 0xDC0E80
    pool_units = pool // UNIT
    lease_units = units(LEASE)
    req = pool + lit - (1 << 32)
    new_req = pool + new_lit - (1 << 32)
    print('pool %#x bytes = %d units' % (pool, pool_units))
    print('lease %#x bytes takes %d units (%d bytes with its header)' % (LEASE, lease_units, lease_units * UNIT))
    for label, r in (('today', req), ('L1', new_req), ("L1'", pool + ((lit & 0xFFFF) | 0xFFFA0000) - (1 << 32))):
        need = units(r)
        free_none = pool_units - need
        free_lease = pool_units - lease_units - need
        print('%-5s request %#x (%d) needs %d units; free block left: no reader %d units (%d bytes),'
              ' with the lease %d units (%d bytes)' % (label, r, r, need, free_none, free_none * UNIT,
                                                         free_lease, free_lease * UNIT))
    print('smallest cut that fits beside the lease: %d bytes' % (
        (units(req) - (pool_units - lease_units)) * UNIT))


if __name__ == '__main__':
    main()
