# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I -B layout.py PROGRAM
# The program's memory layout as its own start-up code (crt0) sets it: the
# entry's jump to the code, crt0's jump, and every region word crt0 loads
# (a PC-relative long load whose literal names a word in the program that
# holds a main RAM address). Then, between consecutive region addresses
# inside the program, how many bytes the file holds there and how many of
# them are non-zero. Prints addresses, sizes and counts only.
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr
data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base; end = B + len(data)
def jump(at, reach):
    for pc in range(at, at + reach, 2):
        op = img.h16(pc)
        if op >> 8 == 0xd0 and img.h16(pc + 2) == 0x402b:
            return pc, img.h32(lit_addr(pc, op))
    return None, None
pc, code = jump(B, 0x40)
print('entry %08x jumps at %08x to %08x (the code)' % (B, pc, code))
pc2, crt0 = jump(code, 4)
if crt0 is None:
    crt0 = code
else:
    print('the code jumps at %08x to %08x (crt0)' % (pc2, crt0))
words = {}
pc = crt0
while pc < end - 2:
    op = img.h16(pc)
    if op >> 12 == 0xd:
        v = img.h32(lit_addr(pc, op))
        if B <= v <= end - 4:
            w = img.h32(v)
            if (w & 0xff000000) == 0x8c000000:
                words[v] = w
    if op == 0x000b:
        break
    pc += 2
print('crt0 %08x..%08x loads %d region words:' % (crt0, pc + 4, len(words)))
for v in sorted(words):
    print('  word at %08x = %08x' % (v, words[v]))
marks = sorted({w for w in words.values() if B <= w <= end})
for a, b in zip(marks, marks[1:]):
    span = data[a - B:b - B]
    nz = sum(1 for x in span if x)
    print('  %08x..%08x: %d bytes in the file, %d non-zero' % (a, b, len(span), nz))
