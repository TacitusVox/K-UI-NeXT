# SPDX-License-Identifier: GPL-3.0-only
# The program facts docs/cdda-freestyle-study.md rests on, read from the owner's program in place.
# usage: python3 -I facts.py DIR_OF_THE_DISC
# Prints addresses, counts and check sums only. "Uses" are PC-relative loads of the address and direct
# branches to it: what a register or a table reaches is not seen.
import hashlib, os, struct, sys, zlib
B = 0x8C010000
data = open(os.path.join(sys.argv[1], '1ST_READ.BIN'), 'rb').read(); N = len(data)
H = struct.unpack(f'<{N // 2}H', data[:N & ~1])
def half(a): return H[(a - B) >> 1]
def word(a): return struct.unpack_from('<I', data, a - B)[0]
loads, branches = {}, {}          # literal address -> loading instructions; target -> branching instructions
for i, h in enumerate(H):
    a = B + 2 * i
    if h >> 12 == 0xD: loads.setdefault((a & ~3) + 4 + (h & 255) * 4, []).append(a)
    elif h >> 12 in (0xA, 0xB): branches.setdefault(a + 4 + 2 * ((h & 0xFFF) - ((h & 0x800) << 1)), []).append(a)
values = {}
for o in range(0, N - 3, 4): values.setdefault(struct.unpack_from('<I', data, o)[0], []).append(B + o)
def uses(v): return sorted(x for w in values.get(v, []) for x in loads.get(w, [])) + [f'b{x:08X}' for x in branches.get(v, []) if x & ~3 not in loads]
def tables(v): return [w for w in values.get(v, []) if w not in loads]
def show(v):
    u = [x if isinstance(x, str) else f'{x:08X}' for x in uses(v)] + [f'table {w:08X}' for w in tables(v)]
    return f'{len(u)}: ' + ' '.join(u) if u else '0'
print(f'program {N} bytes, CRC-32 {zlib.crc32(data) & 0xFFFFFFFF:08X}, SHA-256 {hashlib.sha256(data).hexdigest()}')
print('\nTHE BYTE AT EVERY V-BLANK (TSVsync.c)')
base, mask = word(0x8C0AA3C8), half(0x8C0AA3B4)
print(f'store at 8C0AA350: {half(0x8C0AA350):04X}, file offset {0x8C0AA350 - B:06X}; its base literal {base:08X}, its mask {mask:04X}')
print(f'so it writes at {base + mask:08X} to {base + 2 * mask:08X}')
print(f'its switch, 8C0DEE9C: {word(0x8C0DEE9C)} in the file (offset {0x8C0DEE9C - B:06X}); uses', show(0x8C0DEE9C))
print(f'its hold, 8C11D274: uses {show(0x8C11D274)}; who calls its two setters, 8C0AA580 and 8C0AA5A0: {show(0x8C0AA580)}, {show(0x8C0AA5A0)}')
print(f'the record 8C0DE134: +0 {word(0x8C0DE134):08X}, +4 "{data[0x8C0DE138 - B:0x8C0DE13F - B].decode()}", +12 {word(0x8C0DE140):08X}; uses {show(0x8C0DE134)}')
print(f'the switch-off routine 8C0AA7C0: uses {show(0x8C0AA7C0)}')
print(f'the callback 8C0AA320: uses {show(0x8C0AA320)}; its registration 8C0AA400: uses {show(0x8C0AA400)}')
print(f'the clear at start 8C0A4760: its call at 8C0A476C {half(0x8C0A476C):04X}, file offset {0x8C0A476C - B:06X}')
print('\nEVERY ADDRESS IN 0C000000-0C00FFFF (any area) LOADED FROM A LITERAL')
for v in sorted(values):
    if v >> 29 in (0, 4, 5) and 0x0C000000 <= (v & 0x1FFFFFFF) <= 0x0C00FFFF and uses(v): print(f'  {v:08X} at {show(v)}')
print('\nTHE DISC LIBRARY: every request, its command and who uses the routine around it')
def start(a):                     # the instruction after the last rts and its delay slot
    while half(a - 4) != 0x000B: a -= 2
    return a
for s in uses(0x8C04E728):
    f = start(s); cmd = sorted({half(a) & 255 for a in range(f, s + 14, 2) if half(a) >> 8 == 0xE4})
    print(f'  request at {s:08X} in {f:08X}: command {"/".join(map(str, cmd)) or "from its caller"}; uses {show(f)}')
for v, n in ((0x8C04279E, 'the file library\'s routine for command 28'), (0x8C04287C, 'and its hand-over of the data, function 6')): print(f'  {n}, {v:08X}: uses {show(v)}')
print('\nCALLED ONCE OR MORE')
for v, n in ((0x8C0B11A0, 'heap start'), (0x8C0B1270, 'heap: get'), (0x8C0B133C, 'heap: give back'), (0x8C0B1200, 'heap: how much is free'),
             (0x8C047488, 'hardware start'), (0x8C0446E4, 'controller start'), (0x8C0A4C00, 'disc start'), (0x8C0A5180, 'sound driver load'),
             (0x8C0A4CC0, 'system start'), (0x8C067020, 'game pool: from the top'), (0x8C0670C0, 'game pool: from the bottom'),
             (0x8C067220, 'game pool: for a while'), (0x8C0A5580, 'movie'), (0x8C0A9E20, 'CD track play'), (0x8C0A90C0, 'sound effect play')):
    print(f'  {n} {v:08X}: {show(v)}')
print(f'  the drawing buffer: {word(0x8C0A6A3C):X} bytes asked for (constant at 8C0A6A3C), {word(0x8C0DE1F4):X} in its record (8C0DE1F4)')
