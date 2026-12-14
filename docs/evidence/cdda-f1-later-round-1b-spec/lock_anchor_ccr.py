# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: each lock-store anchor in a program (6122 xxxx 218B 2212: read the lock cell's
# word, OR A0000000, store it back) and every MOV.W @(disp,PC),R4 in the next 0x40 bytes with its literal, the
# argument the start-up passes to its cache set-up routine (written to CCR). Prints addresses, offsets and that
# constant only.
# usage: python3 -I lock_anchor_ccr.py 1ST_READ.BIN
import sys
p = open(sys.argv[1], 'rb').read(); base = 0x8C010000
def u16(o): return p[o] | p[o + 1] << 8
for o in range(0, len(p) - 8, 2):
    if u16(o) == 0x6122 and u16(o + 4) == 0x218b and u16(o + 6) == 0x2212:
        out = []
        for q in range(o, o + 0x40, 2):
            op = u16(q)
            if (op & 0xff00) == 0x9400:
                a = q + 4 + 2 * (op & 255); out.append('+%02x r4=%04x' % (q - o, u16(a)))
        print('anchor %08x %s' % (base + o, ' '.join(out) or '-'))
