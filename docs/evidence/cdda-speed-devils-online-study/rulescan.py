#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Speed Devils Online study: how far the proposed layout rule reaches. It looks in each program for the rule's seven
instructions: JSR; MOV.L Rm,@Rn in its delay slot; MOV.L @(d,PC),R6; MOV.L @(d,PC),R5; MOV.L @(d,PC),Rt; JSR @Rt;
MOV #0,R4 (Rt R0 to R3), with a third literal that names a routine whose first four instructions save R14 to R11 (the
SDK's upper controller start-up). Reads the programs in place; prints ids, addresses and counts only.
usage: python3 -I rulescan.py PROGRAM..."""
import os, re, struct, sys
BASE = 0x8c010000
FORM = re.compile(rb'\x0b[\x40-\x4f][\x02\x12\x22\x32\x42\x52\x62\x72\x82\x92\xa2\xb2\xc2\xd2\xe2\xf2][\x20-\x2f]'
                  rb'.\xd6.\xd5.[\xd0-\xd3]\x0b[\x40-\x43]\x00\xe4', re.S)
def scan(b):
    out = []
    for m in FORM.finditer(b):
        c = m.start() + 10
        if m.start() & 1 or (b[c - 1] & 15) != (b[c + 1] & 15): continue
        def lit(s):
            a = ((BASE + s + 4) & ~3) + 4 * b[s] - BASE
            return struct.unpack_from('<I', b, a)[0] if 0 <= a <= len(b) - 4 else 0
        tx, rx, upper = lit(c - 6), lit(c - 4), lit(c - 2)
        u = (upper & 0x1fffffff) - (BASE & 0x1fffffff)
        if 0 <= u <= len(b) - 8 and struct.unpack_from('<4H', b, u) == (0x2fe6, 0x2fd6, 0x2fc6, 0x2fb6):
            out.append((BASE + c, upper, tx, rx))
    return out
read = hits = 0
for p in sys.argv[1:]:
    with open(p, 'rb') as f: b = f.read()
    read += 1; r = scan(b); hits += bool(r)
    for x in r: print('%s/%s (%d bytes): call %08X, upper %08X, send buffer %08X, receive buffer %08X' % ((os.path.basename(os.path.dirname(p)), os.path.basename(p), len(b)) + x))
print('programs read %d, with the form %d' % (read, hits))
