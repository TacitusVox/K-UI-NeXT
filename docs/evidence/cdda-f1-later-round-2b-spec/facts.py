# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2b spec: the facts the spec's rows rely on, read in place from one program loaded at
8C010000 (addresses, opcodes of named instructions and literal words only). Run with python3 -I from outside the
corpus folder.
usage: python3 -I facts.py routine PROGRAM SLOT ROUTINE     (Roadsters: one slot, the start-up call and the routine)
       python3 -I facts.py calls PROGRAM SLOT SECOND_SLOT     (Cool Boarders Burrrn: two slots, two calls)"""
import struct, sys
kind, path = sys.argv[1], sys.argv[2]
d = open(path, 'rb').read(); B = 0x8c010000
def h16(a): return struct.unpack_from('<H', d, a - B)[0]
def h32(a): return struct.unpack_from('<I', d, a - B)[0]
def lit(a): op = h16(a); return ((a + 4) & ~3) + 4 * (op & 0xff)
def loads_of(v):
    return [(B + o, h16(B + o) >> 8 & 15) for o in range(0, len(d) - 1, 2)
            if h16(B + o) >> 12 == 0xd and lit(B + o) - B <= len(d) - 4 and lit(B + o) == v]
def words_equal(v): return [B + o for o in range(0, len(d) - 3, 4) if h32(B + o) == v]
TEMPLATE = [0x741f, 0xd300, 0xe6e0, 0xd700, 0x2469, 0xd200]   # DIRECT32's six instructions; Dnxx by opcode and register
def initializer(init):
    w = [h16(init + 2 * i) for i in range(6)]
    ok = all((x & 0xff00 if t & 0xf000 == 0xd000 else x) == t for x, t in zip(w, TEMPLATE))
    print('initializer %08x: six instructions %s (DIRECT32 replay form: %s)' % (init, ' '.join('%04x' % x for x in w), ok))
    print('  copy cell %08x (literal %08x), begin cell %08x (literal %08x), bytes cell %08x (literal %08x)' % (
        h32(lit(init + 2)), lit(init + 2) - init, h32(lit(init + 6)), lit(init + 6) - init, h32(lit(init + 10)), lit(init + 10) - init))
    br = h16(init + 0x32); disp = br & 0xfff; disp -= 0x1000 if disp & 0x800 else 0
    print('  +32 %04x (BRA to +%x, the release), delay %04x; finish at +36: %04x %04x' % (
        br, init + 0x36 + 2 * disp - init, h16(init + 0x34), h16(init + 0x36), h16(init + 0x38)))
def pool_from(cell):
    v = h32(cell); base = (v | 0x80000000) & ~31
    return base + 32, ((v & 0xe0000000) | 0x0d000000) - base - 32, v
def call_form(load):
    reg = h16(load) >> 8 & 15
    for j in range(1, 9):
        if h16(load + 2 * j) == 0x400b | reg << 8:
            print('  load %08x into r%d; between: %s; JSR @r%d at %08x, delay %04x; return %08x' % (
                load, reg, ' '.join('%04x' % h16(load + 2 * i) for i in range(1, j)), reg, load + 2 * j,
                h16(load + 2 * j + 2), load + 2 * j + 4))
            return load + 2 * j + 4
        if h16(load + 2 * j) == 0x402b | reg << 8:
            print('  load %08x into r%d; between: %s; JMP @r%d at %08x, delay %04x' % (
                load, reg, ' '.join('%04x' % h16(load + 2 * i) for i in range(1, j)), reg, load + 2 * j, h16(load + 2 * j + 2)))
            return None
    print('  load %08x into r%d: no JSR/JMP through it within 8 instructions' % (load, reg))
if kind == 'routine':
    slot, routine = int(sys.argv[3], 16), int(sys.argv[4], 16)
    init = h32(slot); initializer(init)
    print('slot %08x holds %08x; aligned words naming the slot: %d; words naming the initializer: %s' % (
        slot, init, len(words_equal(slot)), ' '.join('%08x' % a for a in words_equal(init))))
    for a, r in loads_of(slot): call_form(a)
    ROUT = [0x7ffc, 0xd200, 0xd300, 0x6522, 0xd200, 0x2539, 0xd300, 0xd100, 0x6032, 0xe3e0, 0x251b,
            0x202b, 0x2039, 0xd300, 0x6403, 0x3508, 0x7420, 0x2f02, 0x75e0, 0x432b, 0x7f04]
    w = [h16(routine + 2 * i) for i in range(21)]
    diff = [i for i, (x, t) in enumerate(zip(w, ROUT)) if (x & 0xff00 if t & 0xf000 == 0xd000 else x) != t]
    print('routine %08x: 21 instructions, differing from the template at %s' % (routine, diff or 'none'))
    L = {i: lit(routine + 2 * i) for i in (1, 2, 4, 6, 7, 13)}
    print('  literals: cell %08x and %08x; %08x %08x %08x; slot %08x (load at %08x)' % (
        h32(L[1]), h32(L[6]), h32(L[2]), h32(L[4]), h32(L[7]), h32(L[13]) and L[13], routine + 26))
    b, n, v = pool_from(h32(L[1]))
    print('  the cell %08x holds %08x in the file: pool %08x + %08x' % (h32(L[1]), v, b, n))
    names = words_equal(routine)
    print('  aligned words naming the routine: %s' % ' '.join('%08x' % a for a in names))
    for wa in names:
        for a, r in loads_of(wa):
            print('    loaded at %08x into r%d' % (a, r))
            sites = [a + 2 * i for i in range(1, 200) if h16(a + 2 * i) == 0x400b | r << 8]
            for s in sites:
                print('    JSR @r%d at %08x, delay %04x, return %08x' % (r, s, h16(s + 2), s + 4))
elif kind == 'calls':
    slot, second = int(sys.argv[3], 16), int(sys.argv[4], 16)
    init = h32(slot); initializer(init)
    print('words naming the initializer: %s' % ' '.join('%08x' % a for a in words_equal(init)))
    for s in (slot, second):
        print('slot %08x holds %08x; aligned words naming it: %d' % (s, h32(s), len(words_equal(s))))
        for a, r in loads_of(s):
            call_form(a)
            # the function holding the call: back to its STS.L PR,@-R15, and what calls the finish first
            f = a
            while h16(f) != 0x4f22 and a - f < 0x80: f -= 2
            print('  function %08x; its words: %s' % (f, ' '.join('%08x' % x for x in words_equal(f)) or 'none'))
            for i in range(0, a - f, 2):
                if h16(f + i) >> 12 == 0xd and h32(lit(f + i)) == init + 0x36:
                    print('  loads the finish (initializer + 36) at %08x' % (f + i))
            for wa in words_equal(f):
                for la, r in loads_of(wa): print('    loaded at %08x into r%d' % (la, r))
    cells = set()
    for a, r in loads_of(slot) + loads_of(second):
        for i in range(1, 16):
            x = a - 2 * i
            if h16(x) >> 12 == 0xd and h32(lit(x)) not in (0xe0000000, 0x80000000, 0x0d000000) and 0x8c000000 <= h32(lit(x)) < 0x8d000000:
                cells.add(h32(lit(x)))
    for cell in sorted(cells):
        b, n, v = pool_from(cell)
        if not 0x8c000000 <= v < 0x8d000000: continue   # another literal of the window, not a pool cell
        print('cell %08x holds %08x in the file: pool %08x + %08x' % (cell, v, b, n))
