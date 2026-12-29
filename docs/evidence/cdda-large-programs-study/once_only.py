# SPDX-License-Identifier: GPL-3.0-only
"""What each program does once and could do again: who reaches its start-up routine, who loads the sound driver's file,
and (the four that hold that library) who starts another program from the disc. Calls through a literal, near calls and
plain words that name a routine are followed upwards, one routine at a time. Addresses only.
usage: B2_CORPUS=... python3 -I once_only.py"""
import os, struct, sys
root = os.environ['B2_CORPUS'] + '/games'
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), os.environ.get('SH4_DIR', '../cdda-sg2-plasma-study')))
from sh4 import lit_addr
B = 0x8c010000
class Program:
    def __init__(self, i):
        self.name = [x for x in os.listdir(root) if x.split('-')[0] == str(i)][0]
        ip = open('%s/%s/IP.BIN' % (root, self.name), 'rb').read()
        d = self.data = open('%s/%s/%s' % (root, self.name, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
        self.end = min(len(d), 0x140000)                         # after it there are zeros only (programs.txt)
        self.h = struct.unpack('<%dH' % (self.end // 2), d[:self.end])
        self.loads, self.calls, self.jumps, self.words, self.lits = {}, {}, {}, {}, set()
        for k, op in enumerate(self.h):
            a = B + 2 * k
            if a in self.lits: continue                          # a load names a later place, so its literal is known here
            if op >> 12 == 0xd: l = lit_addr(a, op); self.loads.setdefault(l, []).append(a); self.lits.update((l, l + 2))
            elif op >> 12 == 9: self.lits.add(a + 4 + 2 * (op & 0xff))
            elif op >> 12 in (0xa, 0xb):
                x = op & 0xfff; t = a + 4 + 2 * (x - 0x1000 if x & 0x800 else x)
                (self.jumps if op >> 12 == 0xa else self.calls).setdefault(t, []).append(a)
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                x = op & 0xff; self.jumps.setdefault(a + 4 + 2 * (x - 0x100 if x & 0x80 else x), []).append(a)
        for o in range(0, self.end - 3, 4): self.words.setdefault(struct.unpack_from('<I', d, o)[0], []).append(B + o)
    def users(self, e):
        """(the calls of e and the loads of its address, the words that name e and that no code loads)"""
        w = [x for v in (e, e & 0x1fffffff, e | 0x20000000) for x in self.words.get(v, [])]
        return sorted([x for y in w for x in self.loads.get(y, [])] + self.calls.get(e, [])), [y for y in w if y not in self.loads]
    def routine(self, a):
        """the first instruction of the routine that holds a: back to the end of the one before (a return or a jump, or
        its literals), and on over literals inside it as long as code before them jumps to a place up to a"""
        lo = a
        while True:
            while lo > B:
                q = self.h[(lo - 4 - B) // 2]
                if lo - 2 in self.lits or ((q == 0x000b or q & 0xf0ff == 0x402b) and lo - 4 not in self.lits): break
                lo -= 2
            src = [s for t in range(lo, a + 2, 2) for s in self.jumps.get(t, []) if s < lo]
            if not src: break
            lo = min(src)
        while self.h[(lo - B) // 2] in (0x0009, 0x0900): lo += 2  # filler before the routine
        return lo
    def up(self, a, pad='    '):
        e = self.routine(a); calls, bare = self.users(e)
        if e < B + 0x100: print('%s%08x in the program\'s main routine, right after its first instructions' % (pad, a)); return
        print('%s%08x in the routine %08x: %s%s' % (pad, a, e,
            'used at ' + ' '.join('%08x' % x for x in calls) if calls else 'no call',
            ', named by the word ' + ' '.join('%08x' % x for x in bare) if bare else '' if calls else ', no word names it'))
        if len({self.routine(x) for x in calls}) == 1: self.up(calls[0], pad + '  ')
print('One line for each step up, as long as all users stand in one routine.')
for i, start, other in ((581, 0x8c050380, 0x8c052e00), (582, 0x8c05047c, 0x8c052f20), (1098, 0x8c014a88, None), (662, 0x8c010244, None),
                        (424, 0x8c014b2c, 0x8c06c300), (742, 0x8c014b2c, 0x8c06c300)):
    p = Program(i); print(p.name)
    if start: print('  start-up routine'); p.up(start)
    up = p.data[:p.end].upper(); at = up.find(b'MANATEE.DRV')
    while at >= 0:
        s = at
        while 32 <= p.data[s - 1] < 127: s -= 1
        w = p.words.get(B + s, [])
        print('  sound driver: the file name %08x, named by %d word(s)' % (B + s, len(w)))
        for y in w:
            for x in p.loads.get(y, []): p.up(x)
        at = up.find(b'MANATEE.DRV', at + 1)
    if other: print('  another program from the disc: its start'); p.up(other)
