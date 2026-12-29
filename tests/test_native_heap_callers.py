#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Marionette Handler J (T2201M): its second heap start, from five callers
(docs/cdda-hidden-start-study.md 3.1 and 7.2).

The game starts its pool again before every mode, through the same 26
instructions as Heisei's and Spec Ops' routine (tests/
test_native_heap_routine.py), here on a DIRECT32 initializer. With
TOY_HEAP_CALLERS=1 the stage proves the routine and its five callers (0x5A)
and points the routine's word at the worker's handler, whose step 2 accepts
any of the row's five returns.

This test runs, in the SH model of tests/test_native_heap_restart.py: the
game's own five callers, routine, initializer, allocate and release (the
supplied original program); the linked handler and release hook from the
built worker; and the production C (K-UI's discovery, the stage's proof and
install, the worker's steps). No game bytes are stored here.

  KUI_MARIONETTE_STARTUP=/path/T2201M/1ST_READ.BIN \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_callers.py

The build directory is a TOY_HEAP_CALLERS=1 build. Without the program or
the build, the tests that need them are skipped and say so.
"""
import ctypes
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402
import test_native_heap_routine as R  # noqa: E402

MARIONETTE = os.environ.get("KUI_MARIONETTE_STARTUP")
U32 = ctypes.c_uint32
BYTES = 1194948
SHA = "68802420f68881ab61c58ee0ed2847aab61cd24518d2dc7a34cddd314ad6e002"
STARTUP, SLOT, ROUTINE, CELL, INIT = 0x8C015D5C, 0x8C018D18, 0x8C018CB0, 0x8C11AB28, 0x8C098348
LOADS = (0x8C0154D6, 0x8C02409C, 0x8C02B2D2, 0x8C050716, 0x8C053D88)
BACKS = (0x8C0154DC, 0x8C0240A2, 0x8C02B2D8, 0x8C050720, 0x8C053D8E)
THROUGH = (2, 3, 3, 2, 3)     # the register each caller loads and calls


def need():
    if not MARIONETTE:
        raise unittest.SkipTest("Not run: supply KUI_MARIONETTE_STARTUP")
    return MARIONETTE


def need_build():
    if not T.BUILD:
        raise unittest.SkipTest("Not run: supply KUI_HEAP_RESTART_BUILD")
    if not T.CALLERS:
        raise unittest.SkipTest("Not run: the build is not a TOY_HEAP_CALLERS=1 build")


class CallersGame(R.RoutineGame):
    """The program in UT's model; its pool starts again through each caller's
    own code, the routine and the handler."""

    def __init__(self, test, path, sr_mask=0):
        self.t, self.lib = test, T.harness()
        self.image, self.sha = T.program(path)
        self.model = T.Model(self.image)
        self.model.sr = (self.model.sr & ~0xF0) | (sr_mask << 4)
        self.read_cb, self.call_cb = T.READ(self._read), T.CALL(self._call)
        self.mutate, self.steps, self.releases = {}, [], []
        self.record, first = (U32 * 18)(), (U32 * 5)()
        test.assertEqual(self.lib.harness_kui_first(self.image, len(self.image), T.LOAD, self.record, first), 0)
        words = (U32 * 18)()
        self.lib.harness_heap_words(self.record, words)
        (_, _, _, _, _, _, self.init, self.startup_slot, _, self.allocate, self.release,
         self.dispatch_cell, self.dispatch_table, self.sentinel, self.cursor_cell,
         self.begin_cell, self.bytes_cell, self.copy_cell) = list(words)
        self.begin, self.heap_bytes = first[3], first[4]
        self.r = dict(startup=STARTUP, slot=SLOT, routine=ROUTINE, cell=CELL, load=LOADS, pr=BACKS)
        self.pr, self.pr2 = BACKS[:2]
        self.row = [len(self.image), STARTUP, SLOT, 0, self.pr]
        for a in (self.sentinel, self.cursor_cell, self.begin_cell, self.bytes_cell, self.copy_cell, CELL):
            test.assertFalse(0x0C3F0000 <= a & 0x1FFFFFFF < 0x0C430000, f"the model's places meet {a:#x}")
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self._first_install()
        self._load_worker()
        self._stage()
        self._arm()

    def state(self):
        """UT's words, less the dispatch cell, which DIRECT32 has none of."""
        words = (self.begin_cell, self.copy_cell, self.bytes_cell, self.sentinel, self.sentinel + 4,
                 self.cursor_cell, self.header, self.header + 4, self.upper, self.upper + 4, SLOT)
        return {a: self.model.read(a) for a in words}

    def _stage(self, mutate_ram=None, sha=None, record=None):
        """The stage's bind and install over a copy of the model's RAM; the
        block's 14 words, with the row's five returns."""
        ram, size = self.lib.harness_ram(), len(self.model.memory)
        ctypes.memmove(ram, bytes(self.model.memory), size)
        if mutate_ram:
            mutate_ram(lambda a, v, n=4: ctypes.memmove(
                ctypes.addressof(ram.contents) + (a & 0x1FFFFFFF) - 0x0C000000, v.to_bytes(n, "little"), n))
        before = ctypes.string_at(ram, size)
        selected = U32()
        result = self.lib.harness_stage(len(self.image), sha or self.sha, record or self.record, 0, self.window,
                                        self.exports(), T.WORKER_DEST, T.WORKER_BYTES, ctypes.byref(selected))
        after = ctypes.string_at(ram, size)
        if result or mutate_ram or sha or record:
            return result, selected.value, before == after
        block = (T.BLOCK & 0x1FFFFFFF) - 0x0C000000
        words = [int.from_bytes(after[block + 4 * i:block + 4 * i + 4], "little") for i in range(14)]
        self.t.assertEqual(words, [SLOT, BACKS[0], self.begin_cell, self.copy_cell, self.init + 12,
                                   self.allocate, self.release, 0, 0, BACKS[1], self.bytes_cell, *BACKS[2:]])
        slot = (SLOT & 0x1FFFFFFF) - 0x0C000000
        changed = {i for i in range(0, size, 4) if after[i:i + 4] != before[i:i + 4]}
        self.t.assertEqual(changed, {slot} | {block + 4 * i for i in range(14)} - {block + 28, block + 32})
        self.model.write(SLOT, self.entry)
        for i, w in enumerate(words):
            self.model.write(T.BLOCK + 4 * i, w)
        return 0, selected.value, False


class RowTests(unittest.TestCase):
    def test_program(self):
        """The row's addresses in the original: the routine's 26 instructions,
        its word and cell; each caller's load and JSR; and that no other
        halfword of the program loads or branches to the routine."""
        image, sha = T.program(need())
        self.assertEqual((len(image), sha.hex()), (BYTES, SHA))

        def half(a):
            return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], "little")

        def word(a):
            return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 4], "little")
        got = [half(ROUTINE + 2 * i) for i in range(26)]
        reg = (got[2] >> 8) & 15
        self.assertIn(reg, (2, 3))
        norm = [(op & 0xFF00 if op >> 12 == 0xD else op) for op in got]
        norm[2], norm[3] = (norm[2] & 0xF0FF) | 0x300, (norm[3] & 0xF0FF) | 0x300
        self.assertEqual(tuple(norm), R.OPS)
        self.assertEqual(T.literal(ROUTINE + 46, got[23]), SLOT)
        self.assertEqual((word(SLOT), word(STARTUP)), (INIT, INIT))
        self.assertEqual(word(T.literal(ROUTINE + 10, got[5])), CELL)
        for load, back, through in zip(LOADS, BACKS, THROUGH):
            self.assertEqual(half(load) & 0xFF00, 0xD000 | through << 8)
            self.assertEqual(word(T.literal(load, half(load))), ROUTINE)
            self.assertEqual(half(back - 4), 0x400B | through << 8)
        loads, branches = [], []
        for at in range(T.LOAD, T.LOAD + (len(image) & ~3), 2):
            op = half(at)
            if op >> 12 == 0xD:
                lit = T.literal(at, op)
                if lit + 4 <= T.LOAD + len(image) and word(lit) & 0x1FFFFFFF == ROUTINE & 0x1FFFFFFF:
                    loads.append(at)
            elif op >> 12 in (0xA, 0xB) and at + 4 + 2 * T.signed(op & 0xFFF, 12) == ROUTINE:
                branches.append(at)
        self.assertEqual((tuple(loads), branches), (LOADS, []))


class CallersTests(unittest.TestCase):
    def setUp(self):
        self.path = need()
        need_build()
        self.places = R.Places()
        self.places.__enter__()
        self.addCleanup(self.places.__exit__)

    def test_record(self):
        """K-UI's own discovery: DIRECT32, the row's start-up slot, the
        initializer; the only routine row is this program's."""
        g = CallersGame(self, self.path)
        self.assertEqual((g.record[2], g.startup_slot, g.init), (3, STARTUP, INIT))
        out, sha = (U32 * 9 * 1)(), (ctypes.c_uint8 * 32 * 1)()
        self.assertEqual(g.lib.harness_routine_rows(out, sha), 1)
        self.assertEqual(list(out[0]), [BYTES, STARTUP, SLOT, ROUTINE, CELL, *LOADS[:2], *BACKS[:2]])
        self.assertEqual(bytes(sha[0]).hex(), SHA)

    def test_starts(self):
        """Each caller's own code starts the heap again, three times over with
        the game's allocations between, at game IMASK 0 and 15. After each,
        the heap is the first install's word for word, the count rises by one
        and nothing writes the worker's bytes."""
        for mask in (0, 15):
            with self.subTest(imask=mask):
                g = CallersGame(self, self.path, mask)
                m, count = g.model, 0
                payload = m.block(g.payload, g.upper - g.payload)
                for turn in range(3):
                    for caller in range(5):
                        first = len(m.writes)
                        held = [g.alloc(0x40 * (i % 7 + 1) + 0x10000 * (caller == 0)) for i in range(20 + turn)]
                        self.assertTrue(all(held))
                        for p in held[::2]:
                            g.free(p)
                        g.start(caller)
                        count += 1
                        touched = [w for w in m.writes[first:] if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                   (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                        self.assertEqual(touched, [], "nothing writes the worker's bytes")
                        self.assertEqual(g.state(), g.snapshot)
                        self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                        block = g.lib.harness_block().contents
                        self.assertEqual((block[7], block[8]), (count, 0))
                        self.assertEqual(m.sr & 0xF0, mask << 4)
                self.assertEqual(count, 15)

    def test_other_return(self):
        """A return that is none of the five: 0x31 at the frame word, EXPECT
        the first return. A stack in neither window: 0x31 at 15."""
        for pr in (T.HALT, BACKS[4] + 2, 0x8C015C80):
            g = CallersGame(self, self.path)
            m = g.model
            m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, pr
            with self.assertRaises(T.Stop) as stop:
                m.go(g.entry, T.HALT)
            e = stop.exception
            self.assertEqual((e.code, e.value, e.expect), (0x31, pr & 0x1FFFFFFF, BACKS[0] & 0x1FFFFFFF))
        g = CallersGame(self, self.path)
        with self.assertRaises(T.Stop) as stop:
            g.start(0, sp=T.BAD_SP)
        self.assertEqual((stop.exception.code, stop.exception.at), (0x31, 15))

    def test_stage(self):
        """A changed word of the routine or of any caller, the routine's word,
        the cell and another start-up slot each refuse with 0x5A; another
        image selects no row and changes nothing."""
        g = CallersGame(self, self.path)
        g.model.write(SLOT, g.init)                          # as before install
        self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))

        def half(a):
            return g.model.read(a, 2)

        def refuses(what, at, value, n=2):
            self.assertEqual(g._stage(mutate_ram=lambda w: w(at, value, n))[0], 0x95A, what)
        for i in range(26):
            refuses(f"instruction {i}", ROUTINE + 2 * i, half(ROUTINE + 2 * i) ^ 0x0100)
        for load, back in zip(LOADS, BACKS):
            refuses("the load's register", load, (half(load) & 0xF0FF) | 0x100)
            refuses("the load's literal", load, half(load) + 1)
            refuses("the call's register", back - 4, half(back - 4) ^ 0x100)
        refuses("the routine's word", SLOT, g.init + 2, 4)
        refuses("the cell", CELL, g.begin + 64, 4)
        record = (U32 * 18)(*g.record)
        record[7] = g.startup_slot + 4
        self.assertEqual(g._stage(record=record)[0], 0x95A, "the start-up slot")
        self.assertEqual(g._stage(sha=bytes([g.sha[0] ^ 1]) + g.sha[1:]), (0, 0, True))


if __name__ == "__main__":
    unittest.main()
