# SPDX-License-Identifier: GPL-3.0-only
"""The six bytes of a program file that lie past the start of the game's pool: which routine they belong to, and
whether anything in the program can call that routine. The routine is the last one of the file: a return whose delay
slot is the file's sixth byte from the end. It stands far from all other code, so only a word that holds its address
(in any of the three views of memory) could reach it; a word may stand at any even address.
usage: B2_CORPUS=... python3 -I tail_routine.py ID ..."""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'; BASE = 0x8c010000
for n in sys.argv[1:]:
    d = [x for x in os.listdir(root) if x.split('-')[0] == n][0]
    ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
    b = open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
    pool = BASE + len(b) - 6; last = pool - 2                    # the return; its delay slot is the pool's first halfword
    ret, slot, pad1, pad2 = struct.unpack_from('<4H', b, last - BASE)
    before = struct.unpack_from('<H', b, last - 4 - BASE)[0]     # the routine before it ends with a return and a filler
    code = b[:0x120000]
    near = [BASE + o for o in range(0, len(code) - 1, 2) if code[o + 1] >> 4 in (0xa, 0xb) and
            BASE + o + 4 + 2 * (((code[o] | code[o + 1] << 8) & 0xfff ^ 0x800) - 0x800) == last]
    words = lambda a: [BASE + o for o in range(0, len(b) - 3, 2)
                       if struct.unpack_from('<I', b, o)[0] in (a, a + 0x20000000, a - 0x80000000)]
    print('%s: the file ends at %08X, the pool starts at %08X' % (d, BASE + len(b), pool))
    print('  last routine %08X: return %s, two fillers %s, the routine before it is complete %s; words that name it: %s;'
          ' near branches to it: %s' % (last, ret == 0x000b, (pad1, pad2) == (9, 9), before == 0x000b,
                                        ' '.join('%08X' % x for x in words(last)) or 'none', len(near) or 'none'))
