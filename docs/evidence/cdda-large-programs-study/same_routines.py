# SPDX-License-Identifier: GPL-3.0-only
"""Which of the owner's other programs hold the same library routines: each named routine of one program is looked for
in every program, with the parts that a link moves masked out as in same_code.py. Prints the programs that hold them
all, by folder name.
usage: B2_CORPUS=... python3 -I same_routines.py ID ADDRESS:BYTES ..."""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'
BASE = 0x8c010000
def program(d):
    ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
    p = '%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip())
    return open(p, 'rb').read() if os.path.isfile(p) else None
TABLE = bytearray(65536 * 2)
for op in range(65536):
    h = op >> 12
    m = op & 0xff00 if h in (9, 13) else op & 0xf000 if h in (10, 11) else 0xc700 if op >> 8 == 0xc7 else op
    struct.pack_into('<H', TABLE, 2 * op, m)
def mask(b):
    n = len(b) // 2
    return b''.join([bytes(TABLE[2 * x:2 * x + 2]) for x in struct.unpack('<%dH' % n, b[:2 * n])])
names = sorted(os.listdir(root), key=lambda x: int(x.split('-')[0]))
me = [d for d in names if d.split('-')[0] == sys.argv[1]][0]
b = program(me); keys = []
for s in sys.argv[2:]:
    at, n = s.split(':'); o = int(at, 16) - BASE; keys.append(mask(b[o:o + int(n, 0)]))
# A quick look first: the first routine's longest run of halfwords that masking leaves alone.
def quick(k, raw):
    best = (0, 0); i = 0
    while i < len(k):
        j = i
        while j < len(k) and k[j:j + 2] == raw[j:j + 2] and raw[j + 1] >> 4 not in (9, 10, 11, 13) and raw[j + 1] != 0xc7: j += 2
        if j - i > best[1] - best[0]: best = (i, j)
        i = j + 2
    return raw[best[0]:best[1]]
at, n = sys.argv[2].split(':'); o = int(at, 16) - BASE; raw = b[o:o + int(n, 0)]
probe = quick(keys[0], raw)
hits = []; read = 0
for d in names:
    p = program(d)
    if p is None: continue
    read += 1
    p = p[:0x300000]
    if probe not in p: continue
    m = mask(p)
    if all(k in m for k in keys): hits.append(d)
print('%s: %d of %d programs hold the same %d routines' % (me, len(hits), read, len(keys)))
for d in hits: print('  ' + d)
