#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The planned row on Shutokou Battle's trial, in the SH model of
tests/test_native_heap_direct.py: the stage's bind and install from the
patched source, and the linked DIRECT32 handler of the build that
KUI_HEAP_RESTART_BUILD names. TWIN=0 leaves the new switch off: the row is
missing. The second copy of the start-up code runs from its return out of
syHwInit (8C010366) to the return of its heap call (8C01038C)."""
import os
import sys
import unittest
from pathlib import Path
HERE = Path(os.environ["PROOF"])
sys.path.insert(0, str(HERE / "tests"))
sys.path.insert(0, str(HERE / "tools"))
sys.path += [os.environ["TREE"] + "/tests", os.environ["TREE"] + "/tools"]
import test_native_heap_restart as T  # noqa: E402
assert T.DIRECT and T.TWIN, "the build's configuration must name TOY_HEAP_DIRECT=1 and TOY_TWIN_START=1"
if os.environ.get("TWIN", "1") != "1":
    T.FLAGS.remove("-DKUI_NATIVE_HEAP_RESTART_TWIN=1")
import test_native_heap_direct as D  # noqa: E402
TRIAL = os.environ["TRIAL"]
SECOND = 0x8C010366


class Twin(unittest.TestCase):
    def setUp(self):
        self.places = D.Places()
        self.places.__enter__()

    def tearDown(self):
        self.places.__exit__()

    def game(self, mask=0):
        return D.DirectGame(self, "ShutokouTrial", TRIAL, SECOND, mask)

    def test_row(self):
        image, sha = T.program(TRIAL)
        rows = [r for r in D.call_rows() if r["sha"] == sha]
        self.assertEqual(len(rows), 1)
        r = rows[0]
        self.assertEqual(r["bytes"], len(image))
        res, rec, first = D.record(image, r["startup"], 0)
        self.assertEqual(res, 0)
        res, _, second = D.record(image, r["slot"], 0)
        self.assertEqual(res, 0)
        self.assertEqual((second[0], second[2]), (r["load"], r["pr"]))
        self.assertEqual((second[3], second[4]), (first[3], first[4]))
        loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                 if D.half(image, T.LOAD + i) >> 12 == 0xD and
                 T.literal(T.LOAD + i, D.half(image, T.LOAD + i)) == r["slot"]]
        self.assertEqual(loads, [r["load"]])
        print("row: pool %08x+%x, first call %08x -> %08x, second %08x -> %08x" % (
            first[3], first[4], first[0], first[2], second[0], second[2]))

    def test_stage(self):
        g = self.game()
        block = g.lib.harness_block().contents
        self.assertEqual((block[0], block[1], block[9], block[10], block[11]),
                         (g.row[2], g.pr, g.pr, g.bytes_cell, g.pr))
        self.assertEqual(g.row[2], 0x8C010418)
        g.model.write(g.row[2], g.init)
        self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
        cases = {"load": lambda w: w(0x8C01037C, g.model.read(0x8C01037C, 2) + 1, 2),
                 "jsr": lambda w: w(0x8C010388, 0x430B, 2),
                 "delay": lambda w: w(0x8C01038A, 0x0009, 2),
                 "slot": lambda w: w(0x8C010418, g.init + 4)}
        for i in range(5):
            at = 0x8C01037E + 2 * i
            cases["between %d" % i] = (lambda at: lambda w: w(at, g.model.read(at, 2) ^ 1, 2))(at)
        for what, m in cases.items():
            self.assertEqual(g._stage(mutate_ram=m)[0], 0x95C, what)
        sha = bytearray(g.sha)
        sha[0] ^= 1
        self.assertEqual(g._stage(sha=bytes(sha))[:2], (0, 0))
        print("stage: binds; %d changed words each refused with phase 9 code 5C" % len(cases))

    def test_restarts(self):
        for mask in (0, 15):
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
                touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                           (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                self.assertEqual(touched, [])
                self.assertEqual(g.state(), g.snapshot)
                self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                block = g.lib.harness_block().contents
                self.assertEqual((block[7], block[8]), (count, 0))
                self.assertEqual(m.sr & 0xF0, mask << 4)
            print("restarts: IMASK %d, %d in a row; lease %08x-%08x unchanged, the heap as the first install left it" % (
                mask, len(patterns), g.payload, g.upper))

    def test_first_copy_again(self):
        # A second entry through the FIRST copy, which the game never makes,
        # would stop at step 2: its return is not the row's.
        g = self.game()
        m = g.model
        m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, 0x8C0101EC
        g.steps = []
        with self.assertRaises(T.Stop) as stop:
            m.go(g.entry, 0x8C0101EC)
        self.assertEqual(stop.exception.code, 0x31)

    def test_without_the_row(self):
        # What a reader without the row meets at the game's restart: the
        # second copy's own slot still names the game's heap start, whose
        # first instructions are the reader's guard (T.BP_LOW). On the console
        # that is the reader's page with error 100. The pool is not changed.
        g = self.game()
        m = g.model
        before = g.state()
        m.write(g.row[2], g.init)

        def guard(model):
            raise T.Stop(0x100, model.r[4], model.r[5], model.pr)
        m.breaks[T.BP_LOW] = guard
        m.r[15], m.pr = T.GAME_SP - 0x400, T.HALT
        with self.assertRaises(T.Stop) as stop:
            m.go(SECOND, g.pr)
        self.assertEqual((stop.exception.code, m.r[4], m.r[5], m.pr), (0x100, g.begin, g.heap_bytes, g.pr))
        after = g.state()
        self.assertEqual({k: v for k, v in after.items() if k != g.row[2]},
                         {k: v for k, v in before.items() if k != g.row[2]})
        print("without the row: the second copy's call enters the reader's guard at the game's heap start (error 100), pool unchanged")


if __name__ == "__main__":
    unittest.main(verbosity=2)
