# SPDX-License-Identifier: GPL-3.0-only
"""How much of one program's code stands in another build of the same game, and where named routines stand in it.
Halfwords are compared with the parts that a rebuild moves masked out: the displacement of a PC-relative load, of
bra/bsr, and of mova. A window is 16 halfwords in a row; literals (addresses) never match and are not counted.
usage: B2_CORPUS=... python3 -I same_code.py ID OTHER [ADDRESS:BYTES ...]
  Prints shares, addresses and counts only."""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'
BASE = 0x8c010000
def program(n):
    d = [x for x in os.listdir(root) if x.split('-')[0] == n][0]
    ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
    b = open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
    return b
def mask(op):
    h = op >> 12
    if h in (0x9, 0xd): return op & 0xff00          # mov.w / mov.l @(disp,PC),Rn
    if h in (0xa, 0xb): return op & 0xf000          # bra / bsr
    if op >> 8 == 0xc7: return 0xc700               # mova
    return op
def words(b, end):
    return [mask(x) for x in struct.unpack('<%dH' % (end // 2), b[:end // 2 * 2])]
def code_end(b):
    """The program's last halfword 000B (rts) before its first long run of zeros."""
    z = b.find(bytes(65536)); z = z if z > 0 else len(b)
    return b.rfind(b'\x0b\x00', 0, z) + 4
a, o = program(sys.argv[1]), program(sys.argv[2])
wa, wo = words(a, code_end(a)), words(o, code_end(o))
W = 16
seen = {tuple(wo[i:i + W]) for i in range(len(wo) - W)}
hit = [tuple(wa[i:i + W]) in seen for i in range(len(wa) - W)]
# Only windows that look like code: they hold a branch, a call or a return with other operations.
def codeish(i):
    w = wa[i:i + W]
    return any(x in (0x000b, 0x0009) or x >> 12 in (0x8, 0xa, 0xb, 0xd) or x & 0xf0ff == 0x400b for x in w) and w.count(0) < 3
c = [i for i in range(len(hit)) if codeish(i)]
print('%s in %s: %.1f%% of %d windows' % (sys.argv[1], sys.argv[2], 100.0 * sum(hit[i] for i in c) / len(c), len(c)))
for s in sys.argv[3:]:
    at, n = s.split(':'); i = (int(at, 16) - BASE) // 2; n = int(n, 0) // 2; key = wa[i:i + n]
    found = [BASE + 2 * j for j in range(len(wo) - n) if wo[j] == key[0] and wo[j:j + n] == key]
    print('  routine %s (%d bytes): %s' % (at, 2 * n, ' '.join('%08X' % x for x in found) or 'not found as it stands'))
