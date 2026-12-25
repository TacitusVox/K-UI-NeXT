# SPDX-License-Identifier: GPL-3.0-only
# Star Gladiator 2 / Plasma Sword: the values a design needs, read in place.
# For one program (and its IP.BIN): identity; the SDK start-up's pool
# computation, its end-word literal and that literal's loads, the padding
# after the start-up's last branch, the slot, the call and its return; every
# call of the start-up; the vertex-buffer set-up's call, its two size literals
# and their loads; the layout arithmetic before and after a raised pool and a
# smaller translucent list. Addresses, sizes and values only: no program bytes.
# usage: python3 -I rows4.py PROGRAM IP.BIN
import os, sys, struct, hashlib, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target

LEASE = 0x47000          # include/kui/native_dual_reader.h, the compact (CD music) lease
LEASE_HEADERS = 64       # the lease's and the placeholder's headers (vmu_native_stage_window.h)
CUT = 0x12000            # the translucent list's cut, in the size the game passes
RAM_END = 0x8d000000

data = open(sys.argv[1], 'rb').read()
ip = open(sys.argv[2], 'rb').read() if len(sys.argv) > 2 else None
img = Image(data); B = img.base; E = B + len(data)
H = lambda a: img.h16(a)
W = lambda a: img.h32(a)

def text(o, n):
    s = ip[o:o + n].decode('ascii', 'replace').rstrip(' ')
    return s

print('== identity')
print('bytes %d  CRC-32 %08X  SHA-256 %s' % (len(data), zlib.crc32(data) & 0xffffffff, hashlib.sha256(data).hexdigest()))
if ip:
    print('IP: product "%s"  version "%s"  area "%s"  IP.BIN SHA-256 %s' % (
        text(0x40, 10), text(0x4a, 6), ip[0x30:0x38].decode('ascii', 'replace'), hashlib.sha256(ip).hexdigest()))
print('load %08x..%08x' % (B, E))

# every PC-relative long load, by its literal's address; every branch target
loads = {}
for o in range(0, len(data) - 1, 2):
    op = struct.unpack_from('<H', data, o)[0]
    t = op >> 12
    if t == 0xd or t == 0x9 or (t == 0xc and ((op >> 8) & 15) == 7):
        loads.setdefault(lit_addr(B + o, op), []).append(B + o)
words = {}
for o in range(0, len(data) - 3, 4):
    words.setdefault(struct.unpack_from('<I', data, o)[0], []).append(B + o)
def named(a):
    """PC-relative loads of literal words equal to a (P1 alias)."""
    return sorted(l for w in words.get(a, []) for l in loads.get(w, []))

# the start-up's pool computation: and r14,r0; sub r0,r5; mov r0,r4;
# mov.l r0,@(12,r15); add #-32,r5; jsr @r2; add #32,r4
seq = bytes.fromhex('e9200835036403 1fe0750b422074'.replace(' ', ''))
hits = []
o = data.find(seq)
while o >= 0:
    if not o & 1: hits.append(B + o)
    o = data.find(seq, o + 1)
print('== start-up (pool computation found at %s)' % ' '.join('%08x' % h for h in hits))
assert len(hits) == 1
h = hits[0]
load = h - 2; call = h + 10; ret = call + 4
assert H(load) >> 8 == 0xd2
slot = lit_addr(load, H(load)); init = W(slot)
print('slot load %08x (mov.l @(...),r2), slot %08x -> initializer %08x' % (load, slot, init))
print('call %08x (jsr @r2), delay %04x, return %08x' % (call, H(call + 2), ret))
print('the five instructions between load and jsr: %s' % ' '.join('%04x' % H(load + 2 + 2 * i) for i in range(5)))
# the end word's literal: a long literal loaded in the 0x30 bytes before, whose value is a data address
endlit = None
for pc in range(h - 0x30, h, 2):
    op = H(pc)
    if op >> 12 == 0xd:
        la = lit_addr(pc, op); v = W(la)
        if B <= v < 0x8c800000 and v != init:
            endlit = la; endword = v
assert endlit
end_loads = loads.get(endlit, [])
v0 = W(endword)
b0 = ((v0 | 0x80000000) & ~31 & 0xffffffff) + 32
print('end word %08x = %08x (literal %08x, loaded at %s)' % (endword, v0, endlit, ' '.join('%08x' % x for x in end_loads)))
print('end word read by code at: %s' % ' '.join('%08x' % x for x in named(endword)))
print('pool today: %08x + %#x (to %08x); program bytes at or above its start: %d' % (
    b0, RAM_END - b0, RAM_END, max(0, E - b0)))
# function start: the nearest earlier 'mov.l r14,@-r15' that some literal names
f = h
while f > h - 0x200 and not (H(f) == 0x2fe6 and named(f)): f -= 2
print('start-up function %08x; named (loaded) at %s' % (f, ' '.join('%08x' % x for x in named(f))))
for c in named(f):
    j = next((pc for pc in range(c, c + 12, 2) if (H(pc) & 0xf0ff) == 0x400b), None)
    print('  call of the start-up: load %08x, jsr %s' % (c, ('%08x' % j) if j else '-'))
# the padding after the start-up's last 'bra; nop' and before its literal pool
pad = None
for pc in range(ret, ret + 0x100, 2):
    if H(pc) >> 12 == 0xa and H(pc + 2) == 0x0009 and H(pc + 4) == 0x0900:
        a = pc + 4; b = a
        while H(b) == 0x0900: b += 2
        pad = (a, b); break
assert pad
refs_in = [x for x in range(pad[0], pad[1], 2) if loads.get(x) or words.get(x)]
br_in = []
for o in range(0, len(data) - 1, 2):
    t = branch_target(img, B + o)
    if t is not None and pad[0] <= t < pad[1]: br_in.append(B + o)
print('padding %08x..%08x (%d halfwords 0x0900); loads or words naming it: %d; branches into it: %d' % (
    pad[0], pad[1], (pad[1] - pad[0]) // 2, len(refs_in), len(br_in)))
wa = (pad[0] + 3) & ~3
assert wa + 4 <= pad[1]
R = (E + 31) & ~31
V = R - 32
b1 = ((V | 0x80000000) & ~31 & 0xffffffff) + 32
n1 = (((V & 0xe0000000) | 0x0d000000) - ((V | 0x80000000) & ~31 & 0xffffffff) - 32) & 0xffffffff
print('raise: new word at %08x = %08x; literal %08x: %08x -> %08x' % (wa, V, endlit, endword, wa))
print('raise: the start-up then computes %08x + %#x (%d bytes; program ends %08x)' % (b1, n1, n1, E))
assert b1 == R and b1 + n1 == RAM_END
print('memory-fit edits (offset, expected, new):')
for a, new in ((wa, V), (endlit, wa)):
    for k in (0, 2):
        print('  {0x%06x, 0x%04x, 0x%04x},' % (a + k - B, H(a + k), (new >> (16 * (k // 2))) & 0xffff))

# the vertex-buffer set-up: its request alloc(4*sum + 0x160)
req = []
o = data.find(bytes.fromhex('08440b423c34'))
while o >= 0:
    if not o & 1: req.append(B + o)
    o = data.find(bytes.fromhex('08440b423c34'), o + 1)
print('== vertex buffer')
for r in req:
    r3 = r2 = None
    for pc in range(r - 8, r, 2):
        op = H(pc)
        if op >> 8 == 0x93: r3 = H(lit_addr(pc, op))
        if op >> 8 == 0xd2: r2 = W(lit_addr(pc, op))
    if r3 != 0x160: continue
    g = r
    while g > r - 0x400 and not (H(g) == 0x2fe6 and named(g)): g -= 2
    print('request at %08x: allocator %08x (4 * sum + 0x160); set-up %08x' % (r + 2, r2, g))
    for c in named(g):
        j = next((pc for pc in range(c, c + 12, 2) if (H(pc) & 0xf0ff) == 0x400b), None)
        regs = {}
        for pc in range(c - 0x18, (j or c) + 4, 2):
            op = H(pc)
            if op >> 12 == 0xd: regs[(op >> 8) & 15] = (W(lit_addr(pc, op)), lit_addr(pc, op), pc)
            elif op >> 12 == 0x9: regs[(op >> 8) & 15] = (H(lit_addr(pc, op)), lit_addr(pc, op), pc)
            elif op >> 12 == 0xe:
                x = op & 0xff; regs[(op >> 8) & 15] = ((x - 256 if x & 0x80 else x) & 0xffffffff, None, pc)
        r4 = regs.get(4); r6 = regs.get(6)
        desc = lambda t: ('%#x (literal %08x, loaded at %s)' % (t[0], t[1], ' '.join('%08x' % x for x in loads.get(t[1], [])))
                          if t and t[1] else ('%#x' % t[0] if t else '?'))
        print('  set-up called at %08x: r4 (opaque list) %s; r6 (translucent list) %s' % (j or c, desc(r4), desc(r6)))
        big = r4 and r6 and r4[1] and r6[1] and r6[0] == 0x177000
        if big:
            others = [H(pc) for pc in range(c - 0x18, j + 4, 2)]
            zero = all(x in others for x in (0xe200, 0x6723, 0x2f26, 0x6523))
            print('  the other three sizes (r5, r7, the stacked fifth): %s' % ('0 (mov #0,r2; mov r2,r7; push r2; mov r2,r5)' if zero else 'not 0'))
            op_, tp = r4[0], r6[0]
            def block(n): return ((n + 31) // 32 + 1) * 32
            q0 = 4 * (op_ + tp) + 0x160; q1 = 4 * (op_ + tp - CUT) + 0x160
            s0 = RAM_END - block(q0); s1 = RAM_END - block(q1)
            print('  today: request %d bytes, block %d, placed at %08x; room above the program: %d bytes' % (q0, block(q0), s0, s0 - R))
            print('  with the pool raised to %08x and the lease (%#x + %d) at its bottom: room %d bytes (short by %d)' % (
                R, LEASE, LEASE_HEADERS, s0 - R - LEASE - LEASE_HEADERS, max(0, LEASE + LEASE_HEADERS - (s0 - R))))
            print('  translucent list %#x -> %#x: request %d, block %d, placed at %08x; room beside the lease %d bytes (%+d against today)' % (
                tp, tp - CUT, q1, block(q1), s1, s1 - R - LEASE - LEASE_HEADERS, (s1 - R - LEASE - LEASE_HEADERS) - (s0 - R)))
            print('  memory-fit edits (offset, expected, new):')
            for k in (0, 2):
                print('    {0x%06x, 0x%04x, 0x%04x},' % (r6[1] + k - B, H(r6[1] + k), ((tp - CUT) >> (16 * (k // 2))) & 0xffff))
