#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Marionette Handler J (T2201M): the proposed five-caller row for its second
heap start (docs/cdda-hidden-start-study.md), run on the host.

Usage: python3 -I restart_callers.py TREE BUILD PROGRAM
  TREE     SCRATCH/rows of trees.sh (restart-callers.patch applied)
  BUILD    a finished build folder of any reader made with TOY_HEAP_DIRECT=1
           (reader g of ../cdda-run-fix/recipes has it through TOY_BURRRN=1):
           its linked release hook and restart handler run here. The handler's
           source, src/loader/vmu_native_passive_hooks.S, is not changed by
           the patch
  PROGRAM  T2201M's 1ST_READ.BIN, read in place

In the SH model of tests/test_native_heap_restart.py it runs the game's own
five callers, its restart routine, initializer, allocate and release, the
linked handler, and the production C with the patch (the stage's proof and
install, the worker's steps). It prints addresses, counts and answers only.
"""
import ctypes
import sys
import unittest
from pathlib import Path

TREE, BUILD, PROGRAM = Path(sys.argv[1]).resolve(), sys.argv[2], sys.argv[3]
import os  # noqa: E402
os.environ["KUI_HEAP_RESTART_BUILD"] = BUILD
sys.path[:0] = [str(TREE / "tests"), str(TREE / "tools")]
import test_native_heap_restart as T  # noqa: E402
import test_native_heap_routine as R  # noqa: E402

# The tests look for TOY_HEAP_DIRECT=1 in the build's record. Reader g has the
# replay without that line, and so will the new reader (TOY_HEAP_CALLERS=1).
if not T.DIRECT:
    T.DIRECT = True
    T.FLAGS.append("-DKUI_NATIVE_HEAP_RESTART_DIRECT=1")
T.FLAGS.append("-DKUI_NATIVE_HEAP_RESTART_CALLERS=1")
T.BLOCK_WORDS = 14
U32 = ctypes.c_uint32
LOADS = (0x8C0154D6, 0x8C02409C, 0x8C02B2D2, 0x8C050716, 0x8C053D88)
BACKS = (0x8C0154DC, 0x8C0240A2, 0x8C02B2D8, 0x8C050720, 0x8C053D8E)
ROW = dict(startup=0x8C015D5C, slot=0x8C018D18, routine=0x8C018CB0, cell=0x8C11AB28, load=LOADS, pr=BACKS)


class Game(R.RoutineGame):
    def __init__(self, test, sr_mask=0):
        self.t, self.lib = test, T.harness()
        self.image, self.sha = T.program(PROGRAM)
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
        self.r, self.pr, self.pr2 = ROW, BACKS[0], BACKS[1]
        self.row = [len(self.image), ROW["startup"], ROW["slot"], 0, self.pr]
        for a in (self.sentinel, self.cursor_cell, self.begin_cell, self.bytes_cell, self.copy_cell, ROW["cell"]):
            test.assertFalse(0x0C3F0000 <= a & 0x1FFFFFFF < 0x0C430000)
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self._first_install()
        self._load_worker()
        self._stage()
        self._arm()

    def state(self):
        """A DIRECT32 heap's words (it has no dispatch cell)."""
        words = (self.begin_cell, self.copy_cell, self.bytes_cell, self.sentinel, self.sentinel + 4,
                 self.cursor_cell, self.header, self.header + 4, self.upper, self.upper + 4, ROW["slot"])
        return {a: self.model.read(a) for a in words}

    def _stage(self, mutate_ram=None, sha=None):
        ram = self.lib.harness_ram()
        size = len(self.model.memory)
        ctypes.memmove(ram, bytes(self.model.memory), size)
        if mutate_ram:
            mutate_ram(lambda a, v, n=4: ctypes.memmove(
                ctypes.addressof(ram.contents) + (a & 0x1FFFFFFF) - 0x0C000000, v.to_bytes(n, "little"), n))
        before = ctypes.string_at(ram, size)
        selected = U32()
        result = self.lib.harness_stage(len(self.image), sha or self.sha, self.record, 0, self.window,
                                        self.exports(), T.WORKER_DEST, T.WORKER_BYTES, ctypes.byref(selected))
        after = ctypes.string_at(ram, size)
        if result or mutate_ram or sha:
            return result, selected.value, before == after
        block = (T.BLOCK & 0x1FFFFFFF) - 0x0C000000
        words = [int.from_bytes(after[block + 4 * i:block + 4 * i + 4], "little") for i in range(14)]
        self.t.assertEqual(words, [ROW["slot"], BACKS[0], self.begin_cell, self.copy_cell, self.init + 12,
                                   self.allocate, self.release, 0, 0, BACKS[1], self.bytes_cell, *BACKS[2:]])
        slot = (ROW["slot"] & 0x1FFFFFFF) - 0x0C000000
        changed = {i for i in range(0, size, 4) if after[i:i + 4] != before[i:i + 4]}
        self.t.assertEqual(changed, {slot} | {block + 4 * i for i in range(14)} - {block + 28, block + 32})
        self.model.write(ROW["slot"], self.entry)
        for i, w in enumerate(words):
            self.model.write(T.BLOCK + 4 * i, w)
        return 0, selected.value, False


class Tests(unittest.TestCase):
    def setUp(self):
        self.places = R.Places()
        self.places.__enter__()
        self.addCleanup(self.places.__exit__)

    def test_record(self):
        """The record K-UI's own discovery gives, and its first call."""
        g = Game(self)
        self.assertEqual((g.record[2], g.startup_slot, g.init), (3, ROW["startup"], 0x8C098348))
        print("\nrecord: family", g.record[2], "initializer %08X allocate %08X release %08X pool %08X + %08X lease %08X + %X"
              % (g.init, g.allocate, g.release, g.begin, g.heap_bytes, g.payload, g.upper - g.payload))

    def test_restarts(self):
        """Each caller's own code starts the heap again, three times over with
        the game's allocations between; the heap is as the first install left
        it, the reader's bytes are untouched, and the count goes up by one."""
        for mask in (0, 15):
            g = Game(self, mask)
            m, count = g.model, 0
            payload = m.block(g.payload, g.upper - g.payload)
            for turn in range(3):
                for caller in range(5):
                    held = [g.alloc(0x40 * (i % 7 + 1) + 0x10000 * (caller == 0)) for i in range(20 + turn)]
                    self.assertTrue(all(held))
                    for p in held[::2]:
                        g.free(p)
                    first = len(m.writes)
                    g.start(caller)
                    count += 1
                    touched = [w for w in m.writes[first:] if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                               (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                    self.assertEqual(touched, [])
                    self.assertEqual(g.state(), g.snapshot)
                    self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                    block = g.lib.harness_block().contents
                    self.assertEqual((block[7], block[8]), (count, 0))
                    self.assertEqual(m.sr & 0xF0, mask << 4)
            print("\nrestarts: game IMASK %d, %d starts from 5 callers, heap and reader memory as after the first" % (mask, count))

    def test_other_return(self):
        """A return that is none of the five stops at step 2, 0x31."""
        g = Game(self)
        m = g.model
        m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, T.HALT
        with self.assertRaises(T.Stop) as stop:
            m.go(g.entry, T.HALT)
        self.assertEqual(stop.exception.code, 0x31)

    def test_stage_refusals(self):
        """A changed word of the routine or of any caller refuses with 0x5A;
        another image selects no row and changes nothing."""
        g = Game(self)
        g.model.write(ROW["slot"], g.init)
        half = lambda a: g.model.read(a, 2)  # noqa: E731
        n = 0
        for i in range(26):
            at = ROW["routine"] + 2 * i
            self.assertEqual(g._stage(lambda w: w(at, half(at) ^ 0x0100, 2))[0], 0x95A)
            n += 1
        for load, back in zip(LOADS, BACKS):
            self.assertEqual(g._stage(lambda w: w(load, (half(load) & 0xF0FF) | 0x100, 2))[0], 0x95A)
            self.assertEqual(g._stage(lambda w: w(load, half(load) + 1, 2))[0], 0x95A)
            self.assertEqual(g._stage(lambda w: w(back - 4, half(back - 4) ^ 0x100, 2))[0], 0x95A)
            n += 3
        self.assertEqual(g._stage(lambda w: w(ROW["slot"], g.init + 2))[0], 0x95A)
        self.assertEqual(g._stage(lambda w: w(ROW["cell"], g.begin + 64))[0], 0x95A)
        sha = bytes([g.sha[0] ^ 1]) + g.sha[1:]
        self.assertEqual(g._stage(sha=sha), (0, 0, True))
        print("\nstage: %d changed words refused with 0x5A; another image selects no row" % (n + 2))


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0], "-v"])
