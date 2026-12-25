# SPDX-License-Identifier: GPL-3.0-only
# Kit L diagnosis: per program, read in place (python3 -I), print only ids, sizes, hashes,
# initializer-shape head counts and, for Redline, the late mark and page addresses.
# usage: B2_CORPUS=... python3 -I programs.py REPO_TREE ID...
import sys, os, struct, hashlib, zlib
sys.path.insert(0, os.path.join(sys.argv[1], 'docs/evidence/cdda-b2-study-2026-12-05'))
import corpus
c = corpus.load(); want = sys.argv[2:]; L = 0x8c010000
for i in sorted(c, key=lambda k: want.index(k.split('-')[0]) if k.split('-')[0] in want else 999):
    if i.split('-')[0] not in want: continue
    p = open(c[i]['path'], 'rb').read()
    u16 = lambda a: struct.unpack_from('<H', p, a)[0]
    w = lambda a: struct.unpack_from('<I', p, a - L)[0]
    rev = sum(1 for a in range(0, len(p) - 0x2e, 2) if u16(a) == 0x9511 and u16(a + 2) == 0x9411)
    loop = [L + a for a in range(0, len(p) - 0x32, 2) if (u16(a) & 0xff00) == 0x9600 and u16(a + 2) == 0xe540]
    unr = sum(1 for a in range(0, len(p) - 0x5a, 2) if u16(a) == 0xe640 and (u16(a + 2) & 0xff00) == 0x9400)
    print('%s bytes=%d crc32=%08X sha256=%s heads: reviewed=%d loop=%d%s unrolled=%d' % (
        i, len(p), zlib.crc32(p), hashlib.sha256(p).hexdigest(), rev, len(loop),
        (' at ' + ','.join('%08X' % x for x in loop)) if loop else '', unr))
    if i.startswith('987-'):
        print('  slot 8C098000 = %08X (initializer); words at 8C097F20: %s' % (
            w(0x8c098000), ' '.join('%04X' % u16(a - L) for a in range(0x8c097f20, 0x8c097f2e, 2))))
        v = 0x8c0e0e78; m = 0x4c525431
        for k in range(13):
            if k in (11, 12): continue
            m = (((m << 5) | (m >> 27)) & 0xffffffff) ^ w(v + 4 * k)
        print('  late mark over the file image at vector 8C0E0E78 = %08X; common word %08X; word before vector %08X' % (
            m, w(v + 48), w(v - 4)))
