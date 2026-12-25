# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: the pool each program's second call names, worked out from the file as its second
routine works it out, against K-UI's record (outputs/compare-proto-bit24.txt). Each routine reads the program's
end from one cell, then: base = (word | 80000000) & ~31; end = (word & E0000000) | 0D000000; R4 = base + 32 and
R5 = end - base - 32 at the call (Rippin' Riders and Snow Surfers add the 32 to R4 in the JSR's delay slot; Spec
Ops II before it). The cell's other references (the start-up call and the start code's bss clear) only read it.
Run with python3 -I from outside the corpus folder; prints addresses only.
usage: python3 -I pool2.py PROGRAM rr|ss|so"""
import struct, sys
CELLS = {'rr': (0x8c15619c, 0x8C1EAB20, 14767328), 'ss': (0x8c15655c, 0x8C1EAEE0, 14766368),
         'so': (0x8c0f7d9c, 0x8C54FCA0, 11207520)}
d = open(sys.argv[1], 'rb').read(); base_address = 0x8c010000
cell, begin, nbytes = CELLS[sys.argv[2]]
w = struct.unpack_from('<I', d, cell - base_address)[0]
base = (w | 0x80000000) & ~31 & 0xffffffff; end = (w & 0xE0000000) | 0x0D000000
r4, r5 = base + 32, (end - base - 32) & 0xffffffff
print('%s: cell %08X holds %08X; second call R4 %08X R5 %08X (%d); record %08X %d: %s' % (
    sys.argv[2], cell, w, r4, r5, r5, begin, nbytes, r4 == begin and r5 == nbytes))
