# SPDX-License-Identifier: GPL-3.0-only
"""Looney Tunes Space Race (EU) study: the chain facts, from the owner's files read in place.

usage: python3 -I chain_facts.py PATHS_TSV GINXFER GINSU_INI
PATHS_TSV holds id<TAB>path lines for LT-LAUNCHER, LT-FMV and LT-SPACERACE.
Prints sizes, CRC-32s, SHA-256s, literal words (addresses and constants), staging
arithmetic and zero-tail counts. No code bytes are printed."""
import hashlib, struct, sys, zlib

LOAD = 0x8C010000

def ident(path):
    d = open(path, 'rb').read()
    return d, '%d bytes CRC-32 %08X SHA-256 %s' % (len(d), zlib.crc32(d) & 0xFFFFFFFF, hashlib.sha256(d).hexdigest())

def word(d, a):
    return struct.unpack_from('<I', d, a - LOAD)[0]

def stage(top, xfer, prog):
    x = (top - xfer) & 0xFFFF0000
    g = (x - prog) & 0xFFFF0000
    sectors = (prog + 2047) // 2048
    return x, g, g + sectors * 2048, sectors

paths = dict(l.rstrip('\n').split('\t') for l in open(sys.argv[1]) if l.strip())
L, _ = None, None
lau, lid = ident(paths['LT-LAUNCHER'])
fmv, fid = ident(paths['LT-FMV'])
spr, sid = ident(paths['LT-SPACERACE'])
gx, gid = ident(sys.argv[2])
ini, iid = ident(sys.argv[3])
print('== inputs')
for n, i in (('1ST_READ.BIN', lid), ('FMV.BIN', fid), ('SPACERACE.BIN', sid), ('GINXFER.BIN', gid), ('GINSU.INI', iid)):
    print('%-14s %s' % (n, i))

print('== GINSU.INI keys (values that name programs)')
for line in ini.decode('ascii', 'replace').splitlines():
    if line.strip():
        print('  ' + line.strip())

print('== GINXFER.BIN header')
print('  magic word %r version %d id %08X bytes-field %08X code at +0x2000: %s' % (
    gx[3::-1], struct.unpack_from('<I', gx, 4)[0], struct.unpack_from('<I', gx, 8)[0],
    struct.unpack_from('<I', gx, 12)[0], len(gx) > 0x2000))

print('== staging literals (word at address)')
for name, d, addrs in (('1ST_READ.BIN', lau, (0x8C013A34, 0x8C013A3C, 0x8C013A30, 0x8C013BC8, 0x8C013B04)),
                       ('FMV.BIN', fmv, (0x8C014E74, 0x8C014E7C, 0x8C014E70, 0x8C015008))):
    for a in addrs:
        print('  %s %08X: %08X' % (name, a, word(d, a)))

def find_words(d, value):
    out = []
    for o in range(0, len(d) - 3, 4):
        if struct.unpack_from('<I', d, o)[0] == value:
            out.append(LOAD + o)
    return out

for name, d in (('1ST_READ.BIN', lau), ('FMV.BIN', fmv), ('SPACERACE.BIN', spr)):
    print('  %s words 8CFE0000 at %s; 8CFF0000 at %s; FFFF0000 at %s; 8C0080FC at %s; 8C0080F0 at %s' % (
        name, [hex(a) for a in find_words(d, 0x8CFE0000)], [hex(a) for a in find_words(d, 0x8CFF0000)],
        [hex(a) for a in find_words(d, 0xFFFF0000)], [hex(a) for a in find_words(d, 0x8C0080FC)],
        [hex(a) for a in find_words(d, 0x8C0080F0)]))

print('== GINS blocks (magic word "GINS" followed by id 3AC59E76 at +8)')
for name, d in (('1ST_READ.BIN', lau), ('FMV.BIN', fmv), ('SPACERACE.BIN', spr)):
    hits = [LOAD + o for o in range(0, len(d) - 12, 4) if d[o:o + 4] == b'SNIG' and struct.unpack_from('<I', d, o + 8)[0] == 0x3AC59E76]
    print('  %s: %s' % (name, [hex(a) for a in hits]))

print('== staging arithmetic: GINXFER at (top - size) & FFFF0000, program at (that - size) & FFFF0000')
for name, prog in (('launcher -> FMV.BIN', len(fmv)), ('FMV.BIN -> SPACERACE.BIN', len(spr))):
    x, g, end, sectors = stage(0x8CFE0000, len(gx), prog)
    print('  %s: GINXFER %08X, program staged %08X..%08X (%d sectors); copy to %08X..%08X' % (
        name, x, g, end, sectors, LOAD, LOAD + sectors * 2048))

print('== leases (0x47000 at the bottom of each program\'s pool, from gates.jsonl)')
for name, begin in (('1ST_READ.BIN', 0x8C054180), ('FMV.BIN', 0x8C133300), ('SPACERACE.BIN', 0x8C23F180)):
    print('  %s lease %08X..%08X' % (name, begin, begin + 0x47000))
print('  pool SPACERACE.BIN %08X + %08X; lease share %.2f%%' % (0x8C23F180, 0xDC0E80, 100.0 * 0x47000 / 0xDC0E80))

print('== SPACERACE.BIN start and BSS')
print('  entry jump literal 8C01002C: %08X' % word(spr, 0x8C01002C))
for a in (0x8C1581C0, 0x8C1581CC, 0x8C1581D0, 0x8C1581DC, 0x8C1BEF88, 0x8C1BEF94):
    print('  section table %08X: %08X' % (a, word(spr, a)))
for a in (0x8C011DCC, 0x8C011DD0, 0x8C011DD4, 0x8C011DD8, 0x8C011DDC, 0x8C011DE0):
    print('  restart routine 8C011D98 literal %08X: %08X' % (a, word(spr, a)))
last = max(i for i in range(len(spr)) if spr[i])
cut = 0x8C1C0AC8 - LOAD
print('  image %08X..%08X; last nonzero byte %08X; bytes from %08X to the end all zero: %s (%d bytes)' % (
    LOAD, LOAD + len(spr), LOAD + last, LOAD + cut, not any(spr[cut:]), len(spr) - cut))
print('  last word %08X (zero-tail rows need DEADDEAD); cut %08X mod 32 = %d' % (
    struct.unpack_from('<I', spr, len(spr) - 4)[0], LOAD + cut, (LOAD + cut) % 32))

print('== SPACERACE.BIN layout root and hook table')
for a in (0x8C078BEC, 0x8C078BF0):
    print('  root 8C078BD8 literal %08X: %08X' % (a, word(spr, a)))
print('  words equal to the root 8C078BD8 at %s' % [hex(a) for a in find_words(spr, 0x8C078BD8)])
print('  words equal to the upper wrapper 8C1B49BC at %s' % [hex(a) for a in find_words(spr, 0x8C1B49BC)])
