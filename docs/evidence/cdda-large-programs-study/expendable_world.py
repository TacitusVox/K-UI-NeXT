# SPDX-License-Identifier: GPL-3.0-only
"""Expendable (J): what its 9,000,000-byte world block holds, from the disc's file sizes and the program's literals,
and what the two-halfword cut leaves; and the same block in the US and European programs. The block is a row of memory
with one "next free" pointer; the program puts it back to the start for each level and then takes, in this order (the
addresses are the program's calls):
  8C02DF36, 8C02DF40  0x20000 each      8C02DF72  LEVEL.BIN of the level     8C02DFD0  0x30000
  8C02DFDA  0x10000                     8C01630C  0x10000                    8C04725C  MODELS.BIN of the level
usage: B2_CORPUS=... python3 -I expendable_world.py"""
import json, os, struct
root = os.environ['B2_CORPUS'] + '/games'; BASE = 0x8c010000
d = [x for x in os.listdir(root) if x.split('-')[0] == '1098'][0]
b = open('%s/%s/1ST_READ.BIN' % (root, d), 'rb').read()
inv = {e['path'].upper(): e['bytes'] for e in json.load(open('%s/%s/startup-info.json' % (root, d)))['inventory'] if not e['flags'] & 2}
WORLD = 0x895440; CUT = 0x50000
# Every aligned word with the block's size, and the PC-relative loads that read it.
at = [o for o in range(0, len(b) - 3, 4) if struct.unpack_from('<I', b, o)[0] == WORLD]
loads = {o: [] for o in at}
for o in range(0, 0xb0000, 2):
    op, = struct.unpack_from('<H', b, o)
    if op >> 12 == 0xd:
        t = (o + 4 & ~3) + 4 * (op & 255)
        if t in loads: loads[t].append(BASE + o)
print('the word %X stands at %d places:' % (WORLD, len(at)))
for o in at: print('  %08X  read by %s' % (BASE + o, ' '.join('%08X' % x for x in loads[o]) or '-'))
print('the two halfwords of the cut:')
for a in (0x8c044006, 0x8c014266): print('  %08X (file offset 0x%06x) holds 0x%04x' % (a, a - BASE, struct.unpack_from('<H', b, a - BASE)[0]))
fixed = 0x20000 * 2 + 0x30000 + 0x10000 + 0x10000
sets = {}
for p, n in inv.items():
    if '/' in p and p.rsplit('/', 1)[1] in ('LEVEL.BIN', 'MODELS.BIN'): sets.setdefault(p.rsplit('/', 1)[0], {})[p.rsplit('/', 1)[1]] = n
full = {k: v for k, v in sets.items() if len(v) == 2}
def up(n): return n + 2047 & ~2047
rows = sorted(((fixed + up(v['LEVEL.BIN']) + up(v['MODELS.BIN']), k, v['LEVEL.BIN'], v['MODELS.BIN']) for k, v in full.items()), reverse=True)
print('%d level sets; fixed parts %d bytes; the three largest:' % (len(rows), fixed))
for t, k, a, m in rows[:3]: print('  %s: LEVEL.BIN %d, MODELS.BIN %d, all %d (whole sectors)' % (k, a, m, t))
top = rows[0][0]
print('left in %d: %d; left in %d after the cut: %d' % (WORLD, WORLD - top, WORLD - CUT, WORLD - CUT - top))
other = sorted(((n, p) for p, n in inv.items() if p.rsplit('/', 1)[-1] not in ('LEVEL.BIN', 'MODELS.BIN') and p.rsplit('.', 1)[-1] in ('PVR', 'OSB', 'BIN', 'DTA', 'MLT') and p != '1ST_READ.BIN'), reverse=True)
print('largest other files of the kinds it loads:', ', '.join('%s %d' % (p, n) for n, p in other[:9]))
# The staff roll follows the last level without putting the block back (8C02ED80-8C02EDCC, then 8C02F884): the level
# number (8C0826C0) is 21, its name comes from the 6-byte table at 8C085208, and FRONT4.PVR, then FRONT5.PVR, are read
# to the block's next free place. Every other picture of its size is read before the level's own files or in the menus,
# where the block is empty.
name = lambda i: b[0x8c085208 - BASE + 6 * i:][:6].split(b'\0')[0].decode('latin1')
size = {k.rsplit('/', 1)[-1]: t for t, k, a, m in rows}
last = size[name(21)]; roll = (last + 31 & ~31) + up(inv['PCX/FRONT4.PVR'])
print('staff roll after the last level (%s, %d): with FRONT4.PVR %d; left after the cut: %d' % (name(21), last, roll, WORLD - CUT - roll))
# The same request in the three programs: the first thing after the start-up routine. What is free before it is the pool
# less the graphics library's memory, 0x4000 bytes and the reader's; every block costs its size, in whole 32, and 32.
def program(n):
    d = [x for x in os.listdir(root) if x.split('-')[0] == n][0]
    return d, open('%s/%s/1ST_READ.BIN' % (root, d), 'rb').read()
def literal(c, at):
    op, = struct.unpack_from('<H', c, at - BASE); assert op >> 12 == 0xd
    return struct.unpack_from('<I', c, (at & ~3) + 4 + 4 * (op & 255) - BASE)[0]
cost = lambda n: (n + 31 & ~31) + 32
print('the same request in the three programs, and what is left after it (negative: that much is missing)')
#           request, graphics request, pool, readers of level sets: through the pool, straight into the block
for n, ask, gfx, pool, via, into in (('1098', 0x8c043fb4, 0x26b800, 0x8c4c43e0, 0x8c05d8e2, 0x8c05d9b8),
                                     ('424', 0x8c0458f2, 0x258000, 0x8c4c5220, 0x8c05f25e, 0x8c05f334),
                                     ('742', 0x8c0458fa, 0x258000, 0x8c4c5200, 0x8c05f26e, 0x8c05f344)):
    d, c = program(n); assert literal(c, ask) == WORLD
    calls = {via: [], into: []}
    for a in range(BASE, BASE + 0xb0000, 2):
        op, = struct.unpack_from('<H', c, a - BASE)
        if op >> 12 == 0xd and literal(c, a) in calls: calls[literal(c, a)].append(a)
        if op >> 12 == 0xb:
            t = a + 4 + 2 * ((op & 0xfff ^ 0x800) - 0x800)
            if t in calls: calls[t].append(a)
    left = [0x8d000000 - pool - (r and r + 32) - cost(gfx) - cost(0x4000) - cost(WORLD) for r in (0, 0x37000, 0x47000)]
    print('  %s: asked for at %08X, graphics %d; left: no reader %d, 0x37000 %d, 0x47000 %d' % (d, ask, gfx, *left))
    print('    the routine that loads a set of pictures through the pool (%08X) is used at %d places: %s; the one that loads it into the block (%08X) at %d'
        % (via, len(calls[via]), ' '.join('%08X' % x for x in calls[via]) or '-', into, len(calls[into])))
