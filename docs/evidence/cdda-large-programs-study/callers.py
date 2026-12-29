# SPDX-License-Identifier: GPL-3.0-only
"""Who calls a routine: each PC-relative load of a word that names it and the jsr/jmp that uses that register, and each
bsr/bra that reaches it, with R4 where a constant is put in it just before the call. One-instruction forwarders
(bra ENTRY; nop) of the routine count as the routine. Addresses and values only.
usage: B2_CORPUS=... python3 -I callers.py ID ADDR[,ADDR...] [NAME]"""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), os.environ.get('SH4_DIR', '../cdda-sg2-plasma-study')))
from sh4 import Image, lit_addr, branch_target
d = [x for x in os.listdir(root) if x.split('-')[0] == sys.argv[1]][0]
ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
data = open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
img = Image(data); B = img.base; H = img.h16; W = img.h32
code_end = min(len(data), 0x140000)
entries = {int(a, 16) for a in sys.argv[2].split(',')}
hw = struct.unpack_from('<%dH' % (code_end // 2), data, 0)
bra = {}
for i, op in enumerate(hw):
    if op >> 12 in (0xa, 0xb):
        d12 = op & 0xfff; d12 -= 4096 if d12 & 0x800 else 0
        bra.setdefault(B + 2 * i + 4 + 2 * d12, []).append((B + 2 * i, op >> 12))
fwd = set()
for e in list(entries):
    for at, k in bra.get(e, []):
        if k == 0xa and H(at + 2) == 0x0009 and at not in entries:
            fwd.add(at)
all_ = entries | fwd
words = {}
for o in range(0, code_end - 3, 4):
    words.setdefault(struct.unpack_from('<I', data, o)[0] & 0x1fffffff, []).append(B + o)
loads = {}
for i, op in enumerate(hw):
    if op >> 12 == 0xd: loads.setdefault(lit_addr(B + 2 * i, op), []).append(B + 2 * i)
def r4(j):
    v = None
    for pc in range(j - 24, j + 4, 2):
        op = H(pc)
        if op is None: continue
        if op >> 8 == 0xe4: v = '%#x' % ((op & 0xff) - (256 if op & 0x80 else 0))
        elif op >> 8 == 0xd4: v = '%#x' % W(lit_addr(pc, op))
        elif op >> 8 == 0x94: v = '%#x' % H(lit_addr(pc, op))
        elif op & 0xf00f in (0x6003, 0x6002, 0x6000, 0x6001, 0x600c, 0x600d) and (op >> 8) & 15 == 4: v = 'computed'
        elif op >> 12 == 5 and (op >> 8) & 15 == 4: v = 'computed'
        elif op >> 12 in (3, 7) and (op >> 8) & 15 == 4 and v: v += ' then changed'
        elif op & 0xf0ff in (0x4408 & 0xf0ff, 0x4418 & 0xf0ff, 0x4428 & 0xf0ff) and (op >> 8) & 15 == 4 and v: v += ' then shifted'
    return v
out = []
for e in sorted(all_):
    for w in words.get(e & 0x1fffffff, []):
        ls = loads.get(w, [])
        if not ls: out.append((w, 'word %08x names %08x and no code loads it' % (w, e))); continue
        for l in ls:
            reg = (H(l) >> 8) & 15; j = None
            for pc in range(l + 2, l + 200, 2):
                op = H(pc)
                if op in (0x400b | reg << 8, 0x402b | reg << 8): j = pc; break
                if op >> 12 == 0xd and (op >> 8) & 15 == reg: break
            out.append((j or l, 'load %08x %s R4 %s' % (l, ('jsr %08x' % j) if j else 'no jsr found', r4(j) if j else '-')))
    for at, k in bra.get(e, []):
        if at in fwd: continue
        out.append((at, '%s %08x R4 %s' % ('bsr' if k == 0xb else 'bra', at, r4(at))))
print('%s: %s %s; forwarders %s; %d sites' % (d, ' '.join(sys.argv[3:]), ' '.join('%08x' % e for e in sorted(entries)),
      ' '.join('%08x' % e for e in sorted(fwd)) or 'none', len(out)))
for _, t in sorted(out): print('  ' + t)
