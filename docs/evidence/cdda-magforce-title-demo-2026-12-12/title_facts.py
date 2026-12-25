#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce title study: what the "press start" screen waits on, read from the two programs in place.

usage: python3 -I -B title_facts.py E_FOLDER U_FOLDER

E_FOLDER and U_FOLDER hold 1ST_READ.BIN and IP.BIN of T40207D-50 (E) and
T40208N (U). The files are only read; the output is addresses, literal values,
counts and the study's own descriptions of single instructions.

For each program the script checks, at fixed addresses found by reading the
disassembly, the instructions that make up the title screen's rule, the
millisecond clock it uses, the timer routines under that clock and the caller
that turns the title's flag into the demo; then it lists every reference to
those routines in the whole file (a word equal to the address in the 8, A or
0 alias at any byte offset, a PC-relative long load of such a word, a BSR or
BRA to it). A check that does not match prints MISMATCH."""
import hashlib
import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True
BASE = 0x8C010000

# Per program: the routines named in the study.
ROUTINES = {
    'E': {
        'title screen': 0x8C05A99C, 'millisecond clock': 0x8C0171B4, 'pad reader': 0x8C0175D0,
        'TMU2 count read': 0x8C078914, 'TMU2 prescaler set': 0x8C0788C0, 'TMU2 start': 0x8C0787F0,
        'TMU2 stop': 0x8C078800, 'TMU2 interrupt set-up': 0x8C07880A, 'TMU2 interrupt off': 0x8C078876,
        'TMU2 interrupt entry': 0x8C0787CC, 'TMU2 count set (writes TCOR2, TCNT2)': 0x8C0788FA,
        'StartCD': 0x8C017BEC, 'StopCD': 0x8C017BBC,
    },
    'U': {
        'title screen': 0x8C05A6F8, 'millisecond clock': 0x8C0170E0, 'pad reader': 0x8C0174FC,
        'TMU2 count read': 0x8C078390, 'TMU2 prescaler set': 0x8C07833C, 'TMU2 start': 0x8C07826C,
        'TMU2 stop': 0x8C07827C, 'TMU2 interrupt set-up': 0x8C078286, 'TMU2 interrupt off': 0x8C0782F2,
        'TMU2 interrupt entry': 0x8C078248, 'TMU2 count set (writes TCOR2, TCNT2)': 0x8C078376,
        'StartCD': 0x8C017AE0, 'StopCD': 0x8C017AB0,
    },
}
BRIEF = ('millisecond clock', 'pad reader')
IP_BASE = 0x8C008000
# IP.BIN's copy of the SDK timer routines: (name, entry, an instruction that loads a timer register, the register)
IP_ROUTINES = [
    ('TMU0 set-up', 0x8C009DEC, 0x8C009DEC, 0xFFD80000),
    ('TMU2 prescaler set', 0x8C00A064, 0x8C00A098, 0xFFD80028),
    ('TMU2 count set (writes TCOR2, TCNT2)', 0x8C00A0A6, 0x8C00A0B0, 0xFFD80020),
    ('TMU2 count read', 0x8C00A0C0, 0x8C00A0C0, 0xFFD80024),
]
STRINGS = ['PRESS START BUTTON', 'Goto DemoMode from Titlescreen!', 'StartCD: %d', 'StopCD',
           'skipping intro screen due to softreset']


def lit(reg, value):
    return ('lit', reg, value)


# (E address, U address, expected E, expected U, description). An int is the exact
# instruction; lit(reg, value) is `mov.l @(disp,PC),Rreg` loading `value`.
def checks(r):
    e, u = ROUTINES['E'], ROUTINES['U']
    return [
        ('title screen', [
            (0x8C05A9AA, 0x8C05A706, 0x6953, 0x6953, 'mov r5,r9: r9 = the caller\'s flag byte'),
            (0x8C05A9C0, 0x8C05A714, 0x2920, 0x2900, 'mov.b rX,@r9: the flag is cleared on entry'),
            (0x8C05A9EA, 0x8C05A73E, lit(0, e['millisecond clock']), lit(0, u['millisecond clock']),
             'the millisecond clock is called'),
            (0x8C05A9F0, 0x8C05A744, lit(10, 600), lit(10, 600), 'r10 = 600 (ms)'),
            (0x8C05A9F2, 0x8C05A746, 0x6E03, 0x6E03, 'mov r0,r14: start = clock()'),
            (0x8C05A9F6, 0x8C05A74A, lit(0, e['millisecond clock']), lit(0, u['millisecond clock']),
             'loop head: now = clock() (r4)'),
            (0x8C05AA2A, 0x8C05A77E, 0x34E8, 0x34E8, 'state 0: sub r14,r4 (now - start)'),
            (0x8C05AA2C, 0x8C05A780, 0x3A47, 0x3A47, 'cmp/gt r4,r10: 600 > (now - start), signed'),
            (0x8C05AA42, 0x8C05A796, 0xEC01, 0xEC01, 'mov #1,r12: fade-in over, state 1'),
            (0x8C05AA44, 0x8C05A798, lit(0, 60000), lit(0, 60000), 'state 1: r0 = 60000 (ms)'),
            (0x8C05AA46, 0x8C05A79A, 0x34E8, 0x34E8, 'sub r14,r4 (now - start)'),
            (0x8C05AA48, 0x8C05A79C, 0x3407, 0x3407, 'cmp/gt r0,r4: (now - start) > 60000, signed'),
            (0x8C05AA4C, 0x8C05A7A0, 0x2998, 0x2998, 'tst r9,r9: only when the caller gave a flag'),
            (0x8C05AA52, 0x8C05A7A6, 0x7031, 0x7031,
             'add #49,r0: the message "Goto DemoMode from Titlescreen!"'),
            (0x8C05AA60, 0x8C05A7B4, 0xE0FF, 0xE0FF, 'mov #-1,r0'),
            (0x8C05AA62, 0x8C05A7B6, 0xEC02, 0xEC02, 'mov #2,r12: fade-out (state 2)'),
            (0x8C05AA64, 0x8C05A7B8, 0x420B, 0x420B, 'jsr @r2: start = clock() again'),
            (0x8C05AA66, 0x8C05A7BA, 0x2900, 0x2900, 'mov.b r0,@r9 (delay slot): flag = FF, the demo'),
            (0x8C05AA6C, 0x8C05A7C0, lit(0, e['pad reader']), lit(0, u['pad reader']),
             'ports 0-3: the pad reader fills a record on the stack'),
            (0x8C05AA74, 0x8C05A7C8, 0x50F7, 0x50F7, 'mov.l @(28,r15),r0: the record\'s button word'),
            (0x8C05AA76, 0x8C05A7CA, 0xC910, 0xC910, 'and #16,r0: Start'),
            (0x8C05AA7E, 0x8C05A7D2, 0xEC02, 0xEC02, 'mov #2,r12: fade-out (state 2), flag left 0'),
            (0x8C05AAB6, 0x8C05A80A, 0xEC03, 0xEC03, 'mov #3,r12: after 600 ms of fade-out, state 3'),
            (0x8C05AAE4, 0x8C05A838, 0x8803, 0x8803, 'cmp/eq #3,r0: the loop ends in state 3 only'),
        ]),
        ('pad reader: Katana button bit 08 (Start) of the "on" word becomes bit 10 of the word at 28', [
            (0x8C017680, 0x8C0175AC, 0x5002, 0x5002, 'mov.l @(8,r0),r0: the peripheral\'s "on" word'),
            (0x8C017682, 0x8C0175AE, 0xC908, 0xC908, 'and #8,r0'),
            (0x8C01768A, 0x8C0175B6, 0xCB10, 0xCB10, 'or #16,r0'),
            (0x8C01768C, 0x8C0175B8, 0x1B07, 0x1A07, 'mov.l r0,@(28,rX)'),
        ]),
        ('millisecond clock: ms += delta / 12500; rest kept; delta = TMU2 reading - last + rest', [
            (0x8C0171D6, 0x8C017102, lit(0, e['TMU2 count read']), lit(0, u['TMU2 count read']),
             'now = the TMU2 count read'),
            (0x8C0171EA, 0x8C017116, lit(12, 12500), lit(12, 12500), 'r12 = 12500 (TMU2 ticks per ms at Pck/4)'),
            (0x8C0171EE, 0x8C01711A, lit(0, 0x8C01650C), lit(0, 0x8C01650C), 'unsigned divide'),
            (0x8C017200, 0x8C01712C, lit(0, 0x8C016658), lit(0, 0x8C016658), 'unsigned remainder'),
        ]),
        ('TMU2 count read: returns FFFFFFFF - TCNT2', [
            (0x8C078914, 0x8C078390, lit(2, 0xFFD80024), lit(2, 0xFFD80024), 'r2 = TCNT2'),
            (0x8C078916, 0x8C078392, 0xE0FF, 0xE0FF, 'mov #-1,r0'),
            (0x8C078918, 0x8C078394, 0x6322, 0x6322, 'mov.l @r2,r3'),
            (0x8C07891A, 0x8C078396, 0x000B, 0x000B, 'rts'),
            (0x8C07891C, 0x8C078398, 0x3038, 0x3038, 'sub r3,r0'),
        ]),
        ('TMU2 prescaler set: TCR2 = (TCR2 & ~7) | r4; other TCR2 bits kept', [
            (0x8C0788EA, 0x8C078366, lit(7, 0xFFD80028), lit(7, 0xFFD80028), 'r7 = TCR2'),
            (0x8C0788EC, 0x8C078368, 0xE3F8, 0xE3F8, 'mov #-8,r3'),
            (0x8C0788F0, 0x8C07836C, 0x2239, 0x2239, 'and r3,r2'),
            (0x8C0788F2, 0x8C07836E, 0x224B, 0x224B, 'or r4,r2'),
            (0x8C0788F4, 0x8C078370, 0x2721, 0x2721, 'mov.w r2,@r7'),
        ]),
        ('TMU2 count set: TCOR2 = FFFFFFFF, TCNT2 = -r4 (the only TCOR2 write in the file)', [
            (0x8C078904, 0x8C078380, lit(2, 0xFFD80020), lit(2, 0xFFD80020), 'r2 = TCOR2'),
            (0x8C078906, 0x8C078382, 0xE3FF, 0xE3FF, 'mov #-1,r3'),
            (0x8C078908, 0x8C078384, 0x2232, 0x2232, 'mov.l r3,@r2'),
            (0x8C07890E, 0x8C07838A, 0x2342, 0x2342, 'mov.l r4,@r3 (TCNT2)'),
        ]),
        ('game start-up: the TMU2 calls', [
            (0x8C016ABA, 0x8C016A42, 0xE400, 0xE400, 'mov #0,r4: Pck/4'),
            (0x8C016AC0, 0x8C016A3E, lit(0, e['TMU2 prescaler set']), lit(0, u['TMU2 prescaler set']),
             'prescaler set'),
            (0x8C016AC6, 0x8C016A44, lit(0, e['TMU2 start']), lit(0, u['TMU2 start']), 'TMU2 start'),
        ]),
        ('the caller: the flag byte, then the demo or the menu', [
            (0x8C033778, 0x8C0334C0, 0x2F00, 0x2F00, 'mov.b r0,@r15: the flag byte on its stack = 0'),
            (0x8C0337C4, 0x8C03350C, lit(0, e['title screen']), lit(0, u['title screen']), 'the title screen'),
            (0x8C0337C8, 0x8C033510, 0x65F3, 0x65F3, 'mov r15,r5: r5 = the flag byte'),
            (0x8C0337CA, 0x8C033512, 0x60F0, 0x60F0, 'mov.b @r15,r0'),
            (0x8C0337D0, 0x8C033518, 0x8B0F, 0x8B0F, 'bf: flag set -> the demo path'),
            (0x8C0337D8, 0x8C033520, lit(0, 0x8C03BBAC), lit(0, 0x8C03B90C), 'flag 0: the menu routine'),
            (0x8C0337F2, 0x8C03353A, lit(0, 0x8C030EE8), lit(0, 0x8C030B4C),
             'flag set: straight to the routine the menu path also calls after the menu'),
        ]),
        ('the two screens before the title: each held 3000 ms on the same clock, or until Start', [
            (0x8C033792, 0x8C0334DA, lit(14, 3000), lit(14, 3000), 'r14 = 3000 (ms), passed as r5'),
            (0x8C033796, 0x8C0334DE, lit(0, 0x8C05AC40), lit(0, 0x8C05A98C), 'the screen routine'),
            (0x8C05ACD6, 0x8C05AA22, lit(0, e['millisecond clock']), lit(0, u['millisecond clock']),
             'now = clock()'),
            (0x8C05ACDC, 0x8C05AA28, 0x30B8, 0x30B8, 'sub r11,r0 (now - shown)'),
            (0x8C05ACDE, 0x8C05AA2A, 0x3096, 0x3096, 'cmp/hi r9,r0: (now - shown) > 3000, unsigned'),
        ]),
        ('the per-frame routine\'s drive poll (Audio64 table entry +84 compared with 6)', [
            (0x8C016EC2, 0x8C016E0A, lit(0, 0x8C0732AC), lit(0, 0x8C073004), 'Audio64 table entry +84'),
            (0x8C016EC8, 0x8C016E10, 0x8806, 0x8806, 'cmp/eq #6,r0'),
        ]),
    ]


def ip_references(data, target):
    words, branches = [], []
    for alias in (0x80000000, 0xA0000000, 0x00000000):
        pat = struct.pack('<I', (target & 0x1FFFFFFF) | alias)
        at = data.find(pat)
        while at >= 0:
            words.append(IP_BASE + at)
            at = data.find(pat, at + 1)
    for off in range(0, len(data) - 1, 2):
        op = struct.unpack_from('<H', data, off)[0]
        if op >> 12 in (0xA, 0xB):
            d = op & 0xFFF
            d = d - 0x1000 if d & 0x800 else d
            if IP_BASE + off + 4 + 2 * d == target:
                branches.append(('bsr ' if op >> 12 == 0xB else 'bra ') + '%08X' % (IP_BASE + off))
    return words, branches


class Program:
    def __init__(self, folder):
        self.path = os.path.join(folder, '1ST_READ.BIN')
        self.data = open(self.path, 'rb').read()
        ip = os.path.join(folder, 'IP.BIN')
        self.ip = open(ip, 'rb').read() if os.path.exists(ip) else None

    def h(self, at):
        return struct.unpack_from('<H', self.data, at - BASE)[0]

    def w(self, at):
        return struct.unpack_from('<I', self.data, at - BASE)[0]

    def check(self, at, expected):
        op = self.h(at)
        if isinstance(expected, tuple):
            _, reg, value = expected
            if op >> 12 != 0xD or (op >> 8 & 15) != reg:
                return False, '%04X' % op
            got = self.w(((at + 4) & ~3) + 4 * (op & 0xFF))
            return got == value, 'mov.l #%08X,r%d' % (got, reg)
        return op == expected, '%04X' % op

    def references(self, target):
        words, loads, branches = [], [], []
        for alias in (0x80000000, 0xA0000000, 0x00000000):
            pat = struct.pack('<I', (target & 0x1FFFFFFF) | alias)
            at = self.data.find(pat)
            while at >= 0:
                words.append(BASE + at)
                at = self.data.find(pat, at + 1)
        aligned = {a for a in words if a % 4 == 0}
        for off in range(0, len(self.data) - 1, 2):
            op = struct.unpack_from('<H', self.data, off)[0]
            pc = BASE + off
            if op >> 12 == 0xD and ((pc + 4) & ~3) + 4 * (op & 0xFF) in aligned:
                loads.append(pc)
            elif op >> 12 in (0xA, 0xB):
                d = op & 0xFFF
                d = d - 0x1000 if d & 0x800 else d
                if pc + 4 + 2 * d == target:
                    branches.append(('bsr ' if op >> 12 == 0xB else 'bra ') + '%08X' % pc)
        return words, loads, branches


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    progs = {'E': Program(argv[0]), 'U': Program(argv[1])}
    for key, p in progs.items():
        print('== %s %s' % (key, os.path.basename(os.path.normpath(os.path.dirname(p.path)))))
        print('1ST_READ.BIN %s bytes, CRC32 %08X, SHA-256 %s; loaded at %08X, ends at %08X' % (
            format(len(p.data), ','), zlib.crc32(p.data), hashlib.sha256(p.data).hexdigest(), BASE,
            BASE + len(p.data)))
        if p.ip is not None:
            print('IP.BIN %s bytes, SHA-256 %s' % (format(len(p.ip), ','), hashlib.sha256(p.ip).hexdigest()))
        for s in STRINGS:
            at = p.data.find(s.encode('ascii'))
            print('  string "%s": %s' % (s, '%08X' % (BASE + at) if at >= 0 else 'not found'))
    print()
    bad = 0
    for title, rows in checks(None):
        print('== ' + title)
        for ea, ua, ee, ue, text in rows:
            ok_e, got_e = progs['E'].check(ea, ee)
            ok_u, got_u = progs['U'].check(ua, ue)
            bad += (not ok_e) + (not ok_u)
            print('  E %08X %-18s U %08X %-18s %s%s' % (ea, got_e, ua, got_u, text,
                                                        '' if ok_e and ok_u else '   MISMATCH'))
    print()
    print('== writes to r12 (the title state) and stores through r9 (the flag) inside the title loop')
    for key, start, end in (('E', 0x8C05A9F6, 0x8C05AAE8), ('U', 0x8C05A74A, 0x8C05A83C)):
        p = progs[key]
        r12, r9 = [], []
        for at in range(start, end, 2):
            op = p.h(at)
            if op >> 8 == 0xEC:
                r12.append('%08X mov #%d,r12' % (at, op & 0xFF if op & 0x80 == 0 else (op & 0xFF) - 256))
            elif (op >> 12 in (0x6, 0x5, 0xD, 0x9, 0x7, 0x4) or (op >> 12 == 0x3 and op & 15 not in (0, 2, 3, 6, 7))
                  or (op >> 12 == 0x2 and op & 15 in (9, 10, 11, 13))) and op >> 8 & 15 == 12:
                r12.append('%08X %04X' % (at, op))
            if op >> 12 == 0x2 and op >> 8 & 15 == 9 and op & 15 in (0, 1, 2):
                r9.append('%08X %04X' % (at, op))
        print('  %s: r12 written at %s; stores through r9: %s' % (key, '; '.join(r12), '; '.join(r9) or 'none'))
    print('  (r12, r9 and r14 are callee-saved under the SH C convention the program follows, so the routines the')
    print('   loop calls hand them back unchanged)')
    print()
    print('== every reference to each routine (words: any alias, any byte offset)')
    for key, p in progs.items():
        for name, target in ROUTINES[key].items():
            words, loads, branches = p.references(target)
            if name in BRIEF:
                print('  %s %s %08X: %d word(s), %d load(s), %d branch(es)' % (
                    key, name, target, len(words), len(loads), len(branches)))
                continue
            print('  %s %s %08X: %d word(s)%s; loaded at %s; %s' % (
                key, name, target, len(words), (' at ' + ' '.join('%08X' % a for a in words)) if words else '',
                ' '.join('%08X' % a for a in loads) or 'nowhere', ', '.join(branches) or 'no branch'))
    print()
    print('== IP.BIN (loaded at 8C008000): its own copy of the timer routines, and who calls them')
    for key, p in progs.items():
        if p.ip is None:
            print('  %s: no IP.BIN beside the program' % key)
            continue
        ip = Program.__new__(Program)
        ip.data = p.ip
        for name, target, at, expected in IP_ROUTINES:
            op = struct.unpack_from('<H', p.ip, at - IP_BASE)[0]
            lit_at = ((at + 4) & ~3) + 4 * (op & 0xFF)
            value = struct.unpack_from('<I', p.ip, lit_at - IP_BASE)[0] if op >> 12 == 0xD else None
            words, branches = ip_references(p.ip, target)
            print('  %s %s %08X (%08X loads %s): %d word(s)%s; %s' % (
                key, name, target, at, '%08X' % value if value is not None else '-', len(words),
                (' at ' + ' '.join('%08X' % a for a in words)) if words else '', ', '.join(branches) or 'no branch'))
            bad += value != expected
    print()
    print('checks: %s' % ('all match' if not bad else '%d MISMATCH' % bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
