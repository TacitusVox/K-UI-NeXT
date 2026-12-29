#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What a routine can reach by direct calls, and which hardware registers the
routines it reaches name.

  reach.py PROGRAM ENTRY[,ENTRY...] [LEAVE_OUT[,...]]

Follows every branch from each entry; a call through a register counts when
the register was loaded from a literal or moved from one that was. Calls
through a table or a stored pointer cannot be followed: their number is
printed. Prints addresses and counts only."""
import struct, sys
BASE = 0x8C010000
d = open(sys.argv[1], 'rb').read(); n = len(d)
H = struct.unpack('<%dH' % (n // 2), d[:n // 2 * 2])
W = struct.unpack('<%dI' % (n // 4), d[:n // 4 * 4])
entries = [int(x, 16) for x in sys.argv[2].split(',')]
leave = {int(x, 16) for x in sys.argv[3].split(',')} if len(sys.argv) > 3 else set()
KINDS = [(0xFFD80000, 0x30, 'timer'), (0xFFD00000, 0x10, 'interrupt level'), (0xFFE80000, 0x24, 'serial port'),
         (0xFFE00000, 0x20, 'serial port 1'), (0xFFA00000, 0x44, 'DMA controller'), (0xA05F6900, 0x60, 'interrupt table'),
         (0xA05F6C00, 0x100, 'controller bus'), (0xA05F7800, 0x100, 'sound bus'), (0xA0700000, 0x10000, 'sound chip'),
         (0xA05F7000, 0x100, 'disc drive'), (0xA05F7400, 0x100, 'disc drive'), (0xA05F8000, 0x2000, 'graphics chip')]
def kind(v):
    p = v & 0x1FFFFFFF
    for b, k, name in KINDS:
        q = b & 0x1FFFFFFF if b < 0xE0000000 else None
        if (q is not None and v < 0xE0000000 and q <= p < q + k) or (q is None and b <= v < b + k): return name
def lit(i): return ((2 * i + 4) & ~3) // 4 + (H[i] & 255)
def scan(entry):
    calls, regs, blind, seen, work = set(), {}, 0, set(), [((entry - BASE) // 2, {})]
    while work:
        i, r = work.pop()
        while 0 <= i < len(H) and i not in seen:
            seen.add(i); o = H[i]; top = o >> 12; rn = o >> 8 & 15; rm = o >> 4 & 15; a = BASE + 2 * i
            def slot():
                q = H[i + 1]; seen.add(i + 1)
                if q >> 12 == 0xD and lit(i + 1) < len(W):
                    v = W[lit(i + 1)]; k = kind(v)
                    if k: regs.setdefault((k, v), a + 2)
                    r[q >> 8 & 15] = v
                elif q >> 12 in (0x7, 0xE, 0x9, 0xC) or q & 0xF00F in (0x6003, 0x6002, 0x300C): r.pop(q >> 8 & 15, None)
            if top == 0xD:
                if lit(i) < len(W):
                    v = W[lit(i)]; r[rn] = v; k = kind(v)
                    if k: regs.setdefault((k, v), a)
            elif o & 0xF00F == 0x6003: r[rn] = r.get(rm)
            elif top in (0x7, 0xE, 0x9): r.pop(rn, None)
            elif top == 0x6 or o & 0xF00F in (0x300C, 0x3008, 0x000C, 0x000D, 0x000E) or top == 5: r.pop(rn, None)
            elif top == 0x8 and (o >> 8 & 15) in (9, 0xB, 0xD, 0xF):
                k = o & 255; k -= 256 if k & 128 else 0
                if (o >> 8 & 15) >= 0xD: slot()
                work.append((i + 2 + k, dict(r)))
            elif top in (0xA, 0xB):
                k = o & 0xFFF; k -= 0x1000 if k & 0x800 else 0; t = i + 2 + k; slot()
                if top == 0xB: calls.add(BASE + 2 * t); [r.pop(x, None) for x in range(8)]; i += 2; continue
                i = t; continue
            elif o & 0xF0FF in (0x400B, 0x402B):
                v = r.get(rn); slot()
                if v is not None and BASE <= v < BASE + n: calls.add(v)
                else: blind += 1
                if o & 0xF0FF == 0x402B: break
                [r.pop(x, None) for x in range(8)]; i += 2; continue
            elif o & 0xF0FF in (0x0003, 0x0023):
                slot(); blind += 1
                if o & 0xF0FF == 0x0023: break
                i += 2; continue
            elif o in (0x000B, 0x002B): slot(); break
            i += 1
    return calls, regs, blind
done, work, by, blind = {}, [(e, e) for e in entries], {}, 0
while work:
    e, parent = work.pop()
    if e in done or e in leave: continue
    done[e] = parent; c, g, b = scan(e); blind += b
    for k in g: by.setdefault(k, []).append(e)
    work += [(x, e) for x in c]
print('reached', len(done), 'routines from', len(entries), 'entries;', blind, 'calls or jumps not followed')
for (k, v), who in sorted(by.items()):
    path = []; x = who[0]
    while x not in entries: path.append('%08X' % x); x = done[x]
    print('  %-16s %08X named in %d: %s' % (k, v, len(who), ' < '.join(path + ['%08X' % x])))
