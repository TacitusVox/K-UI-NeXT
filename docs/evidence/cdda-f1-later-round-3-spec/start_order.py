#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 3 (the late route bind): how a program gets from its start to its heap call and to the
SDK hardware init that sets its interrupt table up. Addresses, steps and register values only.

For each program (ID:INIT:HEAP_CALL:HW_CALL:MARK[,MARK...], hex):
  static   the callers above the heap call and above the call of the hardware init, level by level (up to 6).
           A function's entry is guessed as the first push after the nearest earlier "rts or jmp, and its delay
           slot"; a caller is a PC-relative load of a literal naming the entry followed by jsr/jmp through that
           register within 8 instructions, or a bsr/bra to it. A heuristic: calls through tables and callbacks
           are not seen (the chain then ends with "no caller found").
  model    the start-up model (make_emu_late.py's) from power-on, stopped at STEPS, with EMU_MARKS on the given
           addresses: each time the program reaches one after its heap initializer's entry (INIT): the step,
           the address, the return address, SR and r4.
           HW_CALL may be '-' to leave that chain out (F1 Racing Championship's is read by hand in its diagnosis).
usage: start_order.py GAMES EMU_LATE STEPS ID:INIT:HEAP_CALL:HW_CALL:MARKS ..."""
import sys, os, struct, json, subprocess
G, EMU, STEPS = sys.argv[1:4]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
LOAD = 0x8c010000
for spec in sys.argv[4:]:
    gid, init, heap, hw, marks = spec.split(':')
    d0 = [g for g in os.listdir(G) if g.startswith(gid + '-')][0]
    ipp = os.path.join(G, d0, 'IP.BIN'); name = open(ipp, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, d0, name); d = open(prog, 'rb').read()
    def h(a): return struct.unpack_from('<H', d, a - LOAD)[0]
    def push(op): return op == 0x4f22 or ((op & 0xf00f) == 0x2006 and (op >> 8 & 15) == 15)
    def entry(a):
        b = a & ~1
        while b > LOAD + 4:
            if h(b - 4) == 0x000b or (h(b - 4) & 0xf0ff) == 0x402b:
                c = b
                while c < a and not push(h(c)): c += 2
                if c < a or push(h(c)): return c
            b -= 2
        return None
    lit = {}
    for i in range(0, len(d) - 3, 4): lit.setdefault(struct.unpack_from('<I', d, i)[0], []).append(LOAD + i)
    def callers(T):
        out = []; lits = set(lit.get(T, []))
        for a in range(LOAD, LOAD + len(d) - 1, 2):
            op = h(a)
            if (op & 0xf000) == 0xd000 and lits:
                la = ((a + 4) & ~3) + 4 * (op & 0xff)
                if la in lits:
                    r = (op >> 8) & 15
                    for k in range(1, 9):
                        b = a + 2 * k
                        if b - LOAD + 2 > len(d): break
                        if h(b) in (0x400b | r << 8, 0x402b | r << 8): out.append(b); break
            elif (op & 0xf000) in (0xb000, 0xa000):
                disp = op & 0xfff
                if disp & 0x800: disp -= 0x1000
                if a + 4 + 2 * disp == T: out.append(a)
        return out
    print('== %s' % gid)
    for label, at in (('heap call', heap), ('hardware init call', hw)):
        if at == '-': continue
        a = int(at, 16); line = ['%08x' % a]
        for _ in range(6):
            e = entry(a)
            if e is None: line.append('entry not found'); break
            c = callers(e)
            line.append('in %08x, called at %s' % (e, ','.join('%08x' % x for x in c[:6]) or 'no caller found'))
            if len(c) != 1: break
            a = c[0]
        print('  static, %s: %s' % (label, ' <- '.join(line)))
    run = subprocess.run([EMU, ipp, prog, STEPS, init], capture_output=True, text=True,
                         env=dict(os.environ, EMU_HW=HW, EMU_LATE='1', EMU_MARKS=marks))
    hit = json.loads(run.stdout)['hits'][0]
    print('  model: the heap initializer %s entered at step %d from %s' % (init, hit['steps'], hit['pr']))
    for l in run.stderr.splitlines():
        if not l.startswith('{'): continue
        try: o = json.loads(l)
        except ValueError: continue
        if 'mark_totals' in o: print('  model, times reached after that: %s' % ', '.join('%s %d' % (a, n) for a, n in o['mark_totals']))
        for m in o.get('mark_log', []):
            print('  model: step %d at %s, return %s, SR %s, r4 %s' % (m['step'], m['at'], m['pr'], m['sr'], m['r4']))
