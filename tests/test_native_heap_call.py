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
              commit 1)
  test_proof  K-UI's reviewed proof with call rows: it passes on each
              original with two slots and two calls; on edited copies of
              Rippin' Riders a third pointer copy, a slot that does not hold
              the initializer, a second load of a slot and a second call
              with another pool each refuse, at that part of the proof.
              Unreal Tournament (PAL), where supplied: as before.

No game bytes are stored here. Supply them:

  KUI_RIPPIN_STARTUP=/path/MK-51010/1ST_READ.BIN \\
  KUI_SNOW_STARTUP=/path/MK-5101050/1ST_READ.BIN \\
  KUI_SPECOPS2_STARTUP=/path/T45004D/1ST_READ.BIN \\
  [KUI_UT_PAL_STARTUP=/path/T15113D/1ST_READ.BIN] python3 tests/test_native_heap_call.py

Without the programs the tests are skipped and say so.
"""
import ctypes
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402

# K-UI's call rows and the reader's rows are compiled under this switch.
if "-DKUI_NATIVE_HEAP_RESTART_CALL=1" not in T.FLAGS:
    T.FLAGS.append("-DKUI_NATIVE_HEAP_RESTART_CALL=1")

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


if __name__ == "__main__":
    unittest.main()
