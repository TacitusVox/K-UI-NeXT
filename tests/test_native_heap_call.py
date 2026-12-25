#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 2 (docs/cdda-f1-later-round-2-spec.md): Rippin'
Riders U (MK-51010), Snow Surfers E (MK-5101050) and Spec Ops II E (T45004D
50) start their pool again through a second literal slot of their own, from
one call in their own routine, as Unreal Tournament does without its data
word. K-UI lists them as call rows of its reviewed second heap start; the
reader's rows (include/kui/native_heap_restart.h) name the same slots and
the call.

This test runs, in the SH model of tests/test_native_heap_restart.py, the
games' own second routine from its entry to its JSR (the supplied original
programs), and the production C: K-UI's reviewed proof and query.
  test_rows   the rows against the originals and K-UI (spec section 4,
              commit 1); with a TOY_HEAP_DIRECT build, the same answers with
              Cool Boarders Burrrn's fourth row present (round 2b)
  test_proof  K-UI's reviewed proof with call rows: it passes on each
              original with two slots and two calls; on edited copies of
              Rippin' Riders a third pointer copy, a slot that does not hold
              the initializer, a second load of a slot and a second call
              with another pool each refuse, at that part of the proof.
              Unreal Tournament (PAL), where supplied: as before.
With a TOY_HEAP_CALL=1 build (commit 2), the linked handler and release hook
from the built worker, and the stage's bind (the call row's proof, 0x5C) and
install, also run:
  test_stage         each image binds, the block's slot the second slot and
                     both returns the row's; six refusals with 0x95C;
                     another image binds no row and changes nothing
  test_calls         each program's second call from its routine's entry,
                     through the handler, several in a row with allocations
                     between, at game IMASK 0 and 15
  test_other_return  the start-up call's return as PR stops with 0x31

No game bytes are stored here. Supply them and the built reader:

  KUI_RIPPIN_STARTUP=/path/MK-51010/1ST_READ.BIN \\
  KUI_SNOW_STARTUP=/path/MK-5101050/1ST_READ.BIN \\
  KUI_SPECOPS2_STARTUP=/path/T45004D/1ST_READ.BIN \\
  [KUI_UT_PAL_STARTUP=/path/T15113D/1ST_READ.BIN] \\
  [KUI_HEAP_RESTART_BUILD=build/<dir>] python3 tests/test_native_heap_call.py

Without the programs the tests are skipped and say so; without a
TOY_HEAP_CALL=1 build, the stage's tests are.
"""
import ctypes
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402

# K-UI's call rows and the reader's rows are compiled under this switch (a
# TOY_HEAP_CALL build's harness has it already). The stage reads the call
# rows under the start rows' switch (spec 3.5, item 2), which is built on the
# routine rows': without such a build, the harness is compiled with both.
if "-DKUI_NATIVE_HEAP_RESTART_CALL=1" not in T.FLAGS:
    T.FLAGS.append("-DKUI_NATIVE_HEAP_RESTART_CALL=1")
if not T.START:
    T.FLAGS += [f for f in ("-DKUI_NATIVE_HEAP_RESTART_ROUTINE=1", "-DKUI_NATIVE_HEAP_RESTART_START=1")
                if f not in T.FLAGS]
    T.BLOCK_WORDS = 10

U32 = ctypes.c_uint32
I32 = ctypes.c_int32
# In row order (include/kui/native_heap_restart.h): the variable, the name
# and the entry of the game's second routine, whose call is the row's.
GAMES = (("KUI_RIPPIN_STARTUP", "RippinRiders", 0x8C0819C6),
         ("KUI_SNOW_STARTUP", "SnowSurfers", 0x8C081D06),
         ("KUI_SPECOPS2_STARTUP", "SpecOps2", 0x8C04F39C))
R3_OPS = (0x3508, 0x2F02, 0x6403, 0x75E0)
FOUND, AMBIGUOUS = 1, -2          # KUI_VMU_NATIVE_HEAP_FOUND and _AMBIGUOUS


def need():
    paths = [(name, os.environ.get(var), at) for var, name, at in GAMES]
    missing = [var for (var, _, _), (_, path, _) in zip(GAMES, paths) if not path]
    if missing:
        raise unittest.SkipTest("Not run: supply " + ", ".join(missing))
    return paths


# These pools run from just above each image to 8D000000, so the model's own
# places go below the IP window (the game's stack in the owner window, as at
# the first heap call; docs/cdda-f1-later-round-2-spec.md 3.5 item 6).
PLACES = {"GAME_SP": 0x8C00F000, "CODE": 0x8C002000, "WORKER_STACK": 0x8C004000,
          "BP_CHECK": 0x8C004800, "BP_STEP": 0x8C004900, "BP_LOW": 0x8C004A00,
          "RESUME_CELL": 0xAC005000, "BLOCK": 0xAC005100, "WORKER_DEST": 0xAC001800,
          "TRACE_TABLE": 0x8C006000, "BAD_SP": 0x8C001000}


def need_build():
    if not T.BUILD:
        raise unittest.SkipTest("Not run: supply KUI_HEAP_RESTART_BUILD")
    if not T.CALL:
        raise unittest.SkipTest("Not run: the build is not a TOY_HEAP_CALL=1 build")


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
    out, shas = (U32 * 7 * 3)(), (ctypes.c_uint8 * 32 * 3)()
    lib.harness_call_rows(out, shas)
    return [dict(bytes=r[0], startup=r[1], slot=r[2], load=r[3], pr=r[4], reg=r[5], delay=r[6], sha=bytes(s))
            for r, s in zip(out, shas)]


def kui_rows():
    lib = T.harness()
    out, shas = (U32 * 6 * 16)(), (ctypes.c_uint8 * 32 * 16)()
    n = lib.harness_kui_rows(out, shas)
    return [dict(bytes=r[0], slot=r[1], data=r[2], again=r[3], again_data=r[4], value=r[5], sha=bytes(s))
            for r, s in list(zip(out, shas))[:n]]


def calls(image, sha):
    """K-UI's reviewed proof: (result, record words, first call, second call)."""
    lib = T.harness()
    record, first, second = (U32 * 18)(), (U32 * 5)(), (U32 * 5)()
    result = lib.harness_kui_calls(image, len(image), T.LOAD, sha, record, first, second)
    words = (U32 * 18)()
    lib.harness_heap_words(record, words)
    return result, list(words), list(first), list(second)


def parts(image, sha):
    out = (I32 * 12)()
    T.harness().harness_kui_proof_parts(image, len(image), T.LOAD, sha, out)
    return [v & 0xFFFFFFFF if i >= 8 else v for i, v in enumerate(out)]


class CallRowTests(unittest.TestCase):
    def setUp(self):
        self.programs = need()

    def test_rows(self):
        """The rows against the originals and K-UI. Each stage row is K-UI's
        row for the same image: the start-up slot and the second slot, with
        no data word. K-UI's reviewed proof gives the record with the
        start-up slot and both calls with the same pool; the second slot
        holds K-UI's initializer; the row's load is the only PC-relative
        load (or MOVA) of the second slot, and the call is the row's form.
        The game's second routine, run from its entry to its JSR, passes K-UI's
        first call's pool (the delay slot's ADD #32 counted for R3)."""
        lib = T.harness()
        ops = (ctypes.c_uint16 * 4)()
        lib.harness_call_r3(ops)
        self.assertEqual(tuple(ops), R3_OPS)
        table = kui_rows()
        for (name, path, entry), r in zip(self.programs, rows()):
            with self.subTest(program=name):
                image, sha = T.program(path)
                self.assertEqual((len(image), sha), (r["bytes"], r["sha"]))
                k = [x for x in table if x["sha"] == r["sha"] and x["bytes"] == r["bytes"]]
                self.assertEqual(len(k), 1)
                k = k[0]
                self.assertEqual((k["slot"], k["again"]), (r["startup"], r["slot"]))
                self.assertEqual((k["data"], k["again_data"], k["value"]), (0, 0, 0))
                self.assertEqual(lib.harness_kui_call_image(r["sha"], r["bytes"]), 1)
                self.assertEqual(lib.harness_kui_call_image(r["sha"], r["bytes"] + 2), 0)

                def half(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], "little")

                def word(a):
                    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 4], "little")
                result, words, first, second = calls(image, sha)
                self.assertEqual(result, 0)
                self.assertEqual(words[7], r["startup"])
                self.assertEqual((first[3], first[4]), (second[3], second[4]))
                self.assertEqual(second[0], r["load"])
                self.assertEqual(second[2], r["pr"])
                self.assertEqual(word(r["slot"]), words[6])
                self.assertEqual(word(r["startup"]), words[6])
                loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                         if (half(T.LOAD + i) >> 12 == 0xD or half(T.LOAD + i) >> 8 == 0xC7) and
                         T.literal(T.LOAD + i, half(T.LOAD + i)) == r["slot"]]
                self.assertEqual(loads, [r["load"]])
                op, reg = half(r["load"]), r["reg"]
                self.assertIn(reg, (0, 3))
                self.assertEqual(op & 0xFF00, 0xD000 | reg << 8)
                between = 4 if reg == 3 else 0
                self.assertEqual(r["load"] + 2 + 2 * between, r["pr"] - 4)
                self.assertEqual(tuple(half(r["load"] + 2 + 2 * i) for i in range(between)), R3_OPS[:between])
                self.assertEqual(half(r["pr"] - 4), 0x400B | reg << 8)
                self.assertEqual(half(r["pr"] - 2), r["delay"])
                self.assertEqual(r["delay"], 0x7420 if reg == 3 else 0x0009)
                # The pool: what the game's second routine computes (R4 and R5
                # at the JSR, R3's delay slot adding 32) equals K-UI's first
                # call's.
                m = T.Model(image)
                m.r[15] = T.GAME_SP
                m.go(entry, r["pr"] - 4)
                r4 = (m.r[4] + (32 if reg == 3 else 0)) & T.MASK
                self.assertEqual((r4, m.r[5]), (first[3], first[4]))
                self.assertEqual(m.r[reg], words[6])
        if T.DIRECT and not T.PLASMA_E:
            # docs/cdda-f1-later-round-2b-spec.md 3.2, 3.4: with Cool Boarders
            # Burrrn's row present (a fourth reader row and a K-UI row), the
            # three rows above are the first three, as they were.
            out, shas = (U32 * 7 * 8)(), (ctypes.c_uint8 * 32 * 8)()
            n = lib.harness_call_rows_all(out, shas)
            self.assertEqual(n, 5 if T.TWIN else 4)
            self.assertEqual([(list(r), bytes(h)) for r, h in list(zip(out, shas))[:3]],
                             [([x["bytes"], x["startup"], x["slot"], x["load"], x["pr"], x["reg"], x["delay"]],
                               x["sha"]) for x in rows()])
            self.assertEqual(len(table), len([x for x in table if x["bytes"]]))
            self.assertEqual(sum(1 for x in table if x["bytes"] == out[3][0] and x["sha"] == bytes(shas[3])), 1)

    def test_proof(self):
        """K-UI's reviewed proof with call rows. Each original passes with
        two slots and two calls. Edited copies of Rippin' Riders, read under
        its row (same size and plan), each refuse at the named part: a
        third pointer copy; a second slot that does not hold the
        initializer; a second load of a slot; a second call with another
        pool. Unreal Tournament (PAL), where supplied, passes as before."""
        good = None
        for (name, path, _), r in zip(self.programs, rows()):
            with self.subTest(program=name):
                image, sha = T.program(path)
                p = parts(image, sha)
                self.assertEqual(p[:8], [AMBIGUOUS, 1, 2, 1, 1, 1, 1, 1])
                self.assertEqual(calls(image, sha)[0], 0)
                if good is None:
                    good, rip, rip_sha, rip_row = p, bytearray(image), sha, r
        _, words, _, _ = calls(bytes(rip), rip_sha)
        init, r = words[6], rip_row

        def at(a):
            return a - T.LOAD

        def put32(image, a, v):
            image[at(a):at(a) + 4] = v.to_bytes(4, "little")

        def put16(image, a, v):
            image[at(a):at(a) + 2] = v.to_bytes(2, "little")
        # A third pointer copy: the image's last zero word names the
        # initializer.
        third = bytearray(rip)
        spare = max(i for i in range(0, len(third) - 3, 4) if third[i:i + 4] == bytes(4))
        put32(third, T.LOAD + spare, init)
        # The second slot names another word of the initializer.
        moved = bytearray(rip)
        put32(moved, r["slot"], init + 2)
        # A second load of the second slot: MOV.L @(0,PC),R3 in the low
        # halfword of the word below it.
        second_load = bytearray(rip)
        put16(second_load, r["slot"] - 4, 0xD300)
        # Another pool: ADD #-32,R5 before the second call made ADD #-64,R5.
        pool = bytearray(rip)
        self.assertEqual(int.from_bytes(pool[at(r["load"] + 8):at(r["load"] + 10)], "little"), 0x75E0)
        put16(pool, r["load"] + 8, 0x75C0)
        cases = {
            "a third pointer copy": (third, lambda p: p[2] == 3),
            "the second slot not holding the initializer":
                (moved, lambda p: p[2] == 1 and p[3] == 1 and p[4] == 0),
            "a second load of the second slot":
                (second_load, lambda p: p[2] == 2 and p[3:6] == [1, 1, 1] and p[6] == 0),
            "a second call with another pool":
                (pool, lambda p: p[2:7] == [2, 1, 1, 1, 1] and p[7] == 0 and p[11] == (good[11] - 32) & T.MASK and
                 p[10] == good[10]),
        }
        for what, (image, where) in cases.items():
            with self.subTest(case=what):
                p = parts(bytes(image), rip_sha)
                # Where only the start-up slot is left with a call, the plain
                # discovery finds it alone and the reviewed proof is not
                # asked; the named part refuses all the same.
                self.assertIn(p[0], (AMBIGUOUS, FOUND), what)
                self.assertEqual(p[1], 1, what)
                self.assertTrue(where(p), (what, p))
                self.assertEqual(calls(bytes(image), rip_sha)[0], -1, what)
        ut = os.environ.get("KUI_UT_PAL_STARTUP")
        if ut:
            with self.subTest(program="UnrealPAL"):
                image, sha = T.program(ut)
                self.assertEqual(calls(image, sha)[0], 0)
                self.assertEqual(T.harness().harness_kui_call_image(sha, len(image)), 0)



class CallGame(T.Game):
    """One of the three programs in UT's model; its pool starts again through
    its own second routine, the second slot and the handler."""

    def __init__(self, test, path, entry, sr_mask=0):
        self.t, self.lib = test, T.harness()
        self.image, self.sha = T.program(path)
        self.routine = entry
        self.model = T.Model(self.image)
        self.model.sr = (self.model.sr & ~0xF0) | (sr_mask << 4)
        self.read_cb = T.READ(self._read)
        self.call_cb = T.CALL(self._call)
        self.mutate, self.steps, self.releases = {}, [], []
        self.record, first, second = (U32 * 18)(), (U32 * 5)(), (U32 * 5)()
        test.assertEqual(self.lib.harness_kui_calls(self.image, len(self.image), T.LOAD, self.sha,
                                                    self.record, first, second), 0)
        words = (U32 * 18)()
        self.lib.harness_heap_words(self.record, words)
        (_, _, _, _, _, _, self.init, self.startup_slot, _, self.allocate, self.release,
         self.dispatch_cell, self.dispatch_table, self.sentinel, self.cursor_cell,
         self.begin_cell, self.bytes_cell, self.copy_cell) = list(words)
        self.begin, self.heap_bytes, self.startup_return = first[3], first[4], first[2]
        self.r = next(r for r in rows() if r["sha"] == self.sha)
        self.pr = self.pr2 = self.r["pr"]
        self.row = [self.r["bytes"], self.r["startup"], self.r["slot"], 0, self.pr]
        test.assertGreater(self.begin & 0x1FFFFFFF, 0x0C010000)
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self.lib.harness_set_low_hook(T.BP_LOW)
        self._first_install()
        self._load_worker()
        self.model.write(self.startup_slot, T.BP_LOW)   # the low heap hook, as at bind
        self.model.writes.clear()
        self._stage()
        self._arm()

    def call(self, sp=None):
        """The game's own second routine from its entry: it works the pool
        out and calls through the second slot (the handler), which returns
        to the row's address."""
        m = self.model
        m.r[15], m.pr = sp if sp is not None else T.GAME_SP, T.HALT
        seen = {}

        def at_call(model):
            seen["regs"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)
        m.watches = {self.pr - 4: at_call}
        self.steps, self.releases = [], []
        first = len(m.writes)
        try:
            m.go(self.routine, self.pr)
        finally:
            m.watches = {}
        self.t.assertEqual((m.r[8:15], m.sr, m.gbr, m.mach, m.macl), seen["regs"])
        self.t.assertEqual(self.steps, [2, 4, 5, 6, 8])
        self.t.assertEqual(self.releases, [1, 2])        # the exception, then the placeholder
        return m.writes[first:]


class StageTests(unittest.TestCase):
    def setUp(self):
        self.programs = need()
        need_build()
        self.places = Places()
        self.places.__enter__()

    def tearDown(self):
        self.places.__exit__()

    def test_stage(self):
        """Each image binds: the block's slot is the second slot and both
        returns are the row's. Each of six changes refuses with 0x95C;
        another image binds no row and changes nothing."""
        for name, path, entry in self.programs:
            with self.subTest(program=name):
                g = CallGame(self, path, entry)
                r = g.r
                g.model.write(r["slot"], g.init)                   # as before install
                self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
                block = g.lib.harness_block().contents
                self.assertEqual((block[0], block[1], block[9]), (r["slot"], r["pr"], r["pr"]))
                jsr = 0x410B if r["reg"] == 3 else 0x430B
                op = g.model.read(r["load"], 2)
                cases = {
                    "a changed jsr": lambda w: w(r["pr"] - 4, jsr, 2),
                    "a load that names another literal": lambda w: w(r["load"], op + 1, 2),
                    "a changed delay word": lambda w: w(r["pr"] - 2, 0x0009 if r["delay"] == 0x7420 else 0x7420, 2),
                    "the second slot not holding the initializer": lambda w: w(r["slot"], g.init + 0x20),
                }
                if r["reg"] == 3:
                    cases["one of the R3 form's words changed"] = lambda w: w(r["load"] + 4, R3_OPS[1] ^ 0x0010, 2)
                for what, mutate in cases.items():
                    self.assertEqual(g._stage(mutate_ram=mutate)[0], 0x95C, what)
                record = (U32 * 18)(*g.record)
                record[7] = g.startup_slot + 4                     # the record's start-up slot
                self.assertEqual(g._stage(record=record)[0], 0x95C, "the record's start-up slot")
                sha = bytearray(g.sha)
                sha[0] ^= 1
                result, selected, before, after = g._stage(sha=bytes(sha))
                self.assertEqual((result, selected), (0, 0))
                self.assertEqual(before, after)

    def test_calls(self):
        """Each program's second call from its routine's entry through the
        handler, several in a row with allocations between, at game IMASK 0
        and 15. After each, the heap is the first install's word for word,
        the count rises by one and R8 to R14, SR, GBR, MACH and MACL are
        restored; nothing writes the worker's bytes."""
        for name, path, entry in self.programs:
            for mask in (0, 15):
                with self.subTest(program=name, imask=mask):
                    g = CallGame(self, path, entry, mask)
                    m = g.model
                    payload = m.block(g.payload, g.upper - g.payload)
                    patterns = (
                        lambda: [],
                        lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
                        lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
                        lambda: T.HeapRestartTests.fill(g),
                    )
                    for count in range(1, 5):
                        first = len(m.writes)
                        g.releases = []
                        patterns[count % len(patterns)]()
                        self.assertTrue(all(x == 2 for x in g.releases))
                        writes = m.writes[first:] + g.call()
                        touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                   (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                        self.assertEqual(touched, [], "nothing writes the worker's bytes")
                        self.assertEqual(g.state(), g.snapshot)
                        self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                        block = g.lib.harness_block().contents
                        self.assertEqual((block[7], block[8], block[9]), (count, 0, g.pr2))
                        self.assertEqual(m.sr & 0xF0, mask << 4)

    def test_other_return(self):
        """The start-up call's return as PR: 0x31 at the frame word, EXPECT
        the row's return."""
        for name, path, entry in self.programs:
            with self.subTest(program=name):
                g = CallGame(self, path, entry)
                m = g.model
                m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, g.startup_return
                with self.assertRaises(T.Stop) as stop:
                    m.go(g.entry, g.startup_return)
                e = stop.exception
                self.assertEqual((e.code, e.value, e.expect),
                                 (0x31, g.startup_return & 0x1FFFFFFF, g.pr & 0x1FFFFFFF))


if __name__ == "__main__":
    unittest.main()
