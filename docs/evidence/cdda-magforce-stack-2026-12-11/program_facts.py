#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec, section 1: where MagForce Racing puts its stack before its first heap call, read from
the owner's two programs in place. Prints addresses, literal values and counts; no program bytes are written
anywhere, and the instruction excerpt below is the only code named.

usage: python3 -I program_facts.py BUNDLE      (the folder with library.json and games/)

For each program the script finds the stack-move routine by its 20 instructions, follows the one word that
names it to its one caller, counts the bytes pushed on the way from the entry, reads the heap call's arguments
from the literals, and prints the stack pointer at that call."""
import hashlib, os, struct, sys, zlib
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import window_rule  # noqa: E402  (the design's rule, beside this script)

BASE = 0x8C010000
PROGRAMS = {
    # id: folder, K-UI's record (initializer, entries[3]) or None, crt0, main
    '697': ('697-T40207D-50-MAGFORCE-RACING', 0x8C07AE3C, 0x8C0166F0),
    '698': ('698-T40208N-MAGFORCE-RACING', 0x8C07A8B8, None),
}
# The stack-move routine. The one masked word is `mova literal,r0`.
MOVER = [
    (0x2F56, 'mov.l r5,@-r15'), (0x2F66, 'mov.l r6,@-r15'), (0x2F76, 'mov.l r7,@-r15'),
    (0x65F3, 'mov r15,r5'), (None, 'mova LITERAL,r0'), (0x6602, 'mov.l @r0,r6        ; r6 = the literal, 8C00F400'),
    (0x3658, 'sub r5,r6           ; bytes from the stack pointer up to 8C00F400'),
    (0x3468, 'sub r6,r4           ; the same distance below the new top (r4)'),
    (0x6743, 'mov r4,r7'), (0x4609, 'shlr2 r6'),
    (0x6056, 'mov.l @r5+,r0       ; copy every word'), (0x4610, 'dt r6'), (0x2402, 'mov.l r0,@r4'),
    (0x8FFB, 'bf.s (copy)'), (0x7404, 'add #4,r4'),
    (0x6F73, 'mov r7,r15          ; the stack pointer now points into the copy'),
    (0x67F6, 'mov.l @r15+,r7'), (0x66F6, 'mov.l @r15+,r6'), (0x000B, 'rts'), (0x65F6, 'mov.l @r15+,r5'),
]


class Program:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        self.end = BASE + len(self.data)

    def h(self, at):
        return struct.unpack_from('<H', self.data, at - BASE)[0]

    def w(self, at):
        return struct.unpack_from('<I', self.data, at - BASE)[0]

    def literal(self, at):
        """The word a `mov.l @(disp,PC),Rn` at `at` loads, and Rn."""
        op = self.h(at)
        assert op >> 12 == 0xD, f'{at:08X}: not a literal load'
        return self.w(((at + 4) & ~3) + 4 * (op & 0xFF)), op >> 8 & 15

    def words(self, value):
        """Addresses of words equal to value in any of the three aliases, at any byte offset."""
        out = []
        for alias in (0x80000000, 0x00000000, 0xA0000000):
            pat = struct.pack('<I', (value & 0x1FFFFFFF) | alias)
            at = self.data.find(pat)
            while at >= 0:
                out.append(BASE + at)
                at = self.data.find(pat, at + 1)
        return sorted(out)

    def loads(self, word_at):
        return [BASE + off for off in range(0, len(self.data) - 1, 2)
                if self.h(BASE + off) >> 12 == 0xD and
                ((BASE + off + 4) & ~3) + 4 * (self.h(BASE + off) & 0xFF) == word_at]

    def branches(self, target):
        out = []
        for off in range(0, len(self.data) - 1, 2):
            op, pc = self.h(BASE + off), BASE + off
            if op >> 12 in (0xA, 0xB):
                d = op & 0xFFF
                d -= 0x1000 if d & 0x800 else 0
            elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                d = op & 0xFF
                d -= 0x100 if d & 0x80 else 0
            else:
                continue
            if pc + 4 + 2 * d == target:
                out.append(pc)
        return out

    def pushed(self, start, stop):
        """Bytes the straight line start..stop (stop included: a delay slot) takes off r15. Any other write
        of r15 on the line is an error."""
        total = 0
        for at in range(start, stop + 2, 2):
            op = self.h(at)
            if op & 0xFF0F == 0x2F06 or op in (0x4F22, 0x4F02, 0x4F12, 0x4F03, 0x4F13, 0x4F23) or \
                    op & 0xFF0F == 0xFF0B:
                total += 4                                  # a push
            elif op & 0xF0FF == 0x60F6 or op in (0x4F26, 0x4F06, 0x4F16, 0x4F07, 0x4F17, 0x4F27):
                total -= 4                                  # a pop
            elif op >> 8 == 0x7F:                           # add #imm,r15
                imm = op & 0xFF
                total -= imm - 256 if imm & 0x80 else imm
            elif op >> 8 in (0x6F, 0xEF, 0xDF, 0x9F, 0x3F) or op & 0xFF00 == 0x4F00 and op & 0xFF not in (
                    0x0B, 0x2B, 0x0E, 0x1E, 0x2E, 0x0A, 0x1A, 0x2A):
                raise AssertionError(f'{at:08X}: {op:04X} writes r15')
        return total

    def calls(self, start, stop):
        """The jsr/bsr instructions and the other branches on start..stop."""
        calls, other = [], []
        for at in range(start, stop + 2, 2):
            op = self.h(at)
            if op & 0xF0FF == 0x400B or op >> 12 == 0xB or op & 0xF0FF == 0x0003:
                calls.append(at)
            elif op >> 12 == 0xA or op >> 8 in (0x89, 0x8B, 0x8D, 0x8F) or op & 0xF0FF in (0x402B, 0x0023) or \
                    op in (0x000B, 0x002B):
                other.append(at)
        return calls, other

    def find_run(self, pattern):
        out = []
        for off in range(0, len(self.data) - 2 * len(pattern) + 1, 2):
            if all(p is None or self.h(BASE + off + 2 * i) == p for i, p in enumerate(pattern)):
                out.append(BASE + off)
        return out


def one(name, bundle):
    folder, initializer, restart = PROGRAMS[name]
    path = os.path.join(bundle, 'games', folder, '1ST_READ.BIN')
    p = Program(path)
    print(f'== {name} {folder}')
    print(f'1ST_READ.BIN {len(p.data)} bytes, CRC32 {zlib.crc32(p.data):08X}, SHA-256 '
          f'{hashlib.sha256(p.data).hexdigest()}')
    print(f'loaded at {BASE:08X}; the file ends at {p.end:08X}')

    # The stack-move routine and its one caller.
    found = p.find_run([op for op, _ in MOVER])
    assert len(found) == 1, found
    mover = found[0]
    mova = p.h(mover + 8)
    assert mova >> 8 == 0xC7
    limit_at = ((mover + 8 + 4) & ~3) + 4 * (mova & 0xFF)
    limit = p.w(limit_at)
    print(f'the stack-move routine: {mover:08X} (its 20 instructions, once in the file); its literal at '
          f'{limit_at:08X} = {limit:08X}')
    named = p.words(mover)
    assert len(named) == 1 and not p.branches(mover), (named, p.branches(mover))
    call_load = p.loads(named[0])
    assert len(call_load) == 1
    load = call_load[0]
    assert p.h(load + 2) == 0x400B | (p.h(load) >> 8 & 15) << 8, 'no jsr after the load'
    print(f'named by one word ({named[0]:08X}), loaded once ({load:08X}), called at {load + 2:08X}; '
          'no branch reaches it')

    # The set-up routine: starts at the push of r14 before the call.
    setup = load
    while p.h(setup) != 0x2FE6:
        setup -= 2
    base, reg = p.literal(setup + 14)
    offset, _ = p.literal(setup + 16)
    assert reg == 4 and p.h(setup + 18) == 0x340C, 'not r4 = literal + literal'
    top = (base + offset) & 0xFFFFFFFF
    print(f'the set-up routine: {setup:08X}; it pushes {p.pushed(setup, load + 4)} bytes, then calls the '
          f'routine with r4 = {base:08X} + {offset:X} = {top:08X}')
    setup_words = p.words(setup)
    assert len(setup_words) == 1 and not p.branches(setup)
    sites = p.loads(setup_words[0])
    print(f'the set-up routine is named by one word ({setup_words[0]:08X}), loaded at '
          f'{", ".join(f"{s:08X}" for s in sites)}; no branch reaches it')

    # main: the three loads are its three branches; each calls the set-up first.
    main = min(sites)
    while p.h(main) != 0x2FE6:
        main -= 2
    main_words = p.words(main)
    assert len(main_words) == 1
    crt_load = p.loads(main_words[0])
    assert len(crt_load) == 1
    for s in sites:
        assert p.h(s + 6) == 0x400B | (p.h(s) >> 8 & 15) << 8, 'no jsr'
    targets = sorted(pc for s in sites for pc in p.branches(s))
    first = min(sites)
    print(f'main: {main:08X}; it pushes {p.pushed(main, first - 2)} bytes before its first branch; the loads at '
          f'{", ".join(f"{s:08X}" for s in sites[1:])} are reached by the branches at '
          f'{", ".join(f"{t:08X}" for t in targets)}')
    crt_push = 0
    at = crt_load[0]
    crt0 = at
    while p.h(crt0) != 0x4F22:
        crt0 -= 2
    crt_push = 4
    print(f'main is named by one word ({main_words[0]:08X}), loaded once ({at:08X}) by the start-up code, '
          f'which has pushed PR ({crt0:08X}): {crt_push} bytes')
    depth = crt_push + p.pushed(main, first - 2) + p.pushed(setup, load + 4)
    print(f'bytes on the stack at the routine\'s entry: {depth} (0x{depth:X})')

    # From the routine's return to the heap call: no r15 write.
    init_words = p.words(initializer)
    assert len(init_words) == 1 and not p.branches(initializer)
    init_load = p.loads(init_words[0])
    assert len(init_load) == 1
    call = init_load[0] + 2
    assert p.h(call) == 0x400B and p.h(call + 2) == 0x3458, 'not jsr @r0 with sub r5,r4 in the slot'
    assert setup < call < setup + 0x60
    assert p.pushed(load + 6, call + 2) == 0
    # r4 = (@cell & E0000000 | 0D000000) - r5
    cell, _ = p.literal(call - 16)
    size, r = p.literal(call - 10)
    assert r == 5 and p.h(call - 12) == 0x6402 and p.h(call - 8) == 0x2429 and p.h(call - 4) == 0x240B
    mask, _ = p.literal(call - 14)
    high, _ = p.literal(call - 6)
    pool = ((p.w(cell) & mask) | high) - size & 0xFFFFFFFF
    print(f'the heap call: jsr at {call:08X} through the one word that names the initializer '
          f'({init_words[0]:08X} = {initializer:08X}, loaded once); PR {call + 4:08X}')
    print(f'its arguments: r5 = {size:08X}; r4 = ((@{cell:08X} = {p.w(cell):08X}) & {mask:08X} | {high:08X}) '
          f'- r5 = {pool:08X}; the pool ends at {(pool + size) & 0xFFFFFFFF:08X}')
    calls, other = p.calls(load + 6, call - 2)
    print(f'between the routine\'s return ({load + 6:08X}) and the call: no write of r15; '
          f'{len(other)} branches; {len(calls)} call that returns '
          f'({", ".join(f"jsr at {c:08X}" for c in calls)})')

    # The stack pointer at the heap call.
    for entry in (0x8C00F400, 0x8C00E054):
        sp = top - (limit - entry) - depth
        print(f'entry stack {entry:08X}: the stack pointer at the heap call is {sp:08X}')
    # The four section loops of the start-up code (zero words, copy bytes, zero bytes, copy bytes), found by
    # the third loop's seven instructions.
    loop = p.find_run([0xA002, 0x6522, 0x2540, 0x7501, 0x6262, 0x3522, 0x8BFA])
    assert len(loop) == 1
    at = loop[0]

    def cell(pc):
        value, _ = p.literal(pc)
        return p.w(value)
    zero = [(cell(at - 0x30), cell(at - 0x2C)), (cell(at - 4), cell(at - 2))]
    copies = [(cell(at - 0x1C), cell(at - 0x16), cell(at - 0x1A)), (cell(at + 0xE), cell(at + 0x14), cell(at + 0x10))]
    print('the start-up code\'s section loops: it clears ' +
          ' and '.join(f'{a:08X}..{b:08X}' for a, b in zero) + '; it copies to ' +
          ' and '.join(f'{a:08X}..{b:08X} (from {c:08X})' for a, b, c in copies))
    inside = [f'{a:08X}..{b:08X}' for a, b in zero if a <= base and base + 0x20000 <= b]
    print(f'the stack array {base:08X}..{base + 0x20000:08X} (0x20000 bytes) lies in the cleared range '
          f'{inside[0] if inside else "(none)"}; above the file\'s end: {base >= p.end}')
    for label, value in (('the array', base), ('the array\'s end', base + 0x20000), ('the new top', top)):
        ws = p.words(value)
        print(f'{label} {value:08X}: named by {len(ws)} word(s), loaded at '
              f'{", ".join(f"{x:08X}" for w in ws for x in p.loads(w)) or "-"}')
    print('(the word that equals the array\'s end is loaded after the heap call, rounded up to 32 and passed '
          'as a work area to a later call: it names the next array, not a stack limit)')
    if restart is not None:
        print(f'entries[3] {restart:08X} (the pre-armed restart routine): named by {len(p.words(restart))} words, '
              f'reached by {len(p.branches(restart))} branches; the word before it is '
              f'{p.h(restart - 4):04X} {p.h(restart - 2):04X}')
    # The designed game window (window_rule.py) and what the two readers do at that stack pointer.
    low, high = window_rule.game_window(p.end, window_rule.STAGE, pool, size)
    sp = top - depth
    print(f'the array ends {(pool & 0x1FFFFFFF) - ((base + 0x20000) & 0x1FFFFFFF):X} below the pool\'s start; '
          f'the hook\'s 52-byte frame at that stack pointer reaches down to {sp - 52:08X}')
    print(f'the designed game window: {low:08X}..{high:08X}; the stack pointer {sp & 0x1FFFFFFF:08X} is '
          f'{(sp & 0x1FFFFFFF) - low:X} above its low end and {high - (sp & 0x1FFFFFFF):X} below its high end')
    print(f'at that stack pointer: today, {window_rule.today(sp, pool, size)}; designed, '
          f'{window_rule.designed(sp, p.end, window_rule.STAGE, pool, size)}')
    print()


def main():
    bundle = sys.argv[1]
    print('The stack-move routine, as matched (the excerpt; the literal\'s displacement is masked):')
    for op, text in MOVER:
        print(f'  {"C7xx" if op is None else f"{op:04X}"}  {text}')
    print()
    for name in PROGRAMS:
        one(name, bundle)
    for name, (folder, _, _) in PROGRAMS.items():
        ip = open(os.path.join(bundle, 'games', folder, 'IP.BIN'), 'rb').read()
        print(f'{name} IP.BIN {len(ip)} bytes, SHA-256 {hashlib.sha256(ip).hexdigest()}')


if __name__ == '__main__':
    main()
