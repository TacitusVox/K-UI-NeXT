# SPDX-License-Identifier: GPL-3.0-only
# For one program: every code site that loads the SDK allocator's allocate
# entry (the one the vertex-buffer request calls), with the constant size
# loaded into R4 just before the call where there is one. Addresses and values
# only. usage: python3 -I heapusers.py PROGRAM
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr
data = open(sys.argv[1], 'rb').read()
img = Image(data); B = img.base; H = img.h16; W = img.h32
loads = {}
for o in range(0, len(data) - 1, 2):
    op = struct.unpack_from('<H', data, o)[0]
    if op >> 12 == 0xd: loads.setdefault(lit_addr(B + o, op), []).append(B + o)
words = {}
for o in range(0, len(data) - 3, 4):
    words.setdefault(struct.unpack_from('<I', data, o)[0] & 0x1fffffff, []).append(B + o)
alloc = None
o = data.find(bytes.fromhex('08440b423c34'))
while o >= 0 and alloc is None:
    r = B + o; r3 = r2 = None
    for pc in range(r - 8, r, 2):
        if H(pc) >> 8 == 0x93: r3 = H(lit_addr(pc, H(pc)))
        if H(pc) >> 8 == 0xd2: r2 = W(lit_addr(pc, H(pc)))
    if not o & 1 and r3 == 0x160: alloc = r2
    else: o = data.find(bytes.fromhex('08440b423c34'), o + 1)
entries = [alloc]
if H(alloc) >> 12 == 0xa and H(alloc + 2) == 0x0009:   # bra to the entry proper; nop
    from sh4 import branch_target
    entries.append(branch_target(img, alloc))
print('allocate entry %s (the vertex-buffer request at %08x calls the first)' % (
    ' and '.join('%08x' % e for e in entries), r + 2))
sites = sorted(l for e in entries for w in words.get(e & 0x1fffffff, []) for l in loads.get(w, []))
print('code sites that load it: %d' % len(sites))
for s in sites:
    reg = (H(s) >> 8) & 15
    j = next((pc for pc in range(s + 2, s + 24, 2) if H(pc) == (0x400b | reg << 8)), None)
    size = None
    if j:
        for pc in range(j - 16, j + 4, 2):
            op = H(pc)
            if op >> 8 == 0xe4: size = op & 0xff
            elif op >> 8 == 0xd4: size = W(lit_addr(pc, op))
            elif op >> 8 == 0x94: size = H(lit_addr(pc, op))
    print('  load %08x (%08x), jsr %s, R4 %s' % (s, W(lit_addr(s, H(s))), ('%08x' % j) if j else '-',
          ('constant %#x' % size) if size is not None else 'computed'))
