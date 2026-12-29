#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""facts.py TREE CORPUS > outputs/facts.txt
What the study states about the two programs and their two relatives that play: identity, which controller start-up each
one names, how K-UI's own instruction tables fit it, every start of the memory pool, the sound driver, who asks for a CD
track, and the data files. TREE is trees.sh's base (only src/core/vmu_native_layout.c is read). CORPUS holds games/; the
programs are read in place. Addresses, sizes, counts and hashes only."""
import glob
import hashlib
import json
import os
import re
import struct
import sys
import zlib

TREE, CORPUS = sys.argv[1], sys.argv[2]
BASE = 0x8C010000
LAYOUT = open(os.path.join(TREE, 'src/core/vmu_native_layout.c')).read()


def table(function, name):
    m = re.search(r'static const struct witness ' + name + r'\[\]=\{(.*?)\};', LAYOUT[LAYOUT.index(function):], re.S)
    return [(int(a), int(w, 16)) for a, w in re.findall(r'\{(\d+),(0x[0-9a-f]+)\}', m.group(1))]


ONE, ARRAY = 'static bool uniform_from_bound(', 'static bool variable_from_bound('
TABLES = {
    'one-buffer upper wrapper': table(ONE, 'upper'), 'array upper wrapper': table(ARRAY, 'upper'),
    'pd 1.50 initializer, one buffer': table('static bool uniform_initializer(', 'init'),
    'pd 1.50 constructor, one buffer': table('static bool uniform_initializer(', 'construct'),
    'pd 1.46 constructor, one buffer': table('static bool early_constructor(', 'construct'),
    'pd 1.50 wrapper, one buffer': table(ONE, 'wrap'),
    'pd 1.50 initializer, array': table('static bool variable(const', 'w'), 'pd 1.50 wrapper, array': table(ARRAY, 'wrap')}


class Program:
    def __init__(self, number):
        self.folder = glob.glob(os.path.join(CORPUS, 'games', f'{number}-*'))[0]
        self.d = open(os.path.join(self.folder, '1ST_READ.BIN'), 'rb').read()
        self.info = json.load(open(os.path.join(self.folder, 'startup-info.json')))
        d = self.d
        self.loads, literal = {}, set()
        for i in range(0, len(d) - 1, 2):
            o = struct.unpack_from('<H', d, i)[0]
            if o >> 12 == 0xD:
                at = ((i + 4) & ~3) + 4 * (o & 255)
                if at + 4 <= len(d):
                    literal.add(at)
                    self.loads.setdefault(struct.unpack_from('<I', d, at)[0], []).append((BASE + i, o >> 8 & 15))
        self.words, self.branches = {}, {}
        for i in range(0, len(d) - 3, 4):
            if i not in literal:
                self.words.setdefault(struct.unpack_from('<I', d, i)[0], []).append(BASE + i)
        for i in range(0, len(d) - 1, 2):
            o = struct.unpack_from('<H', d, i)[0]
            if o >> 12 in (0xA, 0xB):
                k = o & 0xFFF
                self.branches.setdefault(BASE + i + 4 + 2 * (k - 0x1000 if k & 0x800 else k), []).append(BASE + i)

    def half(self, a):
        return struct.unpack_from('<H', self.d, a - BASE)[0]

    def names(self, target, branches=True):
        """who names an address: loads (with the call made through the register), data words, direct branches"""
        out = []
        for at, reg in self.loads.get(target, []):
            call = None
            for a in range(at + 2, min(at + 0x30, BASE + len(self.d) - 2), 2):
                o = self.half(a)
                if o in (0x400B | reg << 8, 0x402B | reg << 8):
                    call = '%s at %08X' % ('call' if o & 0x20 == 0 else 'jump', a)
                    break
                if o >> 12 == 0xD and o >> 8 & 15 == reg:
                    break
            out.append('load %08X (R%d%s)' % (at, reg, ', ' + call if call else ''))
        out += ['word %08X' % a for a in self.words.get(target, [])]
        if branches:
            out += ['branch %08X' % a for a in self.branches.get(target, [])]
        return ', '.join(out) or 'NOTHING'

    def find(self, t):
        head, out = struct.pack('<%dH' % 9, *[w for _, w in t[:9]]), []
        i = self.d.find(head)
        while i >= 0:
            if not i & 1 and i + t[-1][0] + 2 <= len(self.d) and all(self.half(BASE + i + o) == w for o, w in t):
                out.append(BASE + i)
            i = self.d.find(head, i + 1)
        return out

    def differ(self, name, a):
        t = TABLES[name]
        return '%s at %08X: %d of %d halfwords differ' % (name, a, sum(self.half(a + o) != w for o, w in t), len(t))


P = {n: Program(n) for n in (714, 1108, 715, 1107)}
print('== The programs')
for n, p in P.items():
    ip = open(os.path.join(p.folder, 'IP.BIN'), 'rb').read()
    audio = [t for t in p.info['tracks'] if t['control'] == 0 and t['number'] > 2]
    seconds = [(t['end_lba'] - t['start_lba']) / 75 for t in audio]
    print('%d %s %s %s area %s, IP date %s: %d bytes, CRC-32 %08X, SHA-256 %s' % (
        n, p.info['title'], ip[0x40:0x4A].decode().strip(), ip[0x4A:0x50].decode().strip(), p.info['region'],
        ip[0x50:0x58].decode(), len(p.d), zlib.crc32(p.d), hashlib.sha256(p.d).hexdigest()))
    versions = [sorted({m.decode() for m in re.findall(rb'(?<![A-Za-z])' + k + rb' Ver [0-9.]+[A-Za-z]?(?: Build:[A-Z][a-z]{2} +[0-9]+ [0-9]{4})?', p.d)})
                for k in (b'Shinobi', b'pd', b'kd', b'sd', b'Malloc')]
    print('  library versions: ' + '; '.join(' / '.join(v) for v in versions if v))
    print('  %d tracks, CD tracks %d-%d of %s seconds, %.1f minutes in all; VGA bit in the peripheral flags: %s' % (
        len(p.info['tracks']), audio[0]['number'], audio[-1]['number'], ' '.join('%.0f' % s for s in seconds),
        sum(seconds) / 60, 'yes' if p.info['peripheral_flags'] & 0x10 else 'no'))
    files = [f for f in p.info['inventory'] if not f['flags'] & 2]
    big = sorted((f['bytes'] for f in files if not f['path'].upper().endswith(('.SFD', '.BIN'))), reverse=True)
    print('  %d files on the disc, the largest that is no movie and no program %d bytes' % (len(files), big[0]))

print('\n== The controller library holds two upper start-up wrappers side by side. Who names each')
for n, p in P.items():
    for name in ('one-buffer upper wrapper', 'array upper wrapper'):
        for a in p.find(TABLES[name]):
            print('%d %s %08X: %s' % (n, name, a, p.names(a)))

print("\n== K-UI's instruction tables against the routines each game really starts its controllers with")
p = P[714]
for name, a in (('array upper wrapper', 0x8C097D2C), ('pd 1.50 wrapper, array', 0x8C0B1F76), ('pd 1.50 initializer, array', 0x8C0D2ABC)):
    print('714 ' + p.differ(name, a))
p = P[1108]
for name, a in (('one-buffer upper wrapper', 0x8C0ED968), ('pd 1.50 wrapper, one buffer', 0x8C1247AC),
                ('pd 1.50 initializer, one buffer', 0x8C14BB20), ('pd 1.50 constructor, one buffer', 0x8C14C4C8),
                ('pd 1.46 constructor, one buffer', 0x8C14C4C8)):
    print('1108 ' + p.differ(name, a))

print('\n== Every start of the memory pool')
print('714 pool initializer 8C098348: ' + P[714].names(0x8C098348))
print('714 its second-start routine 8C018CB0: ' + P[714].names(0x8C018CB0))
print('714 start-up routine 8C015C34: ' + P[714].names(0x8C015C34))
print('714 shut-down routine 8C015D0C: ' + P[714].names(0x8C015D0C))
print('1108 pool initializer 8C0EE8F4: ' + P[1108].names(0x8C0EE8F4))
print('1108 start-up routine 8C010080: ' + P[1108].names(0x8C010080))
print('1108 shut-down routine 8C010134: ' + P[1108].names(0x8C010134))

print('\n== The sound driver on each disc')
for n, p in P.items():
    for f in sorted(glob.glob(os.path.join(p.folder, '**', '*.DRV'), recursive=True)):
        b = open(f, 'rb').read()
        image = b[0x20:] if b[:4] == b'SDRV' else b
        print('%d %s: %d bytes, CRC-32 %08X, SHA-256 %s..., MANATEE %X.%02X.%02x' % (
            n, os.path.relpath(f, p.folder), len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()[:16], *image[0x20:0x23]))

print('\n== Who asks for a CD track (the library routine that sends the drive command PLAY, and the game above it)')
print('714 library 8C097B9C: ' + P[714].names(0x8C097B9C))
print('1108 library 8C0ED8B0: ' + P[1108].names(0x8C0ED8B0))
print('1108 game routine 8C0723B6: ' + P[1108].names(0x8C0723B6))
print('1108 game routine 8C012844: ' + P[1108].names(0x8C012844))

print('\n== The sound command "stop everything" that Marionette Handler sends at each mode')
print('714 library 8C0955F4: ' + P[714].names(0x8C0955F4) + '; the game routine that sends it, 8C03D852: ' + P[714].names(0x8C03D852))
print('715 library 8C19AAA8: ' + P[715].names(0x8C19AAA8) + '; the game routine that sends it, 8C048BD8: ' + P[715].names(0x8C048BD8))
