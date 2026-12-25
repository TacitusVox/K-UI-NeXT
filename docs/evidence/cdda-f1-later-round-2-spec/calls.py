# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec 3.1, 3.2, 3.5: the call rows' facts in each program's file, as the stage's proof
(0x5C) and K-UI's reviewed rows read them in RAM (load address 8C010000): the aligned words that hold the
initializer (they must be exactly the row's two slots); the PC-relative long loads of each slot (exactly one each);
the initializer's six TAIL32 words; the start-up call and the second call (the load into REG whose literal is the
slot, the words between, JSR @REG at the return - 4, the word in the delay slot). Prints addresses and the checked
instruction words only (the words the rows and the proof name), never other program bytes.
usage: python3 -I calls.py PROGRAM ROW   (ROW: rr, ss or so)"""
import sys
BASE = 0x8C010000
ROWS = {  # startup slot, startup load, startup return, second slot, second load, second return, reg, delay
    'rr': (0x8C081938, 0x8C0818B2, 0x8C0818C0, 0x8C081A44, 0x8C0819E8, 0x8C0819F6, 3, 0x7420, 0x8C0C71F0),
    'ss': (0x8C081C78, 0x8C081BF2, 0x8C081C00, 0x8C081D84, 0x8C081D28, 0x8C081D36, 3, 0x7420, 0x8C0C75B0),
    'so': (0x8C04F2F0, 0x8C04F21E, 0x8C04F224, 0x8C04F3F0, 0x8C04F3CE, 0x8C04F3D4, 0, 0x0009, 0x8C0CE18C),
}
R3_BETWEEN = [0x3508, 0x2F02, 0x6403, 0x75E0]
b = open(sys.argv[1], 'rb').read(); name = sys.argv[2]
s_slot, s_load, s_pr, slot, load, pr, reg, delay, init = ROWS[name]
def h16(a): o = a - BASE; return b[o] | b[o + 1] << 8
def h32(a): return h16(a) | h16(a + 2) << 16
def lit(a, op): return ((a + 4) & ~3) + 4 * (op & 0xFF)
phys = lambda v: v & 0x1FFFFFFF
holders = [BASE + o for o in range(0, len(b) - 3, 4) if phys(h32(BASE + o)) == phys(init) and (h32(BASE + o) >> 29) in (4, 5)]
print('%s: file %d bytes; initializer %08X: six words %s' % (name, len(b), init, ' '.join('%04X' % h16(init + 2 * i) for i in range(6))))
tail32 = (h16(init) == 0x2FE6 and h16(init + 2) == 0x6E53 and h16(init + 4) == 0x741F and h16(init + 6) & 0xFF00 == 0xD200
          and h16(init + 8) & 0xFF00 == 0xD300 and h16(init + 10) == 0xE5E0)
print('  TAIL32 six words: %s' % tail32)
print('  aligned words holding the initializer: %s (the rows name %08X, %08X): %s' % (
    ' '.join('%08X' % x for x in holders), s_slot, slot, sorted(holders) == sorted([s_slot, slot])))
for which, sl in (('startup slot', s_slot), ('second slot', slot)):
    loads = [BASE + o for o in range(0, len(b) - 1, 2) if (h16(BASE + o) & 0xF000) == 0xD000 and lit(BASE + o, h16(BASE + o)) == sl]
    words = [BASE + o for o in range(0, len(b) - 3, 4) if phys(h32(BASE + o)) == phys(sl) and (h32(BASE + o) >> 29) in (4, 5)]
    print('  %s %08X: long loads of it at %s; aligned words naming it: %d' % (which, sl, ' '.join('%08X' % x for x in loads), len(words)))
def call(tag, ld, ret, sl, rg, dl, between):
    op = h16(ld); ok = (op & 0xFF00) == (0xD000 | rg << 8) and lit(ld, op) == sl
    mid = [h16(ld + 2 + 2 * i) for i in range((ret - 4 - ld - 2) // 2)]
    j = h16(ret - 4); d = h16(ret - 2)
    print('  %s: load %08X %04X (R%d, literal %08X = slot: %s); between %s%s; JSR %04X at %08X (%s); delay %04X (%s); return %08X' % (
        tag, ld, op, (op >> 8) & 15, lit(ld, op), ok, ' '.join('%04X' % x for x in mid) or '-',
        (' (the R3 form: %s)' % (mid == R3_BETWEEN)) if between else '', j, ret - 4, j == (0x400B | rg << 8), d,
        'row word %04X: %s' % (dl, d == dl) if dl is not None else 'not checked', ret))
call('start-up call', s_load, s_pr, s_slot, 3 if name != 'so' else 0, None, False)
call('second call (the row)', load, pr, slot, reg, delay, reg == 3)
