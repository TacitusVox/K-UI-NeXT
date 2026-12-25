#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Jet Coaster Dream 2 and Jet Coaster Dream (Japan): the pool beside the reader's lease, the literals, who asks
the pool for memory, and the map slots.

usage: python3 -I facts.py CORPUS > facts.txt
The owner's programs are read in place. Addresses, sizes and values of named literals only.
"""
import hashlib
import json
import struct
import sys
import zlib

BASE, TOP = 0x8C010000, 0x8D000000


class Program:
    def __init__(self, folder):
        g = sys.argv[1] + '/games/' + folder + '/'
        self.b, self.ip = open(g + '1ST_READ.BIN', 'rb').read(), open(g + 'IP.BIN', 'rb').read()
        self.info = json.load(open(g + 'startup-info.json'))
        self.load = {}  # address of a literal -> the mov.l instructions that load it (data words included)
        for i in range(0, len(self.b) - 1, 2):
            w = struct.unpack_from('<H', self.b, i)[0]
            if w >> 12 == 0xD:
                a = BASE + i
                self.load.setdefault((a & ~3) + 4 + 4 * (w & 255), []).append(a)

    def half(self, a): return struct.unpack_from('<H', self.b, a - BASE)[0]
    def word(self, a): return struct.unpack_from('<I', self.b, a - BASE)[0]

    def loads_of(self, value):
        end = BASE + len(self.b) - 3
        return sorted(a for t, v in self.load.items() if BASE <= t < end and self.word(t) == value for a in v)


def need(n):  # the pool allocator (TAIL32): a request takes ceil(n / 32) + 1 units of 32 bytes
    return (n + 31) // 32 + 1


def beside(pool, lease, wants):
    free = (TOP - pool) // 32 - (need(lease) if lease else 0)
    out = []
    for w in wants:
        if need(w) <= free:
            free -= need(w)
            out.append('%X yes' % w)
        else:
            out.append('%X NO, %d bytes short' % (w, 32 * (need(w) - free)))
    return '; '.join(out) + '; %d bytes left' % (32 * free)


def game(name, folder, pool, lits, allocate, table_ptr, copy=0):
    p = Program(folder)
    ip = p.ip
    print('\n== %s: %s %s %s, 1ST_READ.BIN %d bytes, CRC-32 %08X, SHA-256 %s' % (
        name, ip[0x40:0x4A].decode().strip(), ip[0x4A:0x50].decode().strip(), ip[0x30:0x38].decode().strip(),
        len(p.b), zlib.crc32(p.b), hashlib.sha256(p.b).hexdigest()))
    size = {}
    for what, a in lits:
        size[what] = p.word(a)
        print('literal %08X = %08X (%s), loaded at %s; high half at file offset %06X = %04X' % (
            a, p.word(a), what, ' '.join('%08X' % x for x in p.load.get(a, [])), a + 2 - BASE, p.half(a + 2)))
    vertex = 4 * 2 * size['vertex buffer, each of two lists'] + 0x160
    table = size['3D vertex table, bytes']
    print('pool %08X to %08X, %d bytes; the vertex buffer asks 4 * (2 * %X) + 160 = %X bytes' % (
        pool, TOP, TOP - pool, size['vertex buffer, each of two lists'], vertex))
    print('asked in this order: the table, the vertex buffer, 400')
    print('  no lease:           ', beside(pool, 0, (table, vertex, 0x400)))
    print('  lease 47000:        ', beside(pool, 0x47000, (table, vertex, 0x400)))
    print('  lease 37000:        ', beside(pool, 0x37000, (table, vertex, 0x400)))
    if name.endswith('2'):
        for t in (0x399800, 0x359800):
            print('  lease 47000, table %X:' % t, beside(pool, 0x47000, (t, vertex, 0x400)))
        print('  later requests: 4000 once, 2D0 twice, 800 for a moment: %d bytes with their headers' % (
            32 * (need(0x4000) + 2 * need(0x2D0) + need(0x800))))
    print('who can ask the pool (literal loads of the two entries of allocate):')
    for a in allocate:
        print('  %08X: %s' % (a, ' '.join('%08X' % x for x in p.loads_of(a))))
    for a in p.loads_of(table_ptr):  # the stubs that jump through the allocator's own table
        if p.half(a + 6) == 0x402B:
            off = 4 * (p.half(a + 4) & 15) if p.half(a + 4) >> 12 == 5 else 0
            if off:
                print('  %s stub %08X: %s' % ({8: 'zeroed allocate', 12: 'reallocate'}.get(off, '+%d' % off), a,
                                              ' '.join('%08X' % x for x in p.loads_of(a)) or 'no load'))
    if copy:
        print('the game\'s own copy of the table\'s address, %08X: loaded at %s (start-up, and the leave routine)' % (
            copy, ' '.join('%08X' % x for x in p.loads_of(copy))))
    t = p.info['tracks']
    audio = [x for x in t if x['control'] == 0]
    print('tracks %d (%d audio): %d of the map\'s 160 slots if each file is in one piece on the card' % (
        len(t), len(audio), 2 * len(t)))


game('Jet Coaster Dream 2', '607-T41201M-JETCOASTER-DREAM2', 0x8C4C07A0, (
    ('3D vertex table, bytes', 0x8C01022C), ('vertex buffer, each of two lists', 0x8C010238),
    ('3D vertex table, entries', 0x8C010248)), (0x8C1A3CDA, 0x8C1A3CE4), 0x8C470588, 0x8C2595D8)
game('Jet Coaster Dream', '606-T40902M-JETCOASTER-DREAM', 0x8C3232C0, (
    ('3D vertex table, bytes', 0x8C010234), ('vertex buffer, each of two lists', 0x8C010240),
    ('3D vertex table, entries', 0x8C010250)), (0x8C073A02, 0x8C073A0C), 0x8C2DBF38)
