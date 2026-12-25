#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pack-disc hand-over stub as assembled (docs/pack-hook-proof-spec.md, 6.3).

The committed bytes of src/apps/pack_hook_stub.inc run in tests/sh4_mini.py
against the reader of tests/pack_hook_model.py. The sector around them is
authored: 244 bytes that begin with the transfer program's first two
instructions, no byte of a game.
"""
import shutil
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import make_pack_hook_stub as tool
from pack_hook_model import AREA, BORDER, RAM, STEP, VIDEO, Page, Reader, Stuck, machine, pattern, run
from sh4_delay_slots import delayed_branch, validate_delay_slot
from sh4_mini import M32

STUB = tool.committed()
BASE = 0x8CFD2000                     # where the launchers stage the file
OTHER = 0x8CE41020 + 0x2000           # 32-byte aligned, no more
STAGED = 0x8CF00000
FAD, N = 300000 + 150, 32
SEED = 0x4B504831 + FAD
SR = 0x40000000 | 0x300 | 0x50 | 2    # M, Q and S set, mask 5; T comes apart
STATS = {'stack': 0}


def sector_with(stop, flash=3, rounds=64, magic=b'KPH1', count=N):
    code = b'\x7e\xa0\x09\x00' + b'\x09\x00' * 120
    block = magic + struct.pack('<7I', FAD, count, SEED, int(stop), flash, rounds, 0)
    body = code.ljust(0x100, b'\0') + STUB[:4] + block + STUB[4 + len(block):]
    return body.ljust(2048, b'\0')


def spare():
    data = pattern(SEED, 0, N * 512)
    return {FAD + i: data[i * 2048:i * 2048 + 2048] for i in range(N)}


class Case(unittest.TestCase):
    base = BASE

    def start(self, stop=False, sectors=40, staged=STAGED, disc=None, base=None, t=1, reader=None, **block):
        self.at = base or self.base
        header = struct.pack('<6I', 0x47494E53, 1, 0x3AC59E76, 0x2000, staged, sectors)
        self.sector = sector_with(stop, **block)
        self.m = machine(self.at, self.sector, header)
        self.m.sr, self.m.t = SR, t
        self.before = bytes(self.m.ram)
        self.reader = Reader(self.m, spare() if disc is None else disc, **(reader or {}))
        return self.m

    def run_on(self):
        run(self.m, self.reader, self.at + 4)

    def page(self):
        with self.assertRaises(Page) as caught:
            self.run_on()
        self.memory(self.m_n)
        return caught.exception.values

    m_n = N

    def memory(self, n):
        """Only the test area and the tail's scratch and stack changed."""
        tail = self.at - RAM + 0x700
        allowed = [(AREA - RAM, AREA - RAM + n * 2048), (tail, tail + 0x100)]
        at = 0
        for begin, end in sorted(allowed) + [(len(self.before),) * 2]:
            self.assertEqual(self.before[at:begin], bytes(self.m.ram[at:begin]))
            at = end
        if self.reader.calls:
            STATS['stack'] = max(STATS['stack'], self.at + 0x800 - self.reader.lowest_stack)

    def stub_page(self, code, detail, other, n=N):
        """A page of the stub's own: INIT, then the refused request."""
        self.m_n = n
        got = self.page()
        want = ((self.at & 0xFFFF0000) | code << 8 | n, detail, other)
        self.assertEqual(['%08X' % v for v in got], ['%08X' % v for v in (0, 17, *want)])
        self.assertEqual(self.reader.calls[-2], ('INIT', 0, 0))
        self.assertEqual(self.reader.calls[-1], ('REQUEST', 17, want[0] + 150, detail, other, 1))

    def read_calls(self, *reads):
        """The calls as tuples with each read's rounds left out."""
        calls = [c for c in self.reader.calls if c[0] not in ('EXEC', 'CHECK')]
        self.assertEqual(calls, [('INIT', 0, 0)] + [('REQUEST', 17, *r, 0) for r in reads])
        rounds = [c for c in self.reader.calls if c[0] in ('EXEC', 'CHECK')]
        self.assertEqual(rounds[::2], [('EXEC', 0, 0)] * (len(rounds) // 2))
        for i, (name, token, status) in enumerate(rounds[1::2]):
            self.assertEqual((name, status), ('CHECK', self.at + 0x710))
            self.assertIn(token, range(41, 41 + len(reads)))


class Hook(Case):
    def test_pass_mode_reads_twice_compares_and_goes_on(self):
        m = self.start()
        mach, macl = m.mach, m.macl = 0x1234, 0x5678
        self.run_on()
        self.read_calls((FAD, 1, AREA), (FAD + 1, 31, AREA + 0x800))
        self.assertGreater(sum(c[0] == 'EXEC' for c in self.reader.calls), 6)
        self.assertEqual((m.pc, m.pr, m.sr, m.t), (self.at + 4, self.at + 4, SR, 1))
        self.assertEqual((m.mach, m.macl), (mach, macl))
        self.assertEqual(m.video_writes, [(BORDER, 0xFF00), (VIDEO, 0x00160008),
                                          (VIDEO, 0x00160000), (BORDER, 0x00123456)])
        self.assertEqual(bytes(m.ram[AREA - RAM:AREA - RAM + N * 2048]), pattern(SEED, 0, N * 512))
        self.assertEqual(bytes(m.ram[self.at - RAM:self.at - RAM + 0x700]), self.sector[:0x700])
        self.memory(N)

    def test_pass_mode_restores_a_clear_t_and_can_leave_the_flash_out(self):
        m = self.start(t=0, flash=0)
        self.run_on()
        self.assertEqual((m.pr, m.sr, m.t, m.video_writes), (self.at + 4, SR, 0, []))

    def test_stop_mode_ends_on_the_pass_page(self):
        self.start(stop=True)
        self.stub_page(0, 40, STAGED)
        self.assertEqual(self.m.video_writes, [])

    def test_the_test_never_exceeds_the_program_about_to_start(self):
        for sectors, n in ((0, 0), (1, 1), (5, 5), (32, 32), (1000, 32)):
            with self.subTest(sectors=sectors):
                self.start(sectors=sectors, flash=1)
                self.run_on()
                reads = [(FAD, 1, AREA), (FAD + 1, n - 1, AREA + 0x800)]
                if n:
                    self.read_calls(*reads[:1 if n == 1 else 2])
                else:
                    self.assertEqual(self.reader.calls, [])
                self.memory(n)
                self.start(stop=True, sectors=sectors)
                self.stub_page(0, sectors, STAGED, n=n)

    def test_code_1_no_parameter_block(self):
        self.start(magic=b'\0\0\0\0')
        self.stub_page(1, 0, 0, n=0)
        self.start(magic=b'KPH2')
        self.stub_page(1, 0x3248504B, 0, n=0)

    def test_code_2_a_request_not_accepted_and_no_page(self):
        for read in (1, 2):
            for result in (0, -1):
                with self.subTest(read=read, result=result):
                    self.start()
                    self.reader.refuse_silently[read] = result
                    self.stub_page(2, result & M32, read)

    def test_code_3_a_read_that_failed(self):
        for read in (1, 2):
            with self.subTest(read=read):
                self.start()
                self.reader.fail_read[read] = 0x1D
                self.stub_page(3, M32, 0x1D)

    def test_code_4_a_read_that_does_not_finish(self):
        self.start(rounds=3, reader={'per_exec': 512})
        self.stub_page(4, 1, 1536)
        # A read that needs exactly the rounds allowed is not a failure.
        self.start(rounds=4, count=1, reader={'per_exec': 512})
        self.run_on()
        # The first read done, the second out of rounds.
        self.start(rounds=2, reader={'per_exec': 2048})
        self.stub_page(4, 1, 4096)

    def test_code_5_bytes_that_differ(self):
        disc = spare()
        for sector, byte in ((0, 0), (0, 2047), (1, 4), (31, 2047)):
            with self.subTest(sector=sector, byte=byte):
                bad = bytearray(disc[FAD + sector])
                bad[byte] ^= 0x10
                self.start(disc={**disc, FAD + sector: bytes(bad)})
                word = byte & ~3
                self.stub_page(5, sector * 2048 + word, int.from_bytes(bad[word:word + 4], 'little'))
        # Two sectors in each other's place.
        self.start(disc={**disc, FAD + 7: disc[FAD + 8], FAD + 8: disc[FAD + 7]})
        self.stub_page(5, 7 * 2048, (SEED + 8 * 512 * STEP) & M32)

    def test_code_6_something_staged_where_the_test_reads(self):
        end = AREA + N * 2048
        self.start(staged=end - 4)
        self.stub_page(6, end - 4, 40)
        self.assertEqual([c[0] for c in self.reader.calls], ['INIT', 'REQUEST'])
        self.start(staged=end)
        self.run_on()
        # The transfer file itself below the end of the test, then just above.
        self.start(base=end - 0x20 + 0x2000)
        self.stub_page(6, STAGED, 40)
        self.start(base=end + 0x2000)
        self.run_on()

    def test_the_reader_refuses_a_real_read(self):
        disc = spare()
        del disc[FAD + 9]
        self.start(disc=disc)
        self.assertEqual(self.page(), (0, 17, FAD + 1 - 150, 31, AREA + 0x800))
        self.start(disc={})
        self.assertEqual(self.page(), (0, 17, FAD - 150, 1, AREA))

    def test_a_reader_without_the_page_leaves_a_colour(self):
        for stop, colour in ((True, 0xFF00), (False, 0xFF0000)):
            with self.subTest(stop=stop):
                self.start(stop=stop, **({} if stop else {'magic': b'none'}))
                self.reader.no_page = True
                with self.assertRaises(Stuck):
                    self.run_on()
                self.assertEqual(self.m.video_writes, [(BORDER, colour), (VIDEO, 0x00160008)])
                self.memory(N if stop else 0)


class HookElsewhere(Hook):
    """The same at a load address that is not 64 KiB aligned."""
    base = OTHER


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
        self.assertLessEqual(len(STUB), 0x600)
        self.assertEqual(STUB[4:36], bytes(32))
        self.assertEqual(struct.unpack_from('<H', STUB)[0] >> 12, 0xA)

    def test_only_the_instructions_the_rules_allow(self):
        end = STUB.index(b'KPH1')
        words = struct.unpack('<%dH' % (end // 2), STUB[:end])
        for i, word in enumerate(words):
            if 2 <= i < 18:
                continue
            low, tail = word & 15, word & 0xFF
            self.assertNotEqual(word >> 12, 0xF, 'an FPU instruction at %#x' % (2 * i))
            self.assertNotIn(word, (0x002B, 0x001B), 'rte or sleep at %#x' % (2 * i))
            self.assertFalse(word >> 12 == 0 and low in (7, 0xF) or word >> 12 == 4 and low == 0xF or
                             word >> 12 == 2 and low in (0xE, 0xF) or word >> 12 == 3 and low in (5, 0xD),
                             'a multiply at %#x' % (2 * i))
            if word >> 12 == 4 and low == 0xE:
                self.assertEqual(tail, 0x0E, 'ldc to another register than SR at %#x' % (2 * i))
            if delayed_branch(word):
                validate_delay_slot(words[i + 1], 2 * i)


class Stack(Case):
    def test_half_the_stack_stays_free(self):
        self.start()
        self.run_on()
        self.memory(N)
        self.start(rounds=1)
        self.stub_page(4, 1, 10240)
        self.assertLessEqual(STATS['stack'], 224 // 2)
        print('stub: %d bytes of 1536; deepest stack %d of 224 bytes, the reader\'s 36 included'
              % (len(STUB), STATS['stack']))


if __name__ == '__main__':
    unittest.main()
