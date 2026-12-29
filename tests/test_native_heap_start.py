#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix H2-A (docs/cdda-h2-spec.md section 5): Boku Doraemon J (T41802M),
Rayblade J (T42201M) and its trial, and Sengoku Turb F.I.D J (T38805M) run
their whole system start again, and with it their heap start through the
startup slot. With TOY_HEAP_START the stage proves the start row (0x5B) and
points the startup slot itself at UT's heap restart handler after the first
install.

This test runs, in the SH model of tests/test_native_heap_restart.py:
  - the games' own code: the system start from after its hardware set-up to
    the return of the heap call, the initializer, allocate and release (the
    supplied original programs);
  - the linked handler and release hook from the built worker;
  - the production C: K-UI's discovery, the stage's bind (the start row's
    proof) and install, and the worker's step and release checks.
It checks the rows against the originals and K-UI (spec 5.8 check 1), that
each image binds and three refusals with 0x5B (check 2), and each program's
start through the handler, several in a row with allocations between, at
game IMASK 0 and 15, and a wrong return (0x31) (check 3).

No game bytes are stored here. Supply them and the built reader:

  KUI_DORAEMON_STARTUP=/path/T41802M/1ST_READ.BIN \\
  KUI_RAYBLADE_TRIAL_STARTUP=/path/6107747/1ST_READ.BIN \\
  KUI_RAYBLADE_STARTUP=/path/T42201M/1ST_READ.BIN \\
  KUI_SENGOKU_STARTUP=/path/T38805M/1ST_READ.BIN \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_start.py

The build directory is a TOY_HEAP_START=1 build. Without the programs or
the build, the tests that need them are skipped and say so.

A TOY_PLASMA_E=1 build has a fifth row, Plasma Sword (E, T7005D 50), whose
allocator is DIRECT32 and has no dispatch cell
(docs/cdda-nine-mb-programs-study.md 7.2). Supply it as well:

  KUI_PLASMA_E_STARTUP=/path/T7005D-50/1ST_READ.BIN

Its six memory-fit halfwords are put in place first, as the stage does.
"""
import ctypes
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402

U32 = ctypes.c_uint32
# In row order (include/kui/native_heap_restart.h): the variable, the name
# and where the model enters the system start, after its hardware set-up's
# call (docs/cdda-h2-spec.md 5.3).
GAMES = (("KUI_DORAEMON_STARTUP", "Doraemon", 0x8C01048E),
         ("KUI_RAYBLADE_TRIAL_STARTUP", "RaybladeTrial", 0x8C018AEA),
         ("KUI_RAYBLADE_STARTUP", "Rayblade", 0x8C0214A2),
         ("KUI_SENGOKU_STARTUP", "Sengoku", 0x8C011B78))
if T.PLASMA_E:
    GAMES += (("KUI_PLASMA_E_STARTUP", "PlasmaSwordE", 0x8C863606),)
# Its memory-fit row (include/kui/game_memory_fit_catalog.inc).
PLASMA_SHA = bytes.fromhex("ece7c3532e3e8bf753bb870e1b17ec97c30c5c647832cb94cc4411f4ddfbde11")
PLASMA_FIT = ((0x7F6FA0, 0x7000, 0x5000), (0x7F6FA2, 0x0017, 0x0016), (0x85368C, 0x0900, 0x3F40),
              (0x85368E, 0x0900, 0x8C92), (0x8536AC, 0x06B4, 0x368C), (0x8536AE, 0x8C0A, 0x8C86))
# These pools run from just above each image to 8D000000, so the model's own
# places go below the IP window (the game's stack stays in it, as at the
# first heap call; its stack at a later start is not measured).
PLACES = {"GAME_SP": 0x8C00F000, "CODE": 0x8C002000, "WORKER_STACK": 0x8C004000,
          "BP_CHECK": 0x8C004800, "BP_STEP": 0x8C004900, "BP_LOW": 0x8C004A00,
          "RESUME_CELL": 0xAC005000, "BLOCK": 0xAC005100, "WORKER_DEST": 0xAC001800,
          "TRACE_TABLE": 0x8C006000, "BAD_SP": 0x8C001000}
R2_OPS = (0x20E9, 0x3508, 0x6403, 0x1F03, 0x75E0)


def need():
    paths = [(name, os.environ.get(var), at) for var, name, at in GAMES]
    missing = [var for (var, _, _), (_, path, _) in zip(GAMES, paths) if not path]
    if not T.BUILD:
        missing.append("KUI_HEAP_RESTART_BUILD")
    if missing:
        raise unittest.SkipTest("Not run: supply " + ", ".join(missing))
    if not T.START:
        raise unittest.SkipTest("Not run: the build is not a TOY_HEAP_START=1 build")
    return paths


class Places:
    """The model's places for these games while a test runs."""

    def __enter__(self):
        self.saved = {k: getattr(T, k) for k in PLACES}
        for k, v in PLACES.items():
            setattr(T, k, v)

    def __exit__(self, *exc):
        for k, v in self.saved.items():
            setattr(T, k, v)


def program(path):
    """The program as the initializer finds it, and the file's SHA-256."""
    image, sha = T.program(path)
    if sha != PLASMA_SHA:
        return image, sha
    image = bytearray(image)
    for at, old, new in PLASMA_FIT:
        assert int.from_bytes(image[at:at + 2], "little") == old, hex(at)
        image[at:at + 2] = new.to_bytes(2, "little")
    return bytes(image), sha


def fill(g):
    """UT's filled pool; 64 KB blocks where the pool is under 8 MB."""
    if g.heap_bytes >= 0x800000:
        return T.HeapRestartTests.fill(g)
    held = []
    while p := g.alloc(0x10000):
        held.append(p)
    assert len(held) > 40
    for p in held[1::2]:
        g.free(p)


def rows():
    lib, n = T.harness(), len(GAMES)
    out, shas = (U32 * 5 * n)(), (ctypes.c_uint8 * 32 * n)()
    assert lib.harness_start_rows(out, shas) == n
    return [dict(bytes=r[0], startup=r[1], load=r[2], pr=r[3], reg=r[4], sha=bytes(s))
            for r, s in zip(out, shas)]


class StartGame(T.Game):
    """One of the four programs in UT's model; its pool starts again through
    its own system start, the startup slot and the handler."""

    def __init__(self, test, path, start_at, sr_mask=0):
        self.t, self.lib = test, T.harness()
        self.image, self.sha = program(path)
        self.start_at = start_at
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
        self.pr = self.pr2 = self.r["pr"]
        self.row = [self.r["bytes"], self.r["startup"], self.r["startup"], 0, self.pr]
        test.assertGreater(self.begin & 0x1FFFFFFF, 0x0C010000)
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self.lib.harness_set_low_hook(T.BP_LOW)
        self._first_install()
        self._load_worker()
        self.model.write(self.startup_slot, T.BP_LOW)   # the low heap hook, as at bind
        self.model.writes.clear()
        self._stage()
        self._arm()

    def state(self):
        """UT's words, less the dispatch cell a DIRECT32 record has none of."""
        words = (self.begin_cell, self.copy_cell, self.bytes_cell, self.dispatch_cell, self.sentinel,
                 self.sentinel + 4, self.cursor_cell, self.header, self.header + 4, self.upper,
                 self.upper + 4, self.row[2])
        return {a: self.model.read(a) for a in words if a & 0x1FFFFFFF}

    def start(self, sp=None):
        """The game's own system start from after its hardware set-up: it
        works the pool out and calls through the startup slot (the handler),
        which returns to the row's address."""
        m = self.model
        m.r[15], m.pr = sp if sp is not None else T.GAME_SP, T.HALT
        seen = {}

        def at_call(model):
            seen["regs"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)
        m.watches = {self.pr - 4: at_call}
        self.steps, self.releases = [], []
        first = len(m.writes)
        try:
            m.go(self.start_at, self.pr)
        finally:
            m.watches = {}
        self.t.assertEqual((m.r[8:15], m.sr, m.gbr, m.mach, m.macl), seen["regs"])
        self.t.assertEqual(self.steps, [2, 4, 5, 6, 8])
        self.t.assertEqual(self.releases, [1, 2])        # the exception, then the placeholder
        return m.writes[first:]


class StartTests(unittest.TestCase):
    def setUp(self):
        self.programs = need()
        self.places = Places()
        self.places.__enter__()

    def tearDown(self):
        self.places.__exit__()

    def test_rows(self):
        """Check 1: the rows against the originals and K-UI's own discovery.
        The startup slot is K-UI's and holds K-UI's initializer; the pool the
        start works out is K-UI's first call's; the row's load is the only
        PC-relative load (or MOVA) of the startup slot in the program, and
        the call is the row's form."""
        lib = T.harness()
        ops = (ctypes.c_uint16 * 5)()
        lib.harness_start_r2(ops)
        self.assertEqual(tuple(ops), R2_OPS)
        for (name, path, _), r in zip(self.programs, rows()):
            with self.subTest(program=name):
                image, sha = program(path)
                self.assertEqual((len(image), sha), (r["bytes"], r["sha"]))

                def half(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], "little")

                def word(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 4], "little")
                record, first = (U32 * 18)(), (U32 * 5)()
                self.assertEqual(lib.harness_kui_first(image, len(image), T.LOAD, record, first), 0)
                words = (U32 * 18)()
                lib.harness_heap_words(record, words)
                self.assertEqual(words[7], r["startup"])
                self.assertEqual(record[2] == 3, sha == PLASMA_SHA)      # 3: DIRECT32
                self.assertEqual(words[11] == 0, sha == PLASMA_SHA)      # no dispatch cell
                self.assertEqual(word(r["startup"]), words[6])
                loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                         if (half(T.LOAD + i) >> 12 == 0xD or half(T.LOAD + i) >> 8 == 0xC7) and
                         T.literal(T.LOAD + i, half(T.LOAD + i)) == r["startup"]]
                self.assertEqual(loads, [r["load"]])
                op, reg = half(r["load"]), r["reg"]
                self.assertEqual(op & 0xFF00, 0xD000 | reg << 8)
                self.assertEqual(half(r["pr"] - 4), 0x400B | reg << 8)
                self.assertEqual(half(r["pr"] - 2), 0x0009 if reg == 3 else 0x7420)
                if reg == 3:
                    self.assertEqual(r["load"], r["pr"] - 6)
                else:
                    self.assertEqual(tuple(half(r["load"] + 2 + 2 * i) for i in range(5)), R2_OPS)
                    self.assertEqual(r["load"], r["pr"] - 16)
                # The pool: what the game's own start computes (R4 and R5 at
                # the jsr, R2's delay slot adding 32) equals K-UI's first call.
                m = T.Model(image)
                m.r[15] = T.GAME_SP
                m.go(next(a for n, _, a in self.programs if n == name), r["pr"] - 4)
                r4 = (m.r[4] + (32 if reg == 2 else 0)) & T.MASK
                self.assertEqual((r4, m.r[5]), (first[3], first[4]))

    def test_stage(self):
        """Check 2: each image binds; three refusals, each 0x5B; another
        image binds no row and changes nothing."""
        for name, path, at in self.programs:
            with self.subTest(program=name):
                g = StartGame(self, path, at)
                r = g.r
                g.model.write(r["startup"], T.BP_LOW)              # as before install
                self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
                jsr = 0x420B if r["reg"] == 3 else 0x430B
                op = g.model.read(r["load"], 2)
                cases = {
                    "a changed jsr": lambda w: w(r["pr"] - 4, jsr, 2),
                    "a load that names another literal": lambda w: w(r["load"], op + 1, 2),
                }
                for what, mutate in cases.items():
                    self.assertEqual(g._stage(mutate_ram=mutate)[0], 0x95B, what)
                record = (U32 * 18)(*g.record)
                record[7] = g.startup_slot + 4                     # the record's startup slot
                self.assertEqual(g._stage(record=record)[0], 0x95B, "the record's startup slot")
                sha = bytearray(g.sha)
                sha[0] ^= 1
                result, selected, before, after = g._stage(sha=bytes(sha))
                self.assertEqual((result, selected), (0, 0))
                self.assertEqual(before, after)

    def test_starts(self):
        """Check 3: each program's start through the handler, several in a
        row with allocations between, at game IMASK 0 and 15. After each,
        the heap is the first install's word for word, the count rises by
        one and R8 to R14, SR, GBR, MACH and MACL are restored; nothing
        writes the worker's bytes."""
        for name, path, at in self.programs:
            for mask in (0, 15):
                with self.subTest(program=name, imask=mask):
                    g = StartGame(self, path, at, mask)
                    m = g.model
                    payload = m.block(g.payload, g.upper - g.payload)
                    patterns = (
                        lambda: [],
                        lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
                        lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
                        lambda: fill(g),
                    )
                    for count in range(1, 5):
                        first = len(m.writes)
                        g.releases = []
                        patterns[count % len(patterns)]()
                        self.assertTrue(all(x == 2 for x in g.releases))
                        writes = m.writes[first:] + g.start()
                        touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                   (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                        self.assertEqual(touched, [], "nothing writes the worker's bytes")
                        self.assertEqual(g.state(), g.snapshot)
                        self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                        block = g.lib.harness_block().contents
                        self.assertEqual((block[7], block[8], block[9]), (count, 0, g.pr2))
                        self.assertEqual(m.sr & 0xF0, mask << 4)

    def test_other_return(self):
        """Check 3: a return that is not the row's: 0x31 at the frame word,
        EXPECT the row's return."""
        for name, path, at in self.programs:
            with self.subTest(program=name):
                g = StartGame(self, path, at)
                m = g.model
                m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, T.HALT
                with self.assertRaises(T.Stop) as stop:
                    m.go(g.entry, T.HALT)
                e = stop.exception
                self.assertEqual((e.code, e.value, e.expect), (0x31, T.HALT & 0x1FFFFFFF, g.pr & 0x1FFFFFFF))


if __name__ == "__main__":
    unittest.main()
