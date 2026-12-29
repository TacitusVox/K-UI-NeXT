#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix H1 (docs/cdda-d1-spec-s-h1.md section 3, with docs/cdda-h2-spec.md
section 1): Heisei Mahjong J (T2202M) and Spec Ops Omega Squad U (T41704N)
start their pool again through a routine that works the pool out from the
program's end and jumps to the initializer through its own word. With
TOY_HEAP_ROUTINE the stage proves the routine (0x5A) and points that word at
UT's heap restart handler, whose step 2 accepts either of the row's returns.

This test runs, in the SH model of tests/test_native_heap_restart.py:
  - the games' own code: each caller, the routine, the initializer, allocate
    and release (the supplied original programs);
  - the linked handler and release hook from the built worker;
  - the production C: K-UI's discovery, the stage's bind (the routine's
    proof) and install, and the worker's step and release checks.
It checks the rows against the originals and K-UI, that both images bind,
four refusals (0x5A), each caller's start several times in a row at game
IMASK 0 and 15, a return that is neither of the row's (0x31), and round 3's
free and lease checks (FreeCheckTests) on these programs' layouts.

No game bytes are stored here. Supply them and the built reader:

  KUI_HEISEI_STARTUP=/path/T2202M/1ST_READ.BIN \\
  KUI_SPECOPS_US_STARTUP=/path/T41704N/1ST_READ.BIN \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_routine.py

The build directory is a TOY_HEAP_ROUTINE=1 build. Without the programs or
the build, the tests that need them are skipped and say so.
"""
import ctypes
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402

HEISEI = os.environ.get("KUI_HEISEI_STARTUP")
SPECOPS = os.environ.get("KUI_SPECOPS_US_STARTUP")
U32 = ctypes.c_uint32
# The model's own places, moved below these games' pools (both pools run to
# 8D000000, where UT's model keeps them), into the games' bss above their
# images; the same layout as UT's, 0xBE0000 lower. The game's stack is in the
# IP window, as at their first heap call (docs/cdda-d1-spec-s-h1.md 1.8).
PLACES = {"GAME_SP": 0x8C00F000, "CODE": 0x8C400000, "WORKER_STACK": 0x8C410000,
          "BP_CHECK": 0x8C402000, "BP_STEP": 0x8C402100, "BP_LOW": 0x8C402200,
          "RESUME_CELL": 0xAC403000, "BLOCK": 0xAC403100, "WORKER_DEST": 0xAC3FF000,
          "TRACE_TABLE": 0x8C404000, "BAD_SP": 0x8C300000}
SCRATCH = 0x8C420000          # what Heisei's second caller stores through R2 and R0
OPS = (0x4F22, 0x7FFC, 0xD300, 0x430B, 0x0009, 0xD200, 0xD300, 0x6522, 0xD200, 0x2539, 0xD300, 0xD100,
       0x6032, 0xE3E0, 0x251B, 0x202B, 0x2039, 0x6403, 0x3508, 0x7420, 0x2F02, 0x75E0, 0x7F04, 0xD300,
       0x432B, 0x4F26)


def need():
    missing = [n for n, v in (("KUI_HEISEI_STARTUP", HEISEI), ("KUI_SPECOPS_US_STARTUP", SPECOPS),
                              ("KUI_HEAP_RESTART_BUILD", T.BUILD)) if not v]
    if missing:
        raise unittest.SkipTest("Not run: supply " + ", ".join(missing))
    if not T.ROUTINE:
        raise unittest.SkipTest("Not run: the build is not a TOY_HEAP_ROUTINE=1 build")
    if T.CALLERS:
        raise unittest.SkipTest("Not run: a TOY_HEAP_CALLERS=1 build has Marionette Handler's row in place of "
                                "these two (tests/test_native_heap_callers.py)")
    return (("Heisei", HEISEI), ("SpecOps", SPECOPS))


class Places:
    """The model's places for these games while a test runs."""

    def __enter__(self):
        self.saved = {k: getattr(T, k) for k in PLACES}
        for k, v in PLACES.items():
            setattr(T, k, v)

    def __exit__(self, *exc):
        for k, v in self.saved.items():
            setattr(T, k, v)


def rows():
    lib = T.harness()
    out, shas = (U32 * 9 * 2)(), (ctypes.c_uint8 * 32 * 2)()
    lib.harness_routine_rows(out, shas)
    return [dict(bytes=r[0], startup=r[1], slot=r[2], routine=r[3], cell=r[4], load=(r[5], r[6]),
                 pr=(r[7], r[8]), sha=bytes(s)) for r, s in zip(out, shas)]


class RoutineGame(T.Game):
    """One of the two programs in UT's model; its pool starts again through
    each caller's own code, the routine and the handler."""

    def __init__(self, test, path, sr_mask=0):
        self.t, self.lib = test, T.harness()
        self.image, self.sha = T.program(path)
        self.model = T.Model(self.image)
        self.model.sr = (self.model.sr & ~0xF0) | (sr_mask << 4)
        self.read_cb = T.READ(self._read)
        self.call_cb = T.CALL(self._call)
        self.mutate, self.steps, self.releases = {}, [], []
        self.record, first = (U32 * 18)(), (U32 * 5)()
        test.assertEqual(self.lib.harness_kui_first(self.image, len(self.image), T.LOAD, self.record, first), 0)
        words = (U32 * 18)()
        self.lib.harness_heap_words(self.record, words)
        (_, _, _, _, _, _, self.init, self.startup_slot, _, self.allocate, self.release,
         self.dispatch_cell, self.dispatch_table, self.sentinel, self.cursor_cell,
         self.begin_cell, self.bytes_cell, self.copy_cell) = list(words)
        self.begin, self.heap_bytes = first[3], first[4]
        self.r = next(r for r in rows() if r["sha"] == self.sha)
        self.pr, self.pr2 = self.r["pr"]
        self.row = [self.r["bytes"], self.r["startup"], self.r["slot"], 0, self.pr]
        for a in (self.sentinel, self.cursor_cell, self.begin_cell, self.bytes_cell, self.copy_cell,
                  self.dispatch_cell, self.r["cell"]):
            test.assertFalse(0x0C3F0000 <= a & 0x1FFFFFFF < 0x0C430000, f"the model's places meet {a:#x}")
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self._first_install()
        self._load_worker()
        self._stage()
        self._arm()

    def start(self, caller=0, sp=None):
        """The game's own caller: it loads the routine, which works the pool
        out and jumps through its word (the handler) back to the caller."""
        m = self.model
        load, back = self.r["load"][caller], self.r["pr"][caller]
        m.r[15], m.pr = sp if sp is not None else T.GAME_SP, T.HALT
        m.r[2], m.r[0] = SCRATCH, SCRATCH + 4
        seen = {}

        def at_call(model):
            seen["regs"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)
        m.watches = {back - 4: at_call}
        self.steps, self.releases = [], []
        first = len(m.writes)
        try:
            m.go(load, back)
        finally:
            m.watches = {}
        self.t.assertEqual((m.r[8:15], m.sr, m.gbr, m.mach, m.macl), seen["regs"])
        self.t.assertEqual(self.steps, [2, 4, 5, 6, 8])
        self.t.assertEqual(self.releases, [1, 2])        # the exception, then the placeholder
        return m.writes[first:]

    def level_change(self, sp=None, cell_value=None):
        self.t.assertIsNone(cell_value)
        return self.start(0, sp)


class RoutineTests(unittest.TestCase):
    def setUp(self):
        self.programs = need()
        self.places = Places()
        self.places.__enter__()

    def tearDown(self):
        self.places.__exit__()

    def test_rows(self):
        """The rows against the originals and K-UI's own discovery: the 26
        instructions agree in both programs apart from the first call's
        register and the displacements; the startup slot, the initializer
        and the pool are K-UI's; each caller loads the routine and calls it."""
        lib = T.harness()
        ops = (ctypes.c_uint16 * 26)()
        lib.harness_routine_ops(ops)
        self.assertEqual(tuple(ops), OPS)
        for (name, path), r in zip(self.programs, rows()):
            with self.subTest(program=name):
                image, sha = T.program(path)
                self.assertEqual((len(image), sha), (r["bytes"], r["sha"]))

                def half(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], "little")

                def word(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 4], "little")
                got = [half(r["routine"] + 2 * i) for i in range(26)]
                reg = (got[2] >> 8) & 15
                self.assertIn(reg, (2, 3))
                norm = [(op & 0xFF00 if op >> 12 == 0xD else op) for op in got]
                norm[2], norm[3] = (norm[2] & 0xF0FF) | 0x300, (norm[3] & 0xF0FF) | 0x300
                self.assertEqual(tuple(norm), OPS)
                self.assertEqual(T.literal(r["routine"] + 46, got[23]), r["slot"])
                record, first = (U32 * 18)(), (U32 * 5)()
                self.assertEqual(lib.harness_kui_first(image, len(image), T.LOAD, record, first), 0)
                words = (U32 * 18)()
                lib.harness_heap_words(record, words)
                self.assertEqual(words[7], r["startup"])
                self.assertEqual(word(r["slot"]), words[6])
                end = word(r["cell"])
                base = (end | 0x80000000) & ~31
                self.assertEqual((first[3], first[4]),
                                 (base + 32, ((end & 0xE0000000) | 0x0D000000) - base - 32))
                for load, back in zip(r["load"], r["pr"]):
                    op = half(load)
                    self.assertEqual(op & 0xFF00, 0xD300)
                    self.assertEqual(word(T.literal(load, op)), r["routine"])
                    self.assertEqual(half(back - 4), 0x430B)

    def test_stage(self):
        """Both images bind; four refusals, each 0x5A; another image binds
        no row and changes nothing."""
        for name, path in self.programs:
            with self.subTest(program=name):
                g = RoutineGame(self, path)
                r, slot = g.r, g.r["slot"]
                g.model.write(slot, g.init)                      # as before install
                self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
                cases = {
                    "a routine instruction": lambda w: w(r["routine"] + 14, 0x6523, 2),
                    "the cell (another pool)": lambda w: w(r["cell"], g.model.read(r["cell"]) + 0x40),
                    "a caller's jsr": lambda w: w(r["pr"][0] - 4, 0x420B, 2),
                }
                for what, mutate in cases.items():
                    self.assertEqual(g._stage(mutate_ram=mutate)[0], 0x95A, what)
                record = (U32 * 18)(*g.record)
                record[7] = g.startup_slot + 4                   # the startup slot
                self.assertEqual(g._stage(record=record)[0], 0x95A, "the startup slot")
                sha = bytearray(g.sha)
                sha[0] ^= 1
                result, selected, before, after = g._stage(sha=bytes(sha))
                self.assertEqual((result, selected), (0, 0))
                self.assertEqual(before, after)

    def test_starts(self):
        """Each caller of each image: the start, several in a row with
        allocations between, at game IMASK 0 and 15. After each, the heap is
        the first install's word for word, the count rises by one and the
        registers are restored; nothing writes the worker's bytes."""
        for name, path in self.programs:
            for mask in (0, 15):
                with self.subTest(program=name, imask=mask):
                    g = RoutineGame(self, path, mask)
                    m = g.model
                    payload = m.block(g.payload, g.upper - g.payload)
                    callers = (0, 1, 0, 1) if g.r["load"][0] != g.r["load"][1] else (0, 0, 0)
                    patterns = (
                        lambda: [],
                        lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
                        lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
                        lambda: T.HeapRestartTests.fill(g),
                    )
                    for count, caller in enumerate(callers, 1):
                        first = len(m.writes)
                        g.releases = []
                        patterns[count % len(patterns)]()
                        self.assertTrue(all(x == 2 for x in g.releases))
                        writes = m.writes[first:] + g.start(caller)
                        touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                   (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                        self.assertEqual(touched, [], "nothing writes the worker's bytes")
                        self.assertEqual(g.state(), g.snapshot)
                        self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                        block = g.lib.harness_block().contents
                        self.assertEqual((block[7], block[8], block[9]), (count, 0, g.pr2))
                        self.assertEqual(m.sr & 0xF0, mask << 4)

    def test_other_return(self):
        """A return that is neither of the row's: 0x31 at the frame word,
        EXPECT the first return. A stack in neither window: 0x31 at 15."""
        for name, path in self.programs:
            with self.subTest(program=name):
                g = RoutineGame(self, path)
                m = g.model
                m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, T.HALT
                with self.assertRaises(T.Stop) as stop:
                    m.go(g.entry, T.HALT)
                e = stop.exception
                self.assertEqual((e.code, e.value, e.expect), (0x31, T.HALT & 0x1FFFFFFF, g.pr & 0x1FFFFFFF))
                g = RoutineGame(self, path)
                with self.assertRaises(T.Stop) as stop:
                    g.start(0, sp=T.BAD_SP)
                self.assertEqual((stop.exception.code, stop.exception.at), (0x31, 15))


class RoutineFreeCheckTests(T.FreeCheckTests):
    """Round 3's free and lease checks (docs/cdda-unreal-round-3.md section
    7) on these programs' own allocate and release; a level change is the
    first caller's start."""

    def programs(self):
        return need()

    def setUp(self):
        self.places = Places()
        self.places.__enter__()
        self.saved_game, T.Game = T.Game, RoutineGame

    def tearDown(self):
        T.Game = self.saved_game
        self.places.__exit__()


if __name__ == "__main__":
    unittest.main()
