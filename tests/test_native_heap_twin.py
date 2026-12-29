#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Shutokou Battle's trial disc (Japan, 6107134): a second copy of the whole
system start-up (docs/cdda-shutokou-trial-study.md 7.2).

The program starts cold through its first copy and, at each restart, through
the second, which has its own word for the same DIRECT32 initializer. With
TOY_TWIN_START=1 the stage proves that copy's call, five instructions between
the load and a JSR through R2 (0x5C), and points its word at the worker's
handler; the handler, the worker and the replay are TOY_HEAP_DIRECT's.

This test runs, in the SH model of tests/test_native_heap_direct.py: the
game's own second copy from its return out of the hardware set-up (8C010366)
to the return of its heap call (8C01038C), its initializer, allocate and
release (the supplied original program); the linked handler and release hook
from the built worker; and the production C. No game bytes are stored here.

  KUI_SHUTOKOU_TRIAL_STARTUP=/path/6107134/1ST_READ.BIN \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_twin.py

The build directory is a TOY_TWIN_START=1 build. Without the program or the
build, the tests that need them are skipped and say so.
"""
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402
import test_native_heap_direct as D  # noqa: E402

TRIAL = os.environ.get("KUI_SHUTOKOU_TRIAL_STARTUP")
BYTES = 1089504
SHA = "e7d61e11a1e917c7652dce944e75338173ff0b829ca0eb04625f0b9bada7ea41"
STARTUP, SLOT, LOAD, BACK, SECOND = 0x8C010278, 0x8C010418, 0x8C01037C, 0x8C01038C, 0x8C010366
FIRST_BACK = 0x8C0101EC


class TwinTests(unittest.TestCase):
    def setUp(self):
        if not TRIAL:
            raise unittest.SkipTest("Not run: supply KUI_SHUTOKOU_TRIAL_STARTUP")
        if not T.BUILD:
            raise unittest.SkipTest("Not run: supply KUI_HEAP_RESTART_BUILD")
        if not T.TWIN:
            raise unittest.SkipTest("Not run: the build is not a TOY_TWIN_START=1 build")
        self.places = D.Places()
        self.places.__enter__()
        self.addCleanup(self.places.__exit__)

    def game(self, mask=0):
        return D.DirectGame(self, "ShutokouTrial", TRIAL, SECOND, mask)

    def test_row(self):
        """The row against the original and K-UI's own discovery: both copies
        give one pool, and only the row's load reaches the second word."""
        image, sha = T.program(TRIAL)
        self.assertEqual((len(image), sha.hex()), (BYTES, SHA))
        rows = [r for r in D.call_rows() if r["sha"] == sha]
        self.assertEqual(len(rows), 1)
        r = rows[0]
        self.assertEqual([r[k] for k in ("bytes", "startup", "slot", "load", "pr", "reg", "delay")],
                         [BYTES, STARTUP, SLOT, LOAD, BACK, 2, 0x7420])
        (one, _, first), (two, _, second) = D.record(image, STARTUP, 0), D.record(image, SLOT, 0)
        self.assertEqual((one, two), (0, 0))
        self.assertEqual((second[0], second[2]), (LOAD, BACK))
        self.assertEqual((second[3], second[4]), (first[3], first[4]))
        loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                 if D.half(image, T.LOAD + i) >> 12 == 0xD and
                 T.literal(T.LOAD + i, D.half(image, T.LOAD + i)) == SLOT]
        self.assertEqual(loads, [LOAD])

    def test_stage(self):
        """The stage binds the row and hands the worker the second word; each
        changed word of the call, and the word itself, refuses with 0x5C;
        another image selects no row."""
        g = self.game()
        block = g.lib.harness_block().contents
        self.assertEqual((block[0], block[1], block[9], block[10], block[11]), (SLOT, BACK, BACK, g.bytes_cell, BACK))
        g.model.write(SLOT, g.init)                          # as before install
        self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
        cases = [("the load's register", LOAD, 0xD300 | g.model.read(LOAD, 2) & 0xFF, 2),
                 ("the load's literal", LOAD, g.model.read(LOAD, 2) + 1, 2),
                 ("the call's register", BACK - 4, 0x430B, 2), ("a jump", BACK - 4, 0x422B, 2),
                 ("the delay slot", BACK - 2, 0x0009, 2), ("the second word", SLOT, g.init + 4, 4)]
        cases += [(f"instruction {i}", LOAD + 2 + 2 * i, g.model.read(LOAD + 2 + 2 * i, 2) ^ 1, 2) for i in range(5)]
        for what, at, value, n in cases:
            self.assertEqual(g._stage(mutate_ram=lambda w: w(at, value, n))[0], 0x95C, what)
        self.assertEqual(g._stage(sha=bytes([g.sha[0] ^ 1]) + g.sha[1:])[:2], (0, 0))

    def test_restarts(self):
        """Six restarts in a row through the second copy's own code, with the
        game's allocations between, at game IMASK 0 and 15. After each, the
        heap is the first install's word for word, the count rises by one and
        nothing writes the worker's bytes."""
        for mask in (0, 15):
            with self.subTest(imask=mask):
                g = self.game(mask)
                m = g.model
                payload = m.block(g.payload, g.upper - g.payload)
                patterns = (lambda: [],
                            lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
                            lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
                            lambda: D.fill(g),
                            lambda: [g.free(p) for p in [g.alloc(0x800 * (i % 5 + 1)) for i in range(40)][::2]],
                            lambda: [])
                for count, pattern in enumerate(patterns, 1):
                    first = len(m.writes)
                    g.releases = []
                    pattern()
                    writes = m.writes[first:] + g.restart(0, T.GAME_SP - 0x400)
                    self.assertEqual([w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                      (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF], [])
                    self.assertEqual(g.state(), g.snapshot)
                    self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                    block = g.lib.harness_block().contents
                    self.assertEqual((block[7], block[8]), (count, 0))
                    self.assertEqual(m.sr & 0xF0, mask << 4)

    def test_first_copy_again(self):
        """A second entry through the first copy, which the game never makes:
        its return is not the row's, so 0x31."""
        g = self.game()
        m = g.model
        m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, FIRST_BACK
        g.steps = []
        with self.assertRaises(T.Stop) as stop:
            m.go(g.entry, FIRST_BACK)
        self.assertEqual(stop.exception.code, 0x31)

    def test_without_the_row(self):
        """The control: with the second word as the game has it, the second
        copy enters the game's own heap start, where the reader's guard stops
        it (error 100 on the console), and the pool is not changed."""
        g = self.game()
        m = g.model
        before = g.state()
        m.write(SLOT, g.init)

        def guard(model):
            raise T.Stop(0x100, model.r[4], model.r[5], model.pr)
        m.breaks[T.BP_LOW] = guard
        m.r[15], m.pr = T.GAME_SP - 0x400, T.HALT
        with self.assertRaises(T.Stop) as stop:
            m.go(SECOND, BACK)
        self.assertEqual((stop.exception.code, m.r[4], m.r[5], m.pr), (0x100, g.begin, g.heap_bytes, BACK))
        after = g.state()
        self.assertEqual({k: v for k, v in after.items() if k != SLOT}, {k: v for k, v in before.items() if k != SLOT})


if __name__ == "__main__":
    unittest.main()
