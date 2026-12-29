# SPDX-License-Identifier: GPL-3.0-only
"""What the four programs themselves show, read in place: where they can stand still, what a CPU error does, what keeps the
reader's heartbeat going while the main program stands, the numbers of their memory pool, and where the files on the way
to the freeze lie on the disc. Every address is found in the program it is printed for; Star Gladiator 2 (Japan)'s are the ones that were read by hand. Prints no program bytes.
usage: B2_CORPUS=DIR python3 -I -B facts.py"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nine import BASE, DISCS, Program, same  # noqa: E402

J = Program('J')
ALL = {k: J if k == 'J' else Program(k) for k in DISCS}
MASK = 0xFFFFFFFF


def place(p, start):
    return start if p is J else same(J, p, start)


def literal(p, at):
    """The value a PC-relative longword load at AT takes."""
    return p.h32(((at + 4) & ~3) + 4 * (p.h16(at) & 255))


def loop(p, function, first, last):
    """The loop at FUNCTION+FIRST: that its last instruction goes back to its first, what it calls, what it counts."""
    a, b = function + first, function + last
    op = p.h16(b)
    assert op >> 8 in (0x89, 0x8B, 0x8D, 0x8F), hex(op)
    assert b + 4 + 2 * ((op & 255) - 256) == a, hex(b)
    held, calls, counts = {}, [], []
    for at in range(function, b + 2, 2):
        op = p.h16(at)
        if op >> 12 == 0xD:
            held[op >> 8 & 15] = literal(p, at)
        if at < a:
            continue
        if op & 0xF0FF == 0x400B:
            calls.append(held.get(op >> 8 & 15, 0))
        if op & 0xF0FF == 0x4010 or op >> 12 == 7 or op & 0xF00F in (0x3002, 0x3003, 0x3006, 0x3007) or \
                op & 0xF0FF in (0x4011, 0x4015):
            counts.append(at)
    return a, b, calls, counts


LOOPS = [('a free, ready drive', 0x8C806AB0, 0x14, 0x2C), ('a free, ready drive: the turn inside, on one disc request', 0x8C806AB0, 0x1E, 0x24),
         ('free picture memory', 0x8C8A15C8, 0x12, 0x20), ('the end of a picture transfer', 0x8C8DA39C, 0x4A, 0x50),
         ('the end of a picture transfer, in the picture loader', 0x8C8DA0EC, 0xA0, 0xA6),
         ('the end of a picture transfer, in the picture loader, last part', 0x8C8DA0EC, 0xF6, 0xFC),
         ('room on the sound bus', 0x8C8BDD34, 0x0C, 0x14), ('the sound bus itself', 0x8C8BD9C8, 0x0C, 0x14)]
print('1. Loops with no time limit on the way from the logo to the demo')
print('   (last instruction goes back to the first; nothing in the loop counts or compares sizes)')
for name, function, first, last in LOOPS:
    print(f'   waiting for {name}')
    for k, p in ALL.items():
        at = place(p, function)
        a, b, calls, counts = loop(p, at, first, last)
        print(f'     {k}: {a:08X}-{b:08X} in {at:08X}, calls {" ".join(f"{c:08X}" for c in calls)}; '
              f'counts {len(counts) or "none"}')
for name, function in (('room on the sound bus', 0x8C8C19B8), ('the sound bus itself', 0x8C8C1818)):
    p = J
    ops = [p.h16(function + 2 * i) for i in range(8)]
    bit = next(op & 255 for op in ops if op >> 8 == 0xC8)
    print(f'   {name}: J {function:08X} reads {literal(p, function):08X} and tests {bit:02X}')
at = 0x8C8B607C
ops = [J.h16(at + 2 * i) for i in range(0x40)]
print(f'   the copy to sound memory (J {at:08X}) masks interrupts: {"yes" if 0x400E in ops and 0xCBF0 in ops else "no"}')

print('2. A CPU error')
for k, p in ALL.items():
    install = place(p, 0x8C8D2E68)
    handler = place(p, 0x8C8E4B08)
    named = [at for at in range(install, install + 0x300, 2) if p.h16(at) >> 12 == 0xD and literal(p, at) == handler]
    # The jump at the handler's end: MOV #imm,R0; SHLL16; SHLL8; OR #imm; JMP @R0.
    for at in range(handler, handler + 0x100, 2):
        if [p.h16(at + 2 * i) for i in range(1, 5)] == [0x4028, 0x4018, 0xCB10, 0x402B] and p.h16(at) >> 8 == 0xE0:
            value = (p.h16(at) & 255) << 24 | 0x10
    print(f'   {k}: the vector table set-up {install:08X} fills it with {handler:08X} (load {named[0]:08X}), '
          f'which jumps to {value:08X}, the system return')

print('3. The controller goes on while the main program stands')
for k, p in ALL.items():
    init = place(p, 0x8C8B6308)
    # Each registration: the event is the MOV.W into R4, the handler the MOV.L into R5 before the call.
    event = handler = None
    out = []
    for at in range(init, init + 0x80, 2):
        op = p.h16(at)
        if op >> 8 == 0x94:
            event = p.h16(at + 4 + 2 * (op & 255))
        elif op >> 8 == 0xD5:
            handler = literal(p, at)
        elif op == 0x4C0B:
            out.append((event, handler))
    frame, done = out[0][1], out[1][1]
    tail = lambda at: at + 4 + 2 * ((p.h16(at) & 0xFFF) - (0x1000 if p.h16(at) & 0x800 else 0))
    start = next(tail(a) for a in range(frame, done, 2) if p.h16(a) >> 12 == 0xA and tail(a) > done)
    server = next(tail(a) for a in range(done, done + 20, 2) if p.h16(a) >> 12 == 0xA)
    level = 0xCBF0 in [p.h16(done + 2 * i) for i in range(6)]
    print(f'   {k}: set-up {init:08X}: ' + ', '.join(f'{e:04X} {h:08X}' for e, h in out))
    print(f'      0900 (each frame) {frame:08X} starts the controller DMA at {start:08X}; 0A00 (its end) {done:08X} '
          f'{"masks interrupts and " if level else ""}goes to the server {server:08X}')

print('4. The memory pool, in bytes. Lease: 290,880, headers included')
LEASE, TOP = 0x47000 + 64, 0x8D000000
FIT = {'T': (0x7F68DC, 0x852DAC, 0x852DCC, 0x8C922B40), 'J': (0x7F68DC, 0x852D8C, 0x852DAC, 0x8C922C40),
       'U': (0x7F68BC, 0x852D6C, 0x852D8C, 0x8C922C60), 'E': (0x7F6FA0, 0x85368C, 0x8536AC, 0x8C923F40)}
for k, p in ALL.items():
    cut, pad, end, word = FIT[k]
    clear, solid = p.h32(BASE + cut), p.h32(BASE + cut + 4)
    first = p.h32(p.h32(BASE + end))
    today, moved = TOP - (first + 32), TOP - (word + 32)
    block = lambda lists: 4 * lists + 0x160 + 32
    before, after = block(clear + solid), block(0x165000 + solid)
    print(f'   {k}: the program ends at {p.end:08X}; pool today {first + 32:08X}+{today:,}, with the rows {word + 32:08X}+{moved:,}')
    print(f'      drawing lists {solid:X} and {clear:X} (165000 with the rows), four times: {before:,} and {after:,}')
    print(f'      left beside them: with no reader {TOP - (p.end + 31 & ~31) - before:,}; with the reader, pool moved but '
          f'no cut {moved - LEASE - before:,}; with the reader and the rows {moved - LEASE - after:,}')
near = [ALL['E'].h32(((0x8C8B4152 + 4) & ~3) + 4 * i) for i in range(64)]
print(f'   E asks for one more block, only at its first start (8C8B4152): {near[near.index(0x300800)]:,} bytes')

print('5. The files on the way, by first sector (for LBA in the freeze rows), and their bytes')
FILES = ('CAP_LOGO.BIN', 'CAPCOM.ADX', 'BT_WARN.PVR') + tuple(f'SYU_{i:02}.DAT' for i in range(1, 8)) + ('1ST_READ.BIN',)
lists = {k: {f['path']: (f['lba'], f['bytes']) for f in
             json.loads((p.folder / 'startup-info.json').read_text())['inventory']} for k, p in ALL.items()}
print('   file          ' + ''.join(f'{k:<8}' for k in ALL) + 'bytes')
for name in FILES:
    have = [lists[k].get(name) for k in ALL]
    sizes = sorted({f[1] for f in have if f})
    print(f'   {name:<14}' + ''.join(f'{f[0] if f else "-":<8}' for f in have) + ' or '.join(f'{b:,}' for b in sizes))
folder = [[f for path, f in lists[k].items() if path.startswith('CAPLOGO/')] for k in ALL]
print('   CAPLOGO first ' + ''.join(f'{min(f)[0]:<8}' for f in folder) + f'{len(folder[0])} files, '
      f'{sum(b for _, b in folder[0]):,} bytes together')
print('   CAPLOGO last  ' + ''.join(f'{max(f)[0]:<8}' for f in folder))
