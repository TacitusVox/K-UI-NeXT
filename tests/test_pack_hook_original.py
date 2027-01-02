#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pack-disc hook against the owner's Quake III Arena (US) files
(docs/pack-quake3-background-spec.md, 7.4). Run by hand:

    KUI_PACK_HOOK_ORIGINAL=FOLDER python3 tests/test_pack_hook_original.py [find|chain|moved|plain|rows ...]

FOLDER holds IP.BIN, 1ST_READ.BIN, GINXFER.BIN, QUAKE3/INTRO.BIN and
QUAKE3/Q3_USA.BIN. They are private and never committed: this test holds
addresses in them and no byte of them. Without the folder it runs nothing,
says so, and exits with 77; a pass exits with 0. chain, moved and plain take
about 15 seconds each and can run at the same time.

The sector is the one K-UI's own C code makes from its row and the committed
stub. The reader is the delivered standalone New reader. The transfer code, and
each program's own routine that installs its interrupt table, run in
tests/sh4_mini.py. No cache, interrupt, disc or card is modelled.
"""
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from pack_hook_model import BLOCK, FIRMWARE, FLAG, LOAD, PAGE, STACK, VBR, Hand, parameters, place, word

NOT_RUN = 77
FILES = dict(launcher='1ST_READ.BIN', intro='QUAKE3/INTRO.BIN', game='QUAKE3/Q3_USA.BIN', transfer='GINXFER.BIN')
# Routines in the programs: the one that installs the interrupt table, and the exit routine.
INSTALL = dict(launcher=0x8C022378, intro=0x8C041D6C, game=0x8C11F81C)
LEAVE = dict(intro=0x8C033884, game=0x8C11DFA8)


class Owner:
    def __init__(self, folder):
        self.file = {who: (Path(folder) / name).read_bytes() for who, name in FILES.items()}
        with tempfile.TemporaryDirectory() as work:
            binary, sector = Path(work) / 'original', Path(work) / 'sector'
            subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=address,undefined', '-I', str(ROOT / 'include'), '-o', str(binary),
                            str(ROOT / 'tests/pack_hook_original.c')] +
                           [str(ROOT / 'src/core' / name) for name in
                            ('pack_hook.c', 'retail_image.c', 'hash.c', 'data.c', 'native_sdk_sci_family.c')], check=True)
            # It checks the row: the files' hashes, and K-UI's own search for the four addresses.
            lines = subprocess.run([str(binary), str(folder), str(sector)], check=True, capture_output=True,
                                   text=True).stdout.splitlines()
            self.sector = sector.read_bytes()
        self.roles = {'launcher': tuple(int(w, 16) for w in lines[0].split()[1:])}
        self.staged, self.exit = {}, {}
        for who, line in zip(('intro', 'game'), lines[1:], strict=True):
            staged, sectors, *roles, exit_word = line.split()[1:]
            self.staged[who] = int(staged, 16)
            assert int(sectors) == (len(self.file[who]) + 2047) // 2048
            self.roles[who], self.exit[who] = tuple(int(w, 16) for w in roles), int(exit_word, 16)

    def launcher(self):
        hand = Hand(self.roles['launcher'])
        place(hand.m, LOAD, self.file['launcher'])
        self.begin(hand, 'launcher')
        assert hand.bound()
        return hand

    def begin(self, hand, who):
        """The program's own routine for its interrupt table, then its first disc call."""
        hand.m.sr = 0x40000000
        hand.m.call(INSTALL[who], 0, 0, stack=STACK)
        hand.first_call()

    def stage(self, hand, who, sector=None, block=BLOCK):
        hand.stage(self.staged[who], self.file[who], self.file['transfer'], sector, block)

    def transfer(self, hand, who):
        """The transfer code to the program's start; the bytes that differ from its file."""
        m = hand.m
        m.rte = False
        m.go({0xAC010000})
        assert m.rte and m.vbr == m.r[15] == VBR
        now = m.ram[0x10000:0x10000 + len(self.file[who])]
        return [i for i, (a, b) in enumerate(zip(now, self.file[who])) if a != b]

    def leaving(self, hand, who):
        """The program's exit routine, with the byte its launcher set to 1."""
        m = hand.m
        keep = bytes(m.ram[:0x10000]), m.r[:], m.sr, m.pr, m.pc
        m.ram[FLAG & 0xFFFFFF], m.ram[(FLAG & 0xFFFFFF) + 2] = 1, 0
        m.sr, m.pc, m.pr, m.r[15] = 0x400000F0, LEAVE[who], LOAD, STACK
        m.go({PAGE, FIRMWARE}, 1000)
        end = ('return page' if m.pc == PAGE else 'firmware', m.r[4])
        m.ram[:0x10000], m.r, m.sr, m.pr, m.pc = keep
        return end


def find(o):
    """The row, checked on the way in by tests/pack_hook_original.c."""
    assert o.sector[:2] == b'\x7e\xa0' and o.sector[2:244] == o.file['transfer'][0x2002:]
    print('find: the row is these files\', and K-UI\'s search finds its addresses in each program')


def chain(o, block=BLOCK):
    hand = o.launcher()
    code = bytes(hand.m.ram[0x4000:0x6F00])
    for who in ('intro', 'game'):
        o.stage(hand, who, o.sector, block)
        assert hand.through_stub(block) == hand.writes(o.staged[who], o.roles[who], o.exit[who])
        changed, at = o.transfer(hand, who), o.exit[who]
        assert word(hand.m, LOAD + at) == hand.exports
        rest = [i for i in changed if not at <= i < at + 4]
        assert len(rest) == (50 if who == 'intro' else 0), len(rest)    # the intro's context block
        assert not hand.bound()
        o.begin(hand, who)
        assert hand.bound() and bytes(hand.m.ram[0x4000:0x6F00]) == code
        end = o.leaving(hand, who)
        assert end == ('return page', 1), end
        print('%s, transfer file at %08X: ten writes, the route made again, leaving ends on the %s, R4=%d'
              % ((who, block) + end))


def moved(o):
    chain(o, 0x8CFD8800)


def plain(o):
    """Without the hook: no route, and the firmware is called."""
    hand = o.launcher()
    for who in ('intro', 'game'):
        o.stage(hand, who)
        hand.m.go({BLOCK + 0x2004}, 10)
        o.transfer(hand, who)
        o.begin(hand, who)
        assert not hand.bound() and word(hand.m, VBR + 0x25C) == o.roles[who][3]
        end = o.leaving(hand, who)
        assert end == ('firmware', 3), end
        print('%s without the hook: no route, leaving ends in the %s, R4=%d' % ((who,) + end))


def rows(o):
    """A wrong address is never installed. The program is placed, not copied by the transfer code."""
    for who in ('intro', 'game'):
        good, other = o.roles[who], o.roles['game' if who == 'intro' else 'intro']
        cases = [(name, tuple(v + 4 * (i == j) for j, v in enumerate(good)))
                 for i, name in enumerate(('vector', 'normal', 'fpu', 'original'))]
        cases += [("the other program's row", other), ("the launcher's row", o.roles['launcher'])]
        for name, wrong in cases:
            hand = o.launcher()
            m, count = hand.m, (len(o.file[who]) + 2047) // 2048
            row = (o.staged[who], count) + wrong + (0, 0)
            o.stage(hand, who, o.sector[:0x104] + parameters([row]) + o.sector[0x194:])
            assert len(hand.through_stub()) == 9
            place(m, LOAD, o.file[who])
            m.sr = 0x40000000
            m.call(INSTALL[who], 0, 0, stack=STACK)
            table = bytes(m.ram[0xF400:0x10000])
            hand.first_call()
            made = hand.bound()
            # These programs use `normal`, so a wrong `fpu` does no harm.
            assert made == (name == 'fpu'), (who, name, made)
            assert made or table == bytes(m.ram[0xF400:0x10000])
        print('%s: %d wrong rows; a route only with the wrong fpu address, which the program does not use' % (who, len(cases)))


PARTS = dict(find=find, chain=chain, moved=moved, plain=plain, rows=rows)


def main():
    folder = os.environ.get('KUI_PACK_HOOK_ORIGINAL')
    if not folder:
        print("NOT RUN: KUI_PACK_HOOK_ORIGINAL does not name the owner's files; this is not a pass")
        return NOT_RUN
    owner = Owner(folder)
    for name in sys.argv[1:] or PARTS:
        PARTS[name](owner)
    print('PASS the pack hook on the original files: ' + ' '.join(sys.argv[1:] or PARTS))
    return 0


if __name__ == '__main__':
    sys.exit(main())
