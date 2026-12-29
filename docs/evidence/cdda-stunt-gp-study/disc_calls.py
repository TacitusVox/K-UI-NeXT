# SPDX-License-Identifier: GPL-3.0-only
# disc_calls.py PROGRAM: Stunt GP's disc library, read from the program. For each entry of the library's table: the function,
# the drive commands it sends (through the driver's table), and every caller in the game's own code (below 8C0B0000).
# Prints addresses, table offsets and command numbers only.
import struct, sys
d = open(sys.argv[1], 'rb').read(); B = 0x8c010000; END = B + len(d); CODE = 0x8c0d5000
TABLE, CELL = 0x8c0d5234, 0x8c0d66b0                # the library's table, and the cell its exported entries fetch it from
FIRST, LAST = 0x8c0b1600, 0x8c0b3540                # the library's code
GAME = 0x8c0b0000                                   # the game's own code ends below here; libraries follow
w = lambda a: struct.unpack_from('<H', d, a - B)[0]
l = lambda a: struct.unpack_from('<I', d, a - B)[0]
DRIVER = {4: 'read (16/17)', 8: 'stream read (28)', 12: 'function 6', 16: 'function 1, check', 20: 'function 8, abort',
          24: 'seek (27)', 28: 'initialize (24)', 32: 'function 4, drive status', 36: 'function 7', 40: 'play tracks (20)',
          44: 'play sectors (21)', 48: 'pause (22)', 52: 'release (23)', 56: 'table of contents (19)', 60: 'sub-code (34)',
          64: 'function 2, server', 68: 'function 9, reset', 72: 'command 36', 76: 'command 40'}
def lit(p):
    v = w(p)
    if v >> 12 == 0xd:
        t = ((p + 4) & ~3) + 4 * (v & 255)
        if t + 4 <= END: return l(t)
callers = {}
for p in range(B, CODE, 2):
    v = lit(p)
    if v is not None: callers.setdefault(v, []).append(p)
    x = w(p)
    if x >> 12 in (0xa, 0xb):
        s = x & 0xfff; s -= 0x1000 if s & 0x800 else 0
        callers.setdefault(p + 4 + 2 * s, []).append(p)
# the exported entries: a load of the cell, then the table offset (an immediate or a displacement) before the jump
export = {}
for p in range(FIRST, LAST, 2):
    if lit(p) != CELL: continue
    off = None
    for x in range(p, p + 16, 2):
        v = w(x)
        if v >> 8 == 0xe0: off = v & 255
        if v >> 12 == 5: off = 4 * (v & 15)
        if (v & 0xf0ff) in (0x402b, 0x400b): break
    if off is None or not 12 <= off <= 120: continue
    out = sorted({c for q in range(p - 6, p + 2, 2) for c in callers.get(q, []) if c < GAME})
    export.setdefault(off, []).append((p, out))
# the commands: a fetch of the driver's table (offset 12 of the library's state), then an entry of it that is called
sends = []
for p in range(FIRST, LAST, 2):
    v = w(p)
    if v >> 12 != 5 or v & 15 != 3: continue
    held = (v >> 8) & 15
    for x in range(p + 2, p + 24, 2):
        u = w(x)
        if u >> 12 == 5 and (u >> 4) & 15 == held:
            k, off = (u >> 8) & 15, 4 * (u & 15)
            if any((w(y) & 0xf0ff) == 0x400b and (w(y) >> 8) & 15 == k for y in range(x + 2, x + 16, 2)): sends.append((p, off))
            break
        if u & 0xf00f == 0x000e and (u >> 4) & 15 == held:
            for y in range(x - 2, x - 14, -2):
                if w(y) >> 8 == 0xe0: sends.append((p, w(y) & 255)); break
            break
        if (u & 0xf0ff) in (0x400b, 0x402b): break
functions = sorted({l(TABLE + o) for o in range(12, 124, 4)})
def owner(p):
    f = [a for a in functions if a <= p]
    return f[-1] if f else None
NAMES = {12: 'initialize', 16: 'open a handle', 20: 'finish', 28: 'initialize the drive', 32: 'set the folder', 60: 'open a file',
         52: "the library's own handle", 72: 'server', 80: 'read the table of contents', 84: "read the drive's status",
         88: "ask for the drive's status", 92: 'play tracks', 96: 'play sectors', 100: 'stop', 104: 'pause', 108: 'resume',
         112: 'ask for the position'}
print("table offset, function, what it is, drive commands in it, callers in the game's code")
for o in range(12, 124, 4):
    f = l(TABLE + o); c = sorted({DRIVER.get(k, str(k)) for p, k in sends if owner(p) == f and p < 0x8c0b29a8})
    who = sorted({x for p, out in export.get(o, []) for x in out})
    print('+%-3d %08X  %-28s %s  <- %s' % (o, f, NAMES.get(o, ''), ', '.join(c) or '-', ' '.join('%08X' % x for x in who) or 'none'))
print('functions called without the table:')
for f, end, name in ((0x8c0b2bd6, 0x8c0b2c64, 'read a file'), (0x8c0b2c64, 0x8c0b2d3c, 'its first way'), (0x8c0b2d3c, 0x8c0b2e26, 'its second way'),
                     (0x8c0b2e26, 0x8c0b2f04, 'stream read'), (0x8c0b2fca, 0x8c0b305c, 'seek')):
    c = sorted({DRIVER.get(k, str(k)) for p, k in sends if f <= p < end})
    print('     %08X  %-28s %s  <- %s' % (f, name, ', '.join(c) or '-', ' '.join('%08X' % p for p in callers.get(f, [])) or 'nothing in the program'))
srv = [p for p in range(FIRST, LAST, 2) if lit(p) == 0x8c0b19a8]
print("the server runs from an interrupt: %s installs 8C0B19A8 on chain code %04X, the graphics library's vertical sync callback" % (
    ' '.join('%08X' % p for p in srv), w(0x8c0b1adc)))
