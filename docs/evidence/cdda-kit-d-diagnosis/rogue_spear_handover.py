#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rogue Spear (PAL, T45002D-05 V1.001): where its launcher's hand-over
writes, against the lease a reader takes from the launcher's pool.

Usage: python3 -I rogue_spear_handover.py <1ST_READ.BIN> <startup-info.json> <disc.gdi>

Reads the owner's launcher and disc listing in place and prints only
digests, addresses, sizes and track numbers. The staging rule (top
8CFE0000, minus the file's size, down to 64 KiB; reads in whole
2048-byte sectors; the program then copied to 8C010000 and started with
the stack at 8C00F400) is the one docs/evidence/cdda-unreal-diagnosis/
ut_transfer.py used for Unreal Tournament's launcher, from the Quake III
audit. The lease is placed as the CD music reader's stage places it: the
pool's lowest block, at the pool initializer's return.
"""
import hashlib
import json
import struct
import sys
import zlib

BASE = 0x8C010000
TOP = 0x8CFE0000
LEASE = 0x47000
UNIT = 32


def word(b, a):
    return struct.unpack_from('<I', b, a - BASE)[0]


def naming(b, value):
    return [BASE + i for i in range(0, len(b) - 3, 4) if struct.unpack_from('<I', b, i)[0] == value]


def staged(size):
    begin = (TOP - size) & ~0xFFFF
    return begin, begin + -(-size // 2048) * 2048


def tracks(gdi):
    rows = [line.split() for line in open(gdi) if line.strip()]
    count = int(rows[0][0])
    return [(int(r[0]), int(r[1]), int(r[2])) for r in rows[1:1 + count]]


def track_of(table, lba):
    best = None
    for number, start, kind in table:
        if start <= lba:
            best = (number, kind)
    return best


def main():
    b = open(sys.argv[1], 'rb').read()
    info = json.load(open(sys.argv[2]))
    table = tracks(sys.argv[3])
    print('1ST_READ.BIN %d bytes crc32 %08X sha256 %s' % (len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
    print('launcher image %08X..%08X' % (BASE, BASE + len(b)))
    for value in (TOP, 0x8C00F400, 0x8C010000, 0x8CFF0000):
        print('literal %08X at %s' % (value, ' '.join('%08X' % a for a in naming(b, value)) or 'none'))

    print('\n== The launcher\'s pool (initializer call at 8C010280, returns to 8C010284)')
    print('literal 8C010364 = %08X (initializer); literal 8C010358 = %08X; its word = %08X (image end)' %
          (word(b, 0x8C010364), word(b, 0x8C010358), word(b, word(b, 0x8C010358))))
    end = word(b, word(b, 0x8C010358))
    top = (end & 0xE0000000) | 0x0D000000
    begin = ((end | 0x80000000) & ~31) + 32
    size = top - ((end | 0x80000000) & ~31) - 32
    print('pool %08X..%08X, %d bytes (start rounded to 32, top %08X)' % (begin, begin + size, size, top))
    print('allocator table literal 8C011134 = %08X: %s' %
          (word(b, 0x8C011134), ' '.join('%08X' % word(b, word(b, 0x8C011134) + 4 * i) for i in range(4))))
    lease_lo, lease_hi = begin + UNIT, begin + UNIT + LEASE
    print('lease %08X..%08X (header at %08X, the free block\'s header after it at %08X)' %
          (lease_lo, lease_hi, begin, lease_hi))
    span = 0x10D00
    print('kit D inside it: worker %08X..%08X, map %08X..%08X, shared %08X, auxiliary %08X, data %08X..%08X' %
          (lease_lo, lease_lo + span, lease_lo + span, lease_lo + span + 2940, lease_lo + 0x11880,
           lease_lo + 0x13000, lease_lo + 0x1A000, lease_hi))

    print('\n== The files the launcher loads')
    files = {e['path']: e for e in info['inventory']}
    for name in ('1ST_READ.BIN', 'GINSU.INI', 'GINXFER.BIN', 'RELEASE.BIN'):
        e = files[name]
        number, kind = track_of(table, e['lba'])
        line = '%s lba %d bytes %d track %d (%s)' % (name, e['lba'], e['bytes'], number, 'data' if kind == 4 else 'audio')
        if name in ('RELEASE.BIN',):
            s, t = staged(e['bytes'])
            line += ' staged %08X..%08X' % (s, t)
        print(line)
    size = files['RELEASE.BIN']['bytes']
    print('RELEASE.BIN copied to %08X..%08X' % (BASE, BASE + size))
    print('lease and its headers %08X..%08X inside the copy: %s' %
          (begin, lease_hi + UNIT, BASE <= begin and lease_hi + UNIT <= BASE + size))
    print('low residents 8C004000..8C007E80 inside the copy: %s' % (BASE < 0x8C007E80))
    print('tracks %d; last data track %d' % (len(table), max(n for n, s, k in table if k == 4)))


if __name__ == '__main__':
    main()
