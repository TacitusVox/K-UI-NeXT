# SPDX-License-Identifier: GPL-3.0-only
# sound.py PROGRAM: the sound library's functions, found by their own error
# texts, and every place outside the library that calls them.
# Prints addresses only.
import re, struct, sys
P = sys.argv[1]
B = open(P, 'rb').read(); BASE = 0x8c010000
hw = lambda a: struct.unpack_from('<H', B, a - BASE)[0]
u = lambda a: struct.unpack_from('<I', B, a - BASE)[0]
END = BASE + len(B)
CODE_END = 0x8c0cc000
loads = {}
for a in range(BASE, CODE_END, 2):
    w = hw(a)
    if w >> 12 == 0xd:
        t = ((a + 4) & ~3) + 4 * (w & 0xff)
        if t + 4 <= END:
            loads.setdefault(u(t), []).append((a, (w >> 8) & 15))
bsr = {}
for a in range(BASE, CODE_END, 2):
    w = hw(a)
    if w >> 12 in (0xa, 0xb):
        d = w & 0xfff
        d -= 0x1000 if d & 0x800 else 0
        bsr.setdefault(a + 4 + 2 * d, []).append((a, 'bsr' if w >> 12 == 0xb else 'bra'))
def start(a):
    # the function's first instruction: after the previous RTS and its delay
    # slot, skipping a literal pool by looking for the first PR/register push
    b = a
    while b > BASE:
        if hw(b) == 0x000b or (hw(b) & 0xf0ff) == 0x402b:
            b += 4
            break
        b -= 2
    for c in range(b, a + 2, 2):
        w = hw(c)
        if w == 0x4f22 or (w & 0xff0f) == 0x2f06:
            return c
    return b
names = {}
for m in re.finditer(rb'(ac[A-Z][A-Za-z]+) - ', B):
    n = m.group(1).decode(); t = BASE + m.start()
    for a, r in loads.get(t, []):
        names.setdefault(start(a), set()).add(n)
lib = sorted(names)
lo, hi = min(lib), max(lib) + 0x400
print('library functions with texts: %d, %08X..%08X' % (len(lib), lo, hi))
for f in lib:
    c = [(a, 'load') for a, r in loads.get(f, [])] + bsr.get(f, [])
    out = sorted('%08X' % a for a, k in c if not lo <= a < hi)
    ins = len(c) - len(out)
    print('%08X %-34s outside %d %s inside %d' % (f, '/'.join(sorted(names[f])), len(out), ' '.join(out), ins))
# G2 DMA: the reader feeds its music ring only while no G2 DMA channel is on (toy_cdda_output.c, bus_begin). Can this program
# turn one on? Who names or branches to each step below: words that hold its address, and relative branches outside literals.
words = set()
for a in range(BASE, 0x8c0d5000, 2):
    k = hw(a)
    if k >> 12 == 0xd: t = (a & ~3) + 4 + (k & 255) * 4; words.update((t, t + 2))
    elif k >> 12 == 0x9: words.add(a + 4 + 2 * (k & 255))
def reached(t):
    out = ['%08X' % (BASE + o) for o in range(0, len(B) - 3, 4) if struct.unpack_from('<I', B, o)[0] == t]
    for a in range(BASE, 0x8c0d5000, 2):
        k = hw(a)
        if a in words: continue
        if k >> 12 in (0xa, 0xb): d = (k & 0xfff) - ((k & 0x800) << 1)
        elif k >> 8 in (0x89, 0x8b, 0x8d, 0x8f): d = (k & 0xff) - ((k & 0x80) << 1)
        else: continue
        if a + 4 + 2 * d == t: out.append('%08X' % a)
    return ' '.join(out) or 'nothing'
def loaded(t):
    return ' '.join('%08X' % a for a in range(t - 0x402 & ~1, t, 2) if a >= BASE and hw(a) >> 12 == 0xd
                    and (a & ~3) + 4 + (hw(a) & 255) * 4 == t) or 'nothing'
print('G2 DMA: each step, and the words or branches that lead to it')
for t, what in ((0x8c0d4504, "writes a channel's enable and start registers (8C0D4500 leads only here)"),
                (0x8c0d4500, 'the same function, by its other entry'),
                (0x8c0d39fc, 'the sd (MANATEE) library, a transfer: the one caller'),
                (0x8c0c829c, 'the sd library, set-up: opens the channel that a transfer needs'),
                (0x8c0b83f4, 'its outer function (8C0B8418 is its own, for an error report)'),
                (0x8c05f236, "the game's loader of MANATEE.DRV and a sound bank: calls the set-up")):
    print('  %08X %-72s <- %s' % (t, what, reached(t)))
print('  named only by 8C0C7EAC and 8C0D4CB8 besides itself, both inside the sd library: 8C0D39FC')
for t, what in ((0x8c09fd7c, "the pointer to the name MANATEE.DRV"), (0x8c09fd80, "the pointer to that bank's name"), (0x8c05ff0c, 'the pointer to the name AUDIO64.DRV')):
    print('  %08X %-72s loaded at %s' % (t, what, loaded(t)))
pairs = {u(a): u(a + 4) for a in range(0x8c0d5540, 0x8c0d5760, 8)}
print('  the start-up table of registers writes to the enable and start registers: ' + ' '.join('%08X=%X' % (r, pairs[r])
      for c in range(3) for r in (0xa05f7814 + 32 * c, 0xa05f7818 + 32 * c)))
print('the event interrupt: handler %08X, installed at 8C05FDA0; for each event it calls %08X, the stop-one routine' % (u(0x8c05fe18), u(0x8c05fe20)))
