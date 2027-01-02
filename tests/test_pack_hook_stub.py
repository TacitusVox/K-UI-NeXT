#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pack-disc hand-over stub as committed (docs/pack-quake3-background-spec.md, 7.1).

The bytes of src/apps/pack_hook_stub.inc run in tests/sh4_mini.py against the
delivered standalone New reader, whose own code makes the interrupt route
before and after. The programs and the transfer file are authored: no byte of
a game is here. tests/test_pack_hook_original.py runs the owner's files.
"""
import random
import re
import shutil
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import make_pack_hook_stub as tool
from pack_hook_model import BLOCK, FLAG, LOAD, VBR, Hand, parameters, place, poke, word
from sh4_delay_slots import delayed_branch, validate_delay_slot

STUB = tool.committed()
SOURCE = 0x53524431
OTHER = 0x8CFD8800                      # another place for the transfer file
TRANSFER = bytes(0x2000) + b'\x00\xb0\x09\x00' + b'\x09\x00' * 120   # its first two instructions, then nops


class Program:
    """Its four interrupt roles and a word that holds the restart byte's address."""

    def __init__(self, seed, staged, size, family, exit_word):
        self.staged, self.exit_word = staged, exit_word
        self.roles = tuple(LOAD + family + offset for offset in (0x0, 0x8C, 0x1F4, -0x130))
        data = bytearray(random.Random(seed).randbytes(size))
        struct.pack_into('<I', data, exit_word, FLAG)
        struct.pack_into('<I', data, family + 88, self.roles[1])   # the vector's own word for its handler
        self.data, self.sectors = bytes(data), (size + 2047) // 2048
        self.row = (staged, self.sectors, *self.roles, exit_word, 0)

    def start(self, hand):
        """As the transfer's copy leaves it, and as its own start makes its table."""
        m = hand.m
        place(m, LOAD, bytes(m.ram[self.staged & 0xFFFFFF:][:self.sectors * 2048]))
        vector, normal, _, original = self.roles
        for i in range(24):
            poke(m, VBR + 0x600 + 4 * i, word(m, vector + 4 * i))
        poke(m, VBR + 0x658, normal)
        poke(m, VBR + 0x25C, original)
        poke(m, VBR + 0x260, original)


LAUNCHER = Program(1, 0x8CF80000, 40000, 0x4000, 0x100)
INTRO = Program(2, 0x8CF70000, 174 * 2048 - 700, 0x3DEF8, 0x238D4)
GAME = Program(3, 0x8CE80000, 643 * 2048, 0x118054, 0x10DFF8)
ROWS = (INTRO.row, GAME.row)


def sector_with(rows=ROWS, **block):
    body = TRANSFER[0x2000:]
    body = b'\x7e\xa0' + body[2:]
    stub = STUB[:4] + parameters(rows, **block) + STUB[148:]
    return (body.ljust(0x100, b'\0') + stub).ljust(2048, b'\0')


class Case(unittest.TestCase):
    def launcher(self):
        hand = Hand(LAUNCHER.roles)
        place(hand.m, LAUNCHER.staged, LAUNCHER.data)
        LAUNCHER.start(hand)
        hand.first_call()
        self.assertTrue(hand.bound())
        return hand

    def stage(self, hand, program, block=BLOCK, sectors=None, **sector):
        hand.stage(program.staged, program.data, TRANSFER, sector_with(**sector), block, sectors)


class HandOver(Case):
    block = BLOCK

    def test_two_hand_overs_in_a_row(self):
        hand = self.launcher()
        code = bytes(hand.m.ram[0x4000:0x6F00])
        for program in (INTRO, GAME):
            with self.subTest(sectors=program.sectors):
                m = hand.m
                self.stage(hand, program, self.block)
                before, stack = bytes(m.ram), m.r[15]
                log = hand.through_stub(self.block)
                self.assertEqual([tuple(map(hex, w)) for w in log],
                                 [tuple(map(hex, w)) for w in hand.writes(program.staged, program.roles, program.exit_word)])
                # The route's line goes to memory before the magic says it is valid, then the magic's.
                self.assertEqual(m.cache_ops, [('ocbp', hand.region + 0x530), ('ocbp', hand.region)])
                self.assertEqual(m.pushed, [0] * 8 + [1, 2])
                self.assertEqual((m.sr, m.r[15]), (0x400000F0, stack))
                # Nothing else changed.
                after = bytearray(m.ram)
                for address, _ in log:
                    at = address & 0xFFFFFF
                    after[at:at + 4] = before[at:at + 4]
                self.assertEqual(bytes(after), before)
                self.assertFalse(hand.bound())
                program.start(hand)
                hand.first_call()
                self.assertTrue(hand.bound())
                self.assertEqual(word(m, LOAD + program.exit_word), hand.exports)
                self.assertNotEqual(m.ram[hand.exports & 0xFFFFFF], 1)
                self.assertEqual(bytes(m.ram[0x4000:0x6F00]), code)

    def test_without_the_stub_there_is_no_route(self):
        hand = self.launcher()
        self.stage(hand, INTRO, self.block)
        INTRO.start(hand)
        hand.first_call()
        self.assertFalse(hand.bound())

    def test_interrupts_open_at_entry(self):
        hand = self.launcher()
        self.stage(hand, INTRO, self.block)
        hand.m.sr = 0x40000302
        self.assertEqual(len(hand.through_stub(self.block)), 10)
        self.assertEqual(hand.m.sr & 0x700003F2, 0x400003F2)


class HandOverElsewhere(HandOver):
    block = OTHER


class Refuse(Case):
    def nothing(self, name, *changes, program=INTRO, sectors=None, **sector):
        with self.subTest(name):
            hand = self.launcher()
            for change in changes:
                poke(hand.m, *change)
            self.stage(hand, program, sectors=sectors, **sector)
            before = bytes(hand.m.ram)
            self.assertEqual(hand.through_stub(), [])
            self.assertEqual(bytes(hand.m.ram), before)

    def test_each_mismatch_writes_nothing(self):
        hand = self.launcher()
        e, r, cell = hand.exports, hand.region, word(hand.m, hand.exports + 16)
        self.nothing('wrong magic in the parameter block', magic=b'KPH1')
        self.nothing('no rows', count=0)
        self.nothing('five rows', count=5)
        self.nothing('a negative number of rows', count=0xFFFFFFFF)
        self.nothing('no row for this program', rows=(GAME.row,))
        self.nothing('a row past the count', rows=(GAME.row, INTRO.row), count=1)
        self.nothing('the right place, another size', sectors=INTRO.sectors + 1)
        self.nothing('exports not on a word', (0x8C004024, e + 1))
        self.nothing('exports above', (0x8C004024, 0x8C010000))
        self.nothing('exports in the last line', (0x8C004024, 0x8C007FE4))
        self.nothing('exports below', (0x8C004024, 0x8C003FFC))
        self.nothing('exports of another kind', (e, 0))
        self.nothing('exports of another version', (e + 4, 2))
        self.nothing('exports of another size', (e + 8, 24))
        self.nothing('region cell outside', (e + 16, 0x0C000000))
        self.nothing('region cell not on a word', (e + 16, cell + 2))
        self.nothing('region outside', (cell, 0x8C010000))
        self.nothing('region not on a line', (cell, r + 4), (r + 4 + 16, SOURCE))
        self.nothing('the route words outside', (cell, 0x8C007C00), (0x8C007C00 + 16, SOURCE))
        self.nothing('no source words', (r + 16, 0))

    def test_every_row_is_looked_at(self):
        filler = (0x8C100000, 1, 4, 8, 12, 16, 0, 0)
        hand = self.launcher()
        self.stage(hand, INTRO, rows=(filler, filler, filler, INTRO.row))
        self.assertEqual(hand.through_stub(), hand.writes(INTRO.staged, INTRO.roles, INTRO.exit_word))

    def test_an_exit_word_that_is_not_there(self):
        for name, offset in (('another word', INTRO.exit_word - 4), ('not on a word', INTRO.exit_word + 2), ('none', 0)):
            with self.subTest(name):
                hand = self.launcher()
                row = INTRO.row[:6] + (offset, 0)
                self.stage(hand, INTRO, rows=(row,))
                self.assertEqual(hand.through_stub(), hand.writes(INTRO.staged, INTRO.roles, 0)[:-1])
                self.assertEqual(word(hand.m, INTRO.staged + INTRO.exit_word), FLAG)
                INTRO.start(hand)
                hand.first_call()
                self.assertTrue(hand.bound())


class Object(unittest.TestCase):
    def test_the_committed_array_is_the_source(self):
        found = [t for t in (str(ROOT / '.deps/sh-elf/bin/sh-elf-as'), shutil.which('sh-elf-as'),
                             shutil.which('sh4-linux-gnu-as')) if t and Path(t).exists()]
        if not found:
            self.skipTest('no SH assembler here')
        for assembler in found:
            # assemble() refuses relocations, data outside .text and more
            # than fits before offset 700h.
            self.assertEqual(tool.array(tool.assemble(assembler)), tool.OUTPUT.read_text(), assembler)

    def test_size_and_shape(self):
        self.assertLessEqual(len(STUB), 1536)
        self.assertEqual(struct.unpack_from('<H', STUB)[0] >> 12, 0xA)
        self.assertEqual(STUB[4:148], bytes(144))

    def test_the_constants_are_the_readers(self):
        runtime = (ROOT / 'include/kui/native_sdk_sci_runtime.h').read_text()
        source = (ROOT / 'include/kui/native_standalone_reader.h').read_text()
        stub = tool.SOURCE.read_text()

        def header(text, name):
            return int(re.search(r'#define %s (?:UINT32_C\()?(\w+)' % name, text).group(1).rstrip('u'), 0)

        def sdk(name):
            return header(runtime, 'KUI_NATIVE_SDK_SCI_' + name)

        def mine(label):
            return int(re.search(r'^%s:\s+\.(?:long|word)\s+(\w+)' % label, stub, re.M).group(1), 0)

        self.assertEqual(mine('exports'), 0x8C004000 + sdk('DESCRIPTOR_ENTRY_OFFSET'))
        self.assertEqual(mine('kind'), sdk('DESCRIPTOR_MAGIC'))
        self.assertEqual((sdk('DESCRIPTOR_VERSION'), sdk('DESCRIPTOR_BYTES')), (1, 20))
        self.assertRegex(stub, r'@\(4,r10\),r0\n\s+cmp/eq\s+#1,r0')
        self.assertRegex(stub, r'@\(8,r10\),r0\n\s+cmp/eq\s+#20,r0')
        self.assertEqual(mine('source'), header(source, 'KUI_NATIVE_STANDALONE_SOURCE_MAGIC'))
        self.assertEqual(header(source, 'KUI_NATIVE_STANDALONE_SOURCE_OFFSET'), 0)
        self.assertEqual(mine('route'), sdk('COOKIE_OFFSET'))
        self.assertEqual((sdk('DEFAULT_OFFSET'), sdk('VBR_OFFSET')), (mine('route') + 4, mine('route') + 8))

    def test_only_the_instructions_the_rules_allow(self):
        end = STUB.index(b'KPH2')
        words = struct.unpack('<%dH' % (end // 2), STUB[:end])
        for i, op in enumerate(words):
            if 2 <= i < 74:
                continue
            at = 'at %#x' % (2 * i)
            self.assertNotEqual(op >> 12, 0xF, 'an FPU instruction ' + at)
            self.assertNotIn(op, (0x002B, 0x001B), 'rte or sleep ' + at)
            self.assertFalse(op >> 12 in (2, 4, 6) and 15 in (op >> 8 & 15, op >> 4 & 15) and op >> 12 != 4,
                             'the stack ' + at)
            self.assertNotIn(op & 0xF0FF, (0x4022, 0x4026, 0x4003, 0x4007), 'the stack ' + at)
            if op & 0xF00F == 0x400E:
                self.assertEqual(op & 0xFF, 0x0E, 'ldc to another register than SR ' + at)
            if delayed_branch(op):
                validate_delay_slot(words[i + 1], 2 * i)


if __name__ == '__main__':
    unittest.main()
