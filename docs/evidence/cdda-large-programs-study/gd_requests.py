# SPDX-License-Identifier: GPL-3.0-only
"""The disc commands a program can send: the library's stub for system call 0 (request a command), each place that
reaches it, and the command number put in R4 before it. Then, for the CD music commands, who calls the library routine
that holds the request. Addresses and numbers only.
usage: B2_CORPUS=... python3 -I gd_requests.py ID"""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), os.environ.get('SH4_DIR', '../cdda-sg2-plasma-study')))
from sh4 import Image, lit_addr
d = [x for x in os.listdir(root) if x.split('-')[0] == sys.argv[1]][0]
ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
data = open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
img = Image(data); B = img.base; H = img.h16; W = img.h32
end = min(len(data), 0x140000)
hw = struct.unpack_from('<%dH' % (end // 2), data, 0)
lit = {}
for i, op in enumerate(hw):
    if op >> 12 == 0xd:
        a = lit_addr(B + 2 * i, op)
        if img.inside(a, 4): lit.setdefault(W(a) & 0x1fffffff, []).append((B + 2 * i, (op >> 8) & 15))
bsr = {}
for i, op in enumerate(hw):
    if op >> 12 in (0xa, 0xb):
        x = op & 0xfff; x -= 4096 if x & 0x800 else 0
        bsr.setdefault(B + 2 * i + 4 + 2 * x, []).append((B + 2 * i, op >> 12))
NAMES = {16: 'PIOREAD', 17: 'DMAREAD', 18: 'GETTOC', 19: 'GETTOC2', 20: 'PLAY tracks', 21: 'PLAY sectors', 22: 'PAUSE', 23: 'RELEASE',
         24: 'INIT', 25: 'READ ABORT?', 27: 'SEEK', 28: 'DMA stream', 30: 'REQ MODE', 31: 'SET MODE', 33: 'STOP', 34: 'GETSCD', 35: 'GETSES',
         36: 'REQ STAT', 37: 'PIO stream', 38: 'DMA stream', 40: 'GET VERSION'}
def entry(pc):
    """the first instruction of the routine that holds pc: after the previous RTS/JMP/BRA slot"""
    a = pc
    while a > B + 4:
        if H(a - 4) == 0x000b or (H(a - 4) & 0xf0ff) == 0x402b or H(a - 4) >> 12 == 0xa: return a
        a -= 2
    return a
stubs = {}
for pc, reg in lit.get(0x0c0000bc, []):
    fn = r6 = None
    for q in range(pc - 8, pc + 10, 2):
        op = H(q)
        if op is None: continue
        if op >> 8 == 0xe7: fn = op & 0xff; first = q
        elif op >> 8 == 0xd7: fn = W(lit_addr(q, op)); first = q
        elif op >> 8 == 0xe6: r6 = op & 0xff; six = q
        else: continue
        if fn is not None and (r6 is not None or q > pc): break
    if fn is not None and fn < 64 and r6 != 0xff: stubs.setdefault(fn, min(first, pc, six if r6 is not None else pc))
print('%s: system-call stubs %s' % (d, ' '.join('%d:%08x' % (k, stubs[k]) for k in sorted(stubs))))
def callers(a):
    out = []
    for back in (0, 2, 4):
        for pc, reg in lit.get((a - back) & 0x1fffffff, []): out.append((pc, 'load', reg))
        for pc, k in bsr.get(a - back, []): out.append((pc, 'bsr' if k == 0xb else 'bra', None))
    return sorted(set(out))
def uses(pc, kind, reg):
    if kind != 'load': return pc
    for q in range(pc + 2, pc + 120, 2):
        op = H(q)
        if op in (0x400b | reg << 8, 0x402b | reg << 8): return q
    return None
req = min(stubs.get(0, 1 << 40), 1 << 40)
found = []
for pc, kind, reg in callers(req):
    j = uses(pc, kind, reg)
    if j is None: print('  %08x loads it and no call found' % pc); continue
    cmd = None
    for q in range(j + 2, j - 60, -2):
        op = H(q)
        if op is not None and op >> 8 == 0xe4: cmd = op & 0xff; break
        if op is not None and op >> 8 == 0x94: cmd = H(lit_addr(q, op)); break
        if op is not None and (op & 0xff00) in (0x6400,): cmd = 'computed'; break
    found.append((cmd, j, entry(pc)))
for cmd, j, e in sorted(found, key=lambda t: (str(t[0]), t[1])):
    print('  command %s %-13s requested at %08x in the routine at %08x' % (cmd, NAMES.get(cmd, ''), j, e))
    if cmd in (20, 21, 22, 23, 33):
        for pc, kind, reg in callers(e): print('      reached from %08x (%s)' % (pc, kind))
