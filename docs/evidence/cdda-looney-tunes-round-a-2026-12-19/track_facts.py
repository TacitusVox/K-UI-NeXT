# SPDX-License-Identifier: GPL-3.0-only
# Step 0, questions 2 and 6: facts read in place from the private files; prints addresses, sizes and counts only
# (and the 16 header bytes at IP 0xF0, which are spaces). Host only.
# usage: python3 -I track_facts.py SPACERACE.BIN IP.BIN disc.gdi
import hashlib, struct, sys, zlib

sr, ip, gdi = (open(p, 'rb').read() for p in sys.argv[1:4])
LOAD = 0x8C010000
def w(a): return struct.unpack_from('<I', sr, a - LOAD)[0]
def h(a): return struct.unpack_from('<H', sr, a - LOAD)[0]
def ident(name, d): print('%s bytes %d crc32 %08X sha256 %s' % (name, len(d), zlib.crc32(d), hashlib.sha256(d).hexdigest()))
ident('SPACERACE.BIN', sr); ident('IP.BIN', ip)

# Q6: the music-id map at 8C151FB4. ids 5..16 index a jump table at 8C151FD0; each case is "bra; mov #n,r1".
assert h(0x8C151FB6) == 0xE010 and h(0x8C151FBC) == 0xE005 and h(0x8C151FC6) == 0xC702, 'not the expected map routine'
tracks = []
for i in range(12):
    t = w(0x8C151FD0 + 4 * i)
    m = h(t) if (h(t) & 0xFF00) == 0xE100 and h(t + 2) == 0x000B else h(t + 2)  # the last case falls into rts
    assert (h(t) & 0xF000) in (0xA000, 0xE000) and (m & 0xFF00) == 0xE100, 'case %d at %08X is not bra; mov #n,r1' % (i, t)
    tracks.append(m & 0xFF)
print('music id -> direct-route track (map 8C151FB4):', ' '.join('%d:%d' % (5 + i, t) for i, t in enumerate(tracks)))
print('direct-route tracks', sorted(tracks), '; launcher route (+1):', sorted(t + 1 for t in tracks))

# Q2: who names 8C008000..8C0080FF inside IP.BIN, and what bootstrap 2 (IP 0x6000..0x7FFF) names below 8C010000.
print('IP bytes F0..FF', ip[0xF0:0x100].hex())
near = [(o, struct.unpack_from('<I', ip, o)[0]) for o in range(0x100, len(ip) - 3, 4)
        if 0x0C008000 <= struct.unpack_from('<I', ip, o)[0] & 0x1FFFFFFF < 0x0C008100]
print('IP literals into 8C008000..8C0080FF:', len(near), ' '.join('%04X:%08X' % x for x in near))
b2 = [(o, struct.unpack_from('<I', ip, o)[0]) for o in range(0x6000, 0x8000, 4)
      if 0x0C000000 <= struct.unpack_from('<I', ip, o)[0] & 0x1FFFFFFF < 0x0C010000]
print('bootstrap 2 literals below 8C010000:', len(b2), ' '.join('%04X:%08X' % x for x in b2))
print('of them into 8C008000..8C0080FF:', sum(1 for _, v in b2 if 0x0C008000 <= v & 0x1FFFFFFF < 0x0C008100))

# The disc's track list (track, first sector, type 0=audio 4=data); file names are left out.
lines = gdi.decode('latin-1').split('\n')
print('gdi tracks', lines[0].strip())
for l in lines[1:]:
    p = l.split()
    if len(p) >= 3: print('  track %s lba %s type %s' % (p[0], p[1], p[2]))
