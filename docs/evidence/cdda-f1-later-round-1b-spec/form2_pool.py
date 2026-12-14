# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: the second family-3 form's heap call record, derived in closed form
# from the end cell's word W in the file: R4 = (W|80000000)&~31 (MOV #-32 into R8 before), R5 = ((W&E0000000)|
# 0D000000) - 32 - R4 + (int16)C000; the call's delay slot adds 32 to R4.  Prints the record's begin and bytes.
# usage: python3 -I form2_pool.py 1ST_READ.BIN END_CELL(hex)
import sys
LOAD = 0x8C010000
data = open(sys.argv[1], 'rb').read(); cell = int(sys.argv[2], 16)
o = (cell & 0x1fffffff) - (LOAD & 0x1fffffff)
w = int.from_bytes(data[o:o + 4], 'little')
r4 = (w | 0x80000000) & 0xffffffe0
r5 = (((w & 0xe0000000) | 0x0d000000) - 32 - r4 + 0xffffc000) & 0xffffffff
print('end_cell %08x word %08x begin %08x bytes %08x end %08x file_bytes %d' % (cell, w, (r4 + 32) & 0xffffffff, r5, (r4 + 32 + r5) & 0xffffffff, len(data)))
