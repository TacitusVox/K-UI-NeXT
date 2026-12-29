#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 2b (docs/cdda-f1-later-round-2b-spec.md): the
DIRECT32 heap restarts. Roadsters (PAL T22901D 50, US T22901N) load their one
slot twice, from the SDK's start-up call and from a 21-instruction restart
routine of the game's own; Cool Boarders Burrrn (J, 6107174) calls its
initializer again through a second slot, round 2's call form on DIRECT32.
With TOY_HEAP_DIRECT the stage proves Roadsters' direct rows (0x5D) and the
fourth call row (0x5C) with DIRECT32's six instructions, and the handler
replays a DIRECT32 initializer behind the block's family word.

This test runs, in the SH model of tests/test_native_heap_restart.py, the
games' own code (the restart routine, the initializer, allocate and release
of the supplied original programs), the linked handler and release hook of a
TOY_HEAP_DIRECT=1 build, and the production C (the stage's bind and install,
the worker's step and release checks):
  test_rows           the reader's rows against the originals
  test_stage          each image binds: the block's slot, its three returns
                      and its family word; Roadsters' refusals with 0x95D and
                      Cool Boarders Burrrn's with 0x95C; another image binds
                      no row and changes nothing
  test_restarts       each program's heap restart through the handler, from
                      its own routine (Roadsters with each of its three
                      returns in turn), several in a row with game
                      allocations between, at game IMASK 0 and 15; the heap
                      as the first install left it, the count up by one, the
                      lease's payload (a pattern) unchanged
  test_other_return   Roadsters' start-up return stops at step 2 (0x31)
  test_family_word    a family word that disagrees with the record stops at
                      step 2 with AT 0x15 (a DIRECT32 record with 0; with
                      KUI_RIPPIN_STARTUP, a TAIL32 record with a cell)
  test_release_return on a DIRECT32 block, a release whose PR is the TAIL32
                      return stops at step 3a (0x32, AT 0x14), and the
                      reverse
With K-UI's side (commit 2), test_rows also compares K-UI's rows, and
  test_proof          K-UI's routine proof passes on each Roadsters original
                      and refuses edited copies: a changed routine
                      instruction, a third load of the slot, an aligned word
                      naming the slot, a cell word giving another pool, and
                      (a harness built with the row's load moved) a row whose
                      load is not the routine + 26; the reviewed proof passes
                      on Cool Boarders Burrrn with DIRECT32 and refuses an
                      image that is not listed

No game bytes are stored here. Supply them and the built reader:

  KUI_ROADSTERS_PAL_STARTUP=/path/T22901D/1ST_READ.BIN \\
  KUI_ROADSTERS_US_STARTUP=/path/T22901N/1ST_READ.BIN \\
  KUI_COOLBOARDERS_STARTUP=/path/6107174/1ST_READ.BIN \\
  [KUI_RIPPIN_STARTUP=/path/MK-51010/1ST_READ.BIN] \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_direct.py

Without the programs or a TOY_HEAP_DIRECT=1 build, the tests that need them
are skipped and say so.
"""
import ctypes
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_heap_restart as T  # noqa: E402

U32 = ctypes.c_uint32
MASK = 0xFFFFFFFF
# The variable, the name, and (Roadsters) the index of its direct row or
# (Cool Boarders Burrrn) the entry of its second routine.
ROADSTERS = (("KUI_ROADSTERS_PAL_STARTUP", "RoadstersPAL", 0),
             ("KUI_ROADSTERS_US_STARTUP", "RoadstersUS", 1))
COOL = ("KUI_COOLBOARDERS_STARTUP", "CoolBoarders169", 0x8C063326)
# Roadsters' start-up calls return here (docs/cdda-f1-later-round-2b-spec.md 3.1).
STARTUP_RETURN = {"RoadstersPAL": 0x8C015608, "RoadstersUS": 0x8C015488}
# As the call rows' test: the pools run from above each image to 8D000000, so
# the model's own places go below the IP window.
PLACES = {"GAME_SP": 0x8C00F000, "CODE": 0x8C002000, "WORKER_STACK": 0x8C004000,
          "BP_CHECK": 0x8C004800, "BP_STEP": 0x8C004900, "BP_LOW": 0x8C004A00,
          "RESUME_CELL": 0xAC005000, "BLOCK": 0xAC005100, "WORKER_DEST": 0xAC001800,
          "TRACE_TABLE": 0x8C006000, "BAD_SP": 0x8C001000}
DIRECT_SIX = ((0, 0xFFFF, 0x741F), (1, 0xFF00, 0xD300), (2, 0xFFFF, 0xE6E0),
              (3, 0xFF00, 0xD700), (4, 0xFFFF, 0x2469), (5, 0xFF00, 0xD200))


def programs():
    paths = [(name, os.environ.get(var), extra) for var, name, extra in ROADSTERS + (COOL,)]
    missing = [var for (var, _, _), (_, path, _) in zip(ROADSTERS + (COOL,), paths) if not path]
    if missing:
        raise unittest.SkipTest("Not run: supply " + ", ".join(missing))
    return paths


def need_build():
    if not T.BUILD:
        raise unittest.SkipTest("Not run: supply KUI_HEAP_RESTART_BUILD")
    if not T.DIRECT or T.PLASMA_E:     # TOY_PLASMA_E=1 has the replay without these rows
        raise unittest.SkipTest("Not run: the build is not a TOY_HEAP_DIRECT=1 build")


class Places:
    """The model's places for these games while a test runs."""

    def __enter__(self):
        self.saved = {k: getattr(T, k) for k in PLACES}
        for k, v in PLACES.items():
            setattr(T, k, v)

    def __exit__(self, *exc):
        for k, v in self.saved.items():
            setattr(T, k, v)


def direct_rows():
    lib = T.harness()
    out, shas = (U32 * 10 * 2)(), (ctypes.c_uint8 * 32 * 2)()
    lib.harness_direct_rows(out, shas)
    return [dict(bytes=r[0], slot=r[1], routine=r[2], cell=r[3], load=r[4], reg=r[5], pr=list(r[6:9]),
                 sha=bytes(s)) for r, s in zip(out, shas)]


def call_rows():
    lib = T.harness()
    out, shas = (U32 * 7 * 8)(), (ctypes.c_uint8 * 32 * 8)()
    n = lib.harness_call_rows_all(out, shas)
    return [dict(bytes=r[0], startup=r[1], slot=r[2], load=r[3], pr=r[4], reg=r[5], delay=r[6], sha=bytes(s))
            for r, s in list(zip(out, shas))[:n]]


def ops():
    out = (ctypes.c_uint16 * 21)()
    T.harness().harness_direct_ops(out)
    return list(out)


def record(image, slot, excused):
    """K-UI's pieces: the one DIRECT32 allocator, the slot and the call."""
    rec, call = (U32 * 18)(), (U32 * 5)()
    result = T.harness().harness_direct_record(image, len(image), T.LOAD, slot, excused, rec, call)
    return result, rec, list(call)


def kui_rows():
    lib = T.harness()
    out, shas = (U32 * 4 * 3)(), (ctypes.c_uint8 * 32 * 3)()
    lib.harness_kui_direct_rows(out, shas)
    return [dict(bytes=r[0], slot=r[1], routine=r[2], load=r[3], sha=bytes(s)) for r, s in zip(out, shas)]


def routine(image, sha, lib=None):
    """K-UI's routine proof on K-UI's own record: (result, record, call)."""
    rec, call = (U32 * 18)(), (U32 * 5)()
    result = (lib or T.harness()).harness_kui_routine(bytes(image), len(image), T.LOAD, sha, rec, call)
    return result, list(rec), list(call)


def moved_harness():
    """The harness with Roadsters (PAL)'s row load moved by 2 in K-UI's table
    (HARNESS_DIRECT_LOAD_MOVED; host only)."""
    work = Path(tempfile.mkdtemp(prefix="heap-direct-moved-"))
    out = work / "harness.so"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror",
                    "-fPIC", "-shared", *T.FLAGS, "-DHARNESS_DIRECT_LOAD_MOVED=1", "-I", str(T.ROOT / "include"),
                    "-I", str(T.ROOT / "src/loader"), str(T.HARNESS), str(T.ROOT / "src/core/vmu_native_patch.c"),
                    "-o", str(out)], check=True)
    lib = ctypes.CDLL(str(out))
    shutil.rmtree(work)
    return lib


def half(image, a):
    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], "little")


def word(image, a):
    return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 4], "little")


class DirectGame(T.Game):
    """One of the three programs in UT's model; its pool starts again through
    the handler, from Roadsters' restart routine or Cool Boarders Burrrn's
    second routine."""

    def __init__(self, test, name, path, extra, sr_mask=0):
        self.t, self.lib, self.name = test, T.harness(), name
        self.image, self.sha = T.program(path)
        self.model = T.Model(self.image)
        self.model.sr = (self.model.sr & ~0xF0) | (sr_mask << 4)
        self.read_cb = T.READ(self._read)
        self.call_cb = T.CALL(self._call)
        self.mutate, self.steps, self.releases = {}, [], []
        self.roadsters = name in STARTUP_RETURN
        if self.roadsters:
            self.d = direct_rows()[extra]
            test.assertEqual((self.d["bytes"], self.d["sha"]), (len(self.image), self.sha))
            startup, block_slot, excused = self.d["slot"], self.d["slot"], self.d["routine"] + 26
            self.pr, self.pr2, self.pr3 = self.d["pr"]
            self.routine = self.d["routine"]
        else:
            self.c = next(r for r in call_rows() if r["sha"] == self.sha and r["bytes"] == len(self.image))
            startup, block_slot, excused = self.c["startup"], self.c["slot"], 0
            self.pr = self.pr2 = self.pr3 = self.c["pr"]
            self.routine = extra
        result, self.record, first = record(self.image, startup, excused)
        test.assertEqual(result, 0)
        words = list(self.record)
        (_, _, self.family, _, _, _, self.init, self.startup_slot, _, self.allocate, self.release,
         self.dispatch_cell, self.dispatch_table, self.sentinel, self.cursor_cell,
         self.begin_cell, self.bytes_cell, self.copy_cell) = words
        test.assertEqual(self.family, 3)
        self.begin, self.heap_bytes, self.startup_return = first[3], first[4], first[2]
        self.row = [len(self.image), startup, block_slot, 0, self.pr]
        test.assertGreater(self.begin & 0x1FFFFFFF, 0x0C010000)
        self.lib.harness_set_call(self.begin, self.heap_bytes)
        self.lib.harness_set_low_hook(T.BP_LOW)
        self._first_install()
        self._load_worker()
        if self.roadsters:
            # The game's cell, as its start-up left it: the routine and the
            # stage's direct row work the pool out from it.
            self.model.write(self.d["cell"], self.begin - 32)
        self.model.write(self.startup_slot, T.BP_LOW)   # the low heap hook, as at bind
        self.model.writes.clear()
        self._stage()
        self._arm()

    def state(self):
        """UT's words, less those a DIRECT32 record has none of (its
        dispatch cell)."""
        words = (self.begin_cell, self.copy_cell, self.bytes_cell, self.dispatch_cell, self.sentinel,
                 self.sentinel + 4, self.cursor_cell, self.header, self.header + 4, self.upper,
                 self.upper + 4, self.row[2])
        return {a: self.model.read(a) for a in words if a & 0x1FFFFFFF}

    def restart(self, which=0, sp=None):
        """The game's own restart: Roadsters' routine, entered as from its
        caller's JSR (PR the row's return WHICH), works the pool out and jumps
        through the slot (the handler); Cool Boarders Burrrn's second routine
        calls through the second slot. Either returns to the row's address."""
        m = self.model
        ret = (self.pr, self.pr2, self.pr3)[which]
        m.r[15], m.pr = sp if sp is not None else T.GAME_SP, ret if self.roadsters else T.HALT
        seen = {}

        def at_call(model):
            seen["regs"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)
        at = self.routine + 2 * 19 if self.roadsters else self.pr - 4      # the JMP, or the JSR
        m.watches = {at: at_call}
        self.steps, self.releases = [], []
        first = len(m.writes)
        try:
            m.go(self.routine, ret)
        finally:
            m.watches = {}
        self.t.assertEqual((m.r[8:15], m.sr, m.gbr, m.mach, m.macl), seen["regs"])
        self.t.assertEqual(self.steps, [2, 4, 5, 6, 8])
        self.t.assertEqual(self.releases, [1, 2])        # the exception, then the placeholder
        return m.writes[first:]


def fill(g):
    held = []
    while True:
        p = g.alloc(0x10000)
        if not p:
            break
        held.append(p)
    assert len(held) > 40, len(held)
    for p in held[1::2]:
        g.free(p)


class Base(unittest.TestCase):
    def setUp(self):
        self.programs = programs()
        need_build()
        self.places = Places()
        self.places.__enter__()

    def tearDown(self):
        self.places.__exit__()


class RowTests(unittest.TestCase):
    def test_rows(self):
        """The reader's rows against the originals. Roadsters: the size and
        SHA-256; the slot holds the initializer and two PC-relative loads name
        it, the start-up call's and the routine's (at routine + 26, its 14th
        instruction); the routine's 21 instructions; its literals; the
        caller's load of the routine; each return after JSR @reg and NOP. The
        routine, run from its entry to its JMP, passes the start-up call's
        pool and jumps to the initializer. Cool Boarders Burrrn's call row:
        the second slot holds the initializer, its one load is the row's, the
        call is the R3 form, and the second routine passes the first call's
        pool."""
        paths = programs()
        need_build()
        want = ops()
        self.assertEqual(len(want), 21)
        lib = T.harness()
        kui = kui_rows()
        self.assertEqual(len(kui), 3)
        for (name, path, extra) in paths:
            with self.subTest(program=name):
                image, sha = T.program(path)
                if name in STARTUP_RETURN:
                    d = direct_rows()[extra]
                    self.assertEqual((len(image), sha), (d["bytes"], d["sha"]))
                    k = [x for x in kui if x["sha"] == sha and x["bytes"] == len(image)]
                    self.assertEqual([(x["slot"], x["routine"], x["load"]) for x in k],
                                     [(d["slot"], d["routine"], d["routine"] + 26)])
                    result, rec, first = record(image, d["slot"], d["routine"] + 26)
                    self.assertEqual(result, 0)
                    init = rec[6]
                    self.assertEqual(word(image, d["slot"]) & 0x1FFFFFFF, init & 0x1FFFFFFF)
                    self.assertEqual(rec[7], d["slot"])
                    loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                             if half(image, T.LOAD + i) >> 12 == 0xD and
                             T.literal(T.LOAD + i, half(image, T.LOAD + i)) == d["slot"]]
                    self.assertEqual(loads, [first[0], d["routine"] + 26])
                    self.assertEqual(first[2], STARTUP_RETURN[name])
                    for i, w in enumerate(want):
                        op = half(image, d["routine"] + 2 * i)
                        self.assertEqual(op & 0xFF00 if w >> 12 == 0xD else op, w, i)
                    lit = [T.literal(d["routine"] + 2 * i, half(image, d["routine"] + 2 * i)) for i in range(21)]
                    self.assertEqual((word(image, lit[1]), word(image, lit[6])), (d["cell"], d["cell"]))
                    self.assertEqual((word(image, lit[2]), word(image, lit[4]), word(image, lit[7])),
                                     (0xE0000000, 0x80000000, 0x0D000000))
                    self.assertEqual(lit[13], d["slot"])
                    op = half(image, d["load"])
                    self.assertEqual(op & 0xFF00, 0xD000 | d["reg"] << 8)
                    self.assertEqual(word(image, T.literal(d["load"], op)), d["routine"])
                    for pr in d["pr"]:
                        self.assertEqual((half(image, pr - 4), half(image, pr - 2)), (0x400B | d["reg"] << 8, 0x0009))
                    m = T.Model(image)
                    m.r[15] = 0x8C00F000
                    m.write(d["cell"], first[3] - 32)            # as the start-up left it
                    m.go(d["routine"], d["routine"] + 2 * 19)
                    self.assertEqual((m.r[4], m.r[5]), (first[3], first[4]))
                    self.assertEqual(m.r[3], word(image, d["slot"]))
                else:
                    c = [r for r in call_rows() if r["sha"] == sha and r["bytes"] == len(image)]
                    self.assertEqual(len(c), 1)
                    c = c[0]
                    k = [x for x in kui if x["sha"] == sha and x["bytes"] == len(image)]
                    self.assertEqual([(x["slot"], x["routine"], x["load"]) for x in k], [(c["startup"], 0, 0)])
                    self.assertEqual(lib.harness_kui_call_image(sha, len(image)), 1)
                    result, rec, first = record(image, c["startup"], 0)
                    self.assertEqual(result, 0)
                    init = rec[6]
                    self.assertEqual(word(image, c["slot"]) & 0x1FFFFFFF, init & 0x1FFFFFFF)
                    result, _, second = record(image, c["slot"], 0)
                    self.assertEqual(result, 0)
                    self.assertEqual((second[0], second[2]), (c["load"], c["pr"]))
                    self.assertEqual((second[3], second[4]), (first[3], first[4]))
                    loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                             if half(image, T.LOAD + i) >> 12 == 0xD and
                             T.literal(T.LOAD + i, half(image, T.LOAD + i)) == c["slot"]]
                    self.assertEqual(loads, [c["load"]])
                    self.assertEqual((c["reg"], c["delay"]), (3, 0x7420))
                    self.assertEqual(half(image, c["load"]) & 0xFF00, 0xD300)
                    self.assertEqual(tuple(half(image, c["load"] + 2 + 2 * i) for i in range(4)),
                                     (0x3508, 0x2F02, 0x6403, 0x75E0))
                    self.assertEqual((half(image, c["pr"] - 4), half(image, c["pr"] - 2)), (0x430B, 0x7420))
                    m = T.Model(image)
                    m.r[15] = 0x8C00F000
                    m.go(extra, c["pr"] - 4)
                    self.assertEqual(((m.r[4] + 32) & MASK, m.r[5]), (first[3], first[4]))
                    self.assertEqual(m.r[3], word(image, c["slot"]))
                self.assertEqual(lib.harness_kui_direct_image(sha, len(image)), 1)
                self.assertEqual(lib.harness_kui_direct_image(sha, len(image) + 2), 0)
                # DIRECT32's six instructions, the reader's family-aware check.
                six = [half(image, init + 2 * i) for i in range(6)]
                for i, mask, value in DIRECT_SIX:
                    self.assertEqual(six[i] & mask, value, i)
                self.assertEqual([word(image, T.literal(init + 2 + 4 * k, six[1 + 2 * k])) for k in range(3)],
                                 [rec[17], rec[15], rec[16]])          # the copy, begin and bytes cells


class ProofTests(unittest.TestCase):
    def test_proof(self):
        """K-UI's routine proof (docs/cdda-f1-later-round-2b-spec.md 3.3)
        passes on each Roadsters original, its call the start-up call. Edited
        copies, read under the row (same size and SHA-256 given), each
        refuse: a changed routine instruction; a third load of the slot; an
        aligned word naming the slot; a cell word giving another pool; and,
        with the row's load moved in K-UI's table, the original itself. The
        reviewed proof passes on Cool Boarders Burrrn with its DIRECT32
        allocator, and refuses an edited copy, which is not listed."""
        paths = programs()
        need_build()
        for name, path, extra in paths:
            image, sha = T.program(path)
            if name not in STARTUP_RETURN:
                with self.subTest(program=name):
                    rec, first, second = (U32 * 18)(), (U32 * 5)(), (U32 * 5)()
                    lib = T.harness()
                    self.assertEqual(lib.harness_kui_calls(image, len(image), T.LOAD, sha, rec, first, second), 0)
                    self.assertEqual(rec[2], 3)                                  # DIRECT32
                    edited = bytearray(image)
                    spare = max(i for i in range(0, len(edited) - 3, 4) if edited[i:i + 4] == bytes(4))
                    edited[spare] = 1
                    self.assertEqual(lib.harness_kui_calls(bytes(edited), len(edited), T.LOAD,
                                                           T.hashlib.sha256(edited).digest(), rec, first, second), -1)
                continue
            d = direct_rows()[extra]
            with self.subTest(program=name):
                result, rec, call = routine(image, sha)
                self.assertEqual(result, 0)
                self.assertEqual((rec[2], rec[7]), (3, d["slot"]))
                _, _, first = record(image, d["slot"], d["routine"] + 26)
                self.assertEqual(call, list(first))
                self.assertEqual(call[2], STARTUP_RETURN[name])
                lit = [T.literal(d["routine"] + 2 * i, half(image, d["routine"] + 2 * i)) for i in range(21)]

                def put(img, a, v, n=4):
                    img[a - T.LOAD:a - T.LOAD + n] = v.to_bytes(n, "little")
                changed = bytearray(image)
                put(changed, d["routine"] + 6, 0x6523, 2)
                third = bytearray(image)
                # A word within a load's reach below the slot, outside the
                # routine, its literals and the start-up call's load: MOV.L
                # @(disp,PC),R3 in its low halfword names the slot.
                keep = set(range(d["routine"], d["routine"] + 42)) | set(lit) | {first[0]}
                at = [a for a in range(d["slot"] - 4, d["slot"] - 1020, -4)
                      if not keep & {a, a + 2} and a >= T.LOAD]
                self.assertTrue(at)
                at = at[0]
                put(third, at, 0xD300 | ((d["slot"] - ((at + 4) & ~3)) // 4), 2)
                self.assertEqual(T.literal(at, half(third, at)), d["slot"])
                naming = bytearray(image)
                spare = max(i for i in range(0, len(naming) - 3, 4) if naming[i:i + 4] == bytes(4))
                put(naming, T.LOAD + spare, d["slot"])
                cases = {"a changed routine instruction": changed, "a third load of the slot": third,
                         "an aligned word naming the slot": naming}
                # The routine's cell (both literals) moved to another word of
                # the file, one whose word gives another pool. (The cell's own
                # word changed would move the start-up call's pool with it.)
                cell = word(image, lit[1])
                self.assertTrue(T.LOAD <= cell and cell + 4 <= T.LOAD + len(image))

                def base(w):
                    return (w | 0x80000000) & ~31 & T.MASK
                other = next(cell + 4 * k for k in range(1, 64) if cell + 4 * k + 4 <= T.LOAD + len(image) and
                             base(word(image, cell + 4 * k)) != base(word(image, cell)))
                pool = bytearray(image)
                put(pool, lit[1], other)
                put(pool, lit[6], other)
                cases["a cell word giving another pool"] = pool
                for what, img in cases.items():
                    self.assertEqual(routine(img, sha)[0], -2, what)
                if name == "RoadstersPAL":
                    moved = moved_harness()
                    out, shas = (U32 * 4 * 3)(), (ctypes.c_uint8 * 32 * 3)()
                    moved.harness_kui_direct_rows(out, shas)
                    self.assertEqual(out[1][3], d["routine"] + 28)
                    self.assertEqual(routine(image, sha, moved)[0], -2, "a row whose load is not the routine + 26")


class StageTests(Base):
    def test_stage(self):
        """Each image binds: the block's slot (Roadsters: the startup slot;
        Cool Boarders Burrrn: the second slot), its three returns and its
        family word (the record's bytes cell). Roadsters refuses with 0x95D
        on a changed routine instruction, each literal (the cell twice, the
        three constants, the slot's address), the pool, the caller's load and
        each of the three JSRs; Cool Boarders Burrrn with 0x95C on each of the
        six DIRECT32 words and each of the three cell literals. Another image
        binds no row and changes nothing."""
        for name, path, extra in self.programs:
            with self.subTest(program=name):
                g = DirectGame(self, name, path, extra)
                block = g.lib.harness_block().contents
                self.assertEqual((block[0], block[1], block[9], block[10], block[11]),
                                 (g.row[2], g.pr, g.pr2, g.bytes_cell, g.pr3))
                cases = {}
                if g.roadsters:
                    d = g.d
                    self.assertEqual(g.row[2], g.startup_slot)
                    self.assertEqual(len({g.pr, g.pr2, g.pr3}), 3)
                    lit = [T.literal(d["routine"] + 2 * i, g.model.read(d["routine"] + 2 * i, 2)) for i in range(21)]
                    jsr = 0x400B | d["reg"] << 8
                    cases.update({
                        "a changed routine instruction": lambda w: w(d["routine"] + 6, 0x6523, 2),
                        "the cell's first literal": lambda w: w(lit[1], d["cell"] + 4),
                        "the cell's second literal": lambda w: w(lit[6], d["cell"] + 4),
                        "the constant E0000000": lambda w: w(lit[2], 0xF0000000),
                        "the constant 80000000": lambda w: w(lit[4], 0xA0000000),
                        "the constant 0D000000": lambda w: w(lit[7], 0x0C000000),
                        "the slot's literal address": lambda w: w(d["routine"] + 26,
                                                                 g.model.read(d["routine"] + 26, 2) + 1, 2),
                        "the pool (the cell's word)": lambda w: w(d["cell"], g.model.read(d["cell"]) + 0x20),
                        "the caller's load": lambda w: w(d["load"], g.model.read(d["load"], 2) + 1, 2),
                        "the caller's register": lambda w: w(d["load"], g.model.read(d["load"], 2) ^ 0x0100, 2),
                    })
                    for i, pr in enumerate(d["pr"]):
                        cases["JSR %d" % (i + 1)] = (lambda pr: lambda w: w(pr - 4, jsr ^ 0x0100, 2))(pr)
                        cases["NOP %d" % (i + 1)] = (lambda pr: lambda w: w(pr - 2, 0x7420, 2))(pr)
                    code = 0x95D
                else:
                    self.assertEqual(g.row[2], g.c["slot"])
                    self.assertEqual({g.pr, g.pr2, g.pr3}, {g.c["pr"]})
                    code = 0x95C
                    for k, cell in enumerate((g.copy_cell, g.begin_cell, g.bytes_cell)):
                        at = T.literal(g.init + 2 + 4 * k, g.window[1 + 2 * k])
                        cases["cell literal %d" % k] = (lambda at, cell: lambda w: w(at, cell + 4))(at, cell)
                g.model.write(g.row[2], g.init if not g.roadsters else T.BP_LOW)   # as before install
                self.assertEqual(g._stage(mutate_ram=lambda w: None)[:2], (0, 1))
                for what, mutate in cases.items():
                    self.assertEqual(g._stage(mutate_ram=mutate)[0], code, what)
                window = g.window
                for i, mask, value in DIRECT_SIX:
                    changed = (ctypes.c_uint16 * 6)(*window)
                    changed[i] ^= 0x0001 if mask == 0xFFFF else 0x0100
                    g.window = changed
                    self.assertEqual(g._stage(mutate_ram=lambda w: None)[0], code, "DIRECT32 word %d" % i)
                g.window = window
                rec = (U32 * 18)(*g.record)
                rec[7] = g.startup_slot + 4                     # the record's startup slot
                self.assertEqual(g._stage(record=rec)[0], code, "the record's startup slot")
                sha = bytearray(g.sha)
                sha[0] ^= 1
                result, selected, before, after = g._stage(sha=bytes(sha))
                self.assertEqual((result, selected), (0, 0))
                self.assertEqual(before, after)


class RestartTests(Base):
    def test_restarts(self):
        """Each program's heap restart through the handler, from its own
        routine (Roadsters with each of its three returns in turn), several
        in a row with game allocations between, at game IMASK 0 and 15. After
        each: the heap as the first install left it, word for word; the count
        up by one; R8 to R14, SR, GBR, MACH and MACL as at the call; the
        lease's payload, filled with a pattern at the first install, unchanged
        and written by nothing."""
        for name, path, extra in self.programs:
            for mask in (0, 15):
                with self.subTest(program=name, imask=mask):
                    g = DirectGame(self, name, path, extra, mask)
                    m = g.model
                    payload = m.block(g.payload, g.upper - g.payload)
                    patterns = (
                        lambda: [],
                        lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
                        lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
                        lambda: fill(g),
                        lambda: [g.free(p) for p in [g.alloc(0x800 * (i % 5 + 1)) for i in range(40)][::2]],
                        lambda: [],
                    )
                    for count, pattern in enumerate(patterns, 1):
                        first = len(m.writes)
                        g.releases = []
                        pattern()
                        self.assertTrue(all(x == 2 for x in g.releases))
                        writes = m.writes[first:] + g.restart(count % 3 if g.roadsters else 0)
                        touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                                   (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
                        self.assertEqual(touched, [], "nothing writes the lease's payload")
                        self.assertEqual(g.state(), g.snapshot)
                        self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
                        block = g.lib.harness_block().contents
                        self.assertEqual((block[7], block[8]), (count, 0))
                        self.assertEqual(m.sr & 0xF0, mask << 4)

    def test_other_return(self):
        """Roadsters' start-up return as PR stops at step 2 (0x31) at the
        frame word, EXPECT the row's first return, before any game code."""
        for name, path, extra in self.programs:
            if name not in STARTUP_RETURN:
                continue
            with self.subTest(program=name):
                g = DirectGame(self, name, path, extra)
                self.assertEqual(g.startup_return, STARTUP_RETURN[name])
                m = g.model
                m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, T.GAME_SP, g.startup_return
                g.steps = []
                with self.assertRaises(T.Stop) as stop:
                    m.go(g.entry, g.startup_return)
                e = stop.exception
                self.assertEqual((e.code, e.value, e.expect),
                                 (0x31, g.startup_return & 0x1FFFFFFF, g.pr & 0x1FFFFFFF))
                self.assertEqual(g.lib.harness_block().contents[8], 0)    # not armed: no game code ran

    def test_family_word(self):
        """A block whose family word disagrees with the record stops at step
        2 with AT 0x15: 0 on each DIRECT32 record; with KUI_RIPPIN_STARTUP,
        the record's bytes cell on Rippin' Riders' TAIL32 record."""
        for name, path, extra in self.programs:
            with self.subTest(program=name):
                g = DirectGame(self, name, path, extra)
                g.model.write(T.BLOCK + 40, 0)
                g.lib.harness_block().contents[10] = 0
                with self.assertRaises(T.Stop) as stop:
                    g.restart()
                e = stop.exception
                self.assertEqual((e.code, e.at, e.value, e.expect), (0x31, 0x15, 0, g.bytes_cell))
                self.assertEqual(g.steps, [])
        rippin = os.environ.get("KUI_RIPPIN_STARTUP")
        if not rippin:
            print("test_family_word: the TAIL32 case not run (supply KUI_RIPPIN_STARTUP)", file=sys.stderr)
            return
        import test_native_heap_call as C
        with self.subTest(program="RippinRiders (TAIL32)"):
            g = C.CallGame(self, rippin, 0x8C0819C6)
            self.assertEqual(g.lib.harness_block().contents[10], 0)
            g.model.write(T.BLOCK + 40, g.bytes_cell)
            g.lib.harness_block().contents[10] = g.bytes_cell
            with self.assertRaises(T.Stop) as stop:
                g.call()
            e = stop.exception
            self.assertEqual((e.code, e.at, e.value, e.expect), (0x31, 0x15, g.bytes_cell, 0))

    def test_release_return(self):
        """Step 3a on an armed block: with the family word set (DIRECT32) a
        release whose PR is the TAIL32 return stops with 0x32 at AT 0x14,
        EXPECT the DIRECT32 return; with the family word 0, a release from
        the DIRECT32 return stops the same way, EXPECT the TAIL32 return. The
        matching return passes AT 0x14."""
        for name, path, extra in self.programs:
            with self.subTest(program=name):
                g = DirectGame(self, name, path, extra)
                block = g.lib.harness_block().contents
                out = (U32 * 4)()
                for family, pr, expect in ((g.bytes_cell, g.ret, g.direct_ret), (0, g.direct_ret, g.ret)):
                    block[8], block[10] = g.payload, family
                    code = g.lib.harness_release(g.payload, pr, out)
                    self.assertEqual((code, out[0], out[1], out[2]),
                                     (0x32, 0x14, pr & 0x1FFFFFFF, expect & 0x1FFFFFFF))
                    block[8] = g.payload
                    code = g.lib.harness_release(g.payload, expect, out)
                    self.assertTrue(code == 0 or out[0] != 0x14, (hex(code), hex(out[0])))
                block[8], block[10] = 0, g.bytes_cell


if __name__ == "__main__":
    unittest.main()
