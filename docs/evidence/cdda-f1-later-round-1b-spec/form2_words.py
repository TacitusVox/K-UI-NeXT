# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b (option C) study: print the start-up head of a program at a given address
# (load 8C010000) as halfwords with offsets, decode each PC-relative MOV.L/MOV.W to its literal, and, for the
# second family-3 form, derive the heap call's pool from the end cell's word in the file.
# Its output holds the program's instruction words: it is read on the screen only and never kept (the evidence
# keeps this script, not its output; the spec quotes a few words by hand in 3.1 and 3.2).
# usage: python3 -I form2_words.py 1ST_READ.BIN START(hex) [BYTES(hex, default a4)]
import sys
LOAD = 0x8C010000
data = open(sys.argv[1], 'rb').read()
s = int(sys.argv[2], 16); n = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0xa4
def u16(a): o = a - LOAD; return data[o] | data[o + 1] << 8
def u32(a): return u16(a) | u16(a + 2) << 16
for off in range(0, n, 2):
    a = s + off; op = u16(a); note = ''
    if op & 0xf000 == 0xd000:
        lit = ((a + 4) & ~3) + 4 * (op & 255); note = 'mov.l R%d <- [%08x] = %08x' % ((op >> 8) & 15, lit, u32(lit))
    elif op & 0xf000 == 0x9000:
        lit = a + 4 + 2 * (op & 255); note = 'mov.w R%d <- [%08x] = %04x' % ((op >> 8) & 15, lit, u16(lit))
    print('+%02x %08x %04x %s' % (off, a, op, note))
