#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unreal Tournament's second heap start (docs/cdda-unreal-round-2.md 5.8).

The game starts its pool a second time at every level change. With
TOY_HEAP_RESTART the CD music reader's stage points that second slot at the
worker's handler, which runs the game's own initializer, allocator and
release so the lease ends where the first install left it.

This test runs, in one SH model of main RAM:
  - the game's own code: the function that makes the second start, the
    initializer, allocate and release (the supplied original programs);
  - the linked handler and release hook, copied from the built worker with
    their literals moved to model addresses;
  - the production C: K-UI's rows and call proof, the stage's bind and
    install, the bottom transaction's checks, the lease and lifetime checks
    and the worker's step and release checks (tests/native_heap_restart).
Five level patterns run between six heap starts (the first install and five
restarts), at game IMASK 0 and 15. Mutations show each refusal's code.

No game bytes are stored here. Supply them and the built reader:

  KUI_UT_PAL_STARTUP=/path/PAL/1ST_READ.BIN KUI_UT_US_STARTUP=/path/US/1ST_READ.BIN \\
  KUI_HEAP_RESTART_BUILD=build/<dir> python3 tests/test_native_heap_restart.py

The build directory holds native-worker.elf from a TOY_HEAP_RESTART=1 build.
Without the programs or the build, the tests that need them are skipped and
say so.
"""
import ctypes
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
from check_vmu_native_worker_gateway import read_elf  # noqa: E402
from sh4_delay_slots import validate_delay_slot  # noqa: E402
from test_vmu_native_heap_execution import SH, signed, MASK  # noqa: E402

PAL = os.environ.get("KUI_UT_PAL_STARTUP")
US = os.environ.get("KUI_UT_US_STARTUP")
BUILD = os.environ.get("KUI_HEAP_RESTART_BUILD")
LOAD = 0x8C010000
LEASE_BYTES = 0x47000
GAME_SP = 0x8CFFFE6C                      # UT's stack (docs/cdda-unreal-stack.md)
CODE = 0x8CFE0000                         # the handler and hook, above the pool
WORKER_STACK = 0x8CFF0000                 # the worker stack the literals name
BP_CHECK, BP_STEP, BP_LOW = 0x8CFE2000, 0x8CFE2100, 0x8CFE2200
RESUME_CELL, BLOCK = 0xACFE3000, 0xACFE3100
WORKER_DEST, WORKER_BYTES = 0xACFDF000, 0x8000
TRACE_TABLE = 0x8CFE4000
HALT = 0xDEADBEEE
MAGIC = 0x4B485231
BAD_SP = 0x8CFE9000                       # RAM, in neither stack window

HARNESS = ROOT / "tests/native_heap_restart/harness.c"
FLAGS = ["-DKUI_NATIVE_EXIT_RULES=1", "-DKUI_NATIVE_EXIT_RULE_FORMS=1",
         "-DKUI_NATIVE_HEAP_RESTART=1", "-DKUI_VMU_NATIVE_READONLY_PROBE=1",
         "-DKUI_VMU_NATIVE_PERSISTENT_PROBE=1"]
U32 = ctypes.c_uint32
READ = ctypes.CFUNCTYPE(ctypes.c_bool, U32, ctypes.POINTER(U32))
CALL = ctypes.CFUNCTYPE(U32, U32, U32)


class Stop(Exception):
    def __init__(self, code, at, value, expect):
        super().__init__(f"stop {code:#x} at {at:#x}: {value:#x}, expected {expect:#x}")
        self.code, self.at, self.value, self.expect = code, at, value, expect


def harness():
    if not hasattr(harness, "lib"):
        work = Path(tempfile.mkdtemp(prefix="heap-restart-"))
        out = work / "harness.so"
        subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror",
                        "-fPIC", "-shared", *FLAGS, "-I", str(ROOT / "include"), "-I", str(ROOT / "src/loader"),
                        str(HARNESS), str(ROOT / "src/core/vmu_native_patch.c"), "-o", str(out)], check=True)
        lib = ctypes.CDLL(str(out))
        shutil.rmtree(work)
        lib.harness_block.restype = ctypes.POINTER(U32 * 9)
        lib.harness_ram.restype = ctypes.POINTER(ctypes.c_uint8)
        harness.lib = lib
    return harness.lib


def program(path):
    data = Path(path).read_bytes()
    return data, hashlib.sha256(data).digest()


class Model(SH):
    """The flat RAM model with the context and stack ops the hooks use,
    breakpoints (a Python function in place of a call) and watches."""

    PUSH = {0x4003: "sr", 0x4013: "gbr", 0x4002: "mach", 0x4012: "macl"}
    POP = {0x4007: "sr", 0x4017: "gbr", 0x4006: "mach", 0x4016: "macl"}

    def __init__(self, image):
        super().__init__(image)
        self.gbr, self.mach, self.macl = 0x0BB00000, 0x0AA00000, 0x0CC00000
        self.breaks, self.watches = {}, {}

    def plain(self, op, pc):
        n, kind = (op >> 8) & 15, op & 0xF0FF
        if kind in self.PUSH:
            self.executing = pc
            self.instructions += 1
            self.r[n] = (self.r[n] - 4) & MASK
            self.write(self.r[n], getattr(self, self.PUSH[kind]))
        elif kind in self.POP:
            self.executing = pc
            self.instructions += 1
            setattr(self, self.POP[kind], self.read(self.r[n]))
            self.r[n] = (self.r[n] + 4) & MASK
        elif kind == 0x002A:      # sts pr,Rn
            self.instructions += 1
            self.r[n] = self.pr
        elif kind == 0x402A:      # lds Rn,pr
            self.instructions += 1
            self.pr = self.r[n]
        else:
            super().plain(op, pc)

    def go(self, entry, stop, bound=2_000_000):
        self.pc = entry
        for _ in range(bound):
            pc = self.pc
            if pc in self.watches:
                self.watches[pc](self)
            if pc == stop:
                return
            if pc in self.breaks:
                result = self.breaks[pc](self)
                for i in range(1, 8):           # caller-saved: leave nothing usable
                    self.r[i] = (0xBAD00000 | i) & MASK
                self.r[0] = result & MASK
                self.pc = self.pr
                continue
            op = self.read(pc, 2)
            target, delay, n = None, False, (op >> 8) & 15
            if op >> 12 in (0xA, 0xB):
                target, delay = (pc + 4 + 2 * signed(op & 0xFFF, 12)) & MASK, True
                if op >> 12 == 0xB:
                    self.pr = pc + 4
            elif op & 0xF0FF in (0x400B, 0x402B):
                target, delay = self.r[n], True
                if op & 0xF0FF == 0x400B:
                    self.pr = pc + 4
            elif op == 0x000B:
                target, delay = self.pr, True
            elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                taken = bool(self.sr & 1) == (op >> 8 in (0x89, 0x8D))
                delay = op >> 8 in (0x8D, 0x8F)
                target = pc + 4 + 2 * signed(op & 255, 8) if taken else pc + (4 if delay else 2)
            if target is None:
                self.plain(op, pc)
                self.pc = pc + 2
            else:
                self.instructions += 1
                if delay:
                    slot = self.read(pc + 2, 2)
                    validate_delay_slot(slot, pc)
                    self.plain(slot, pc + 2)
                self.pc = target
        raise AssertionError("Model exceeded its instruction bound")


def literal(at, op):
    return ((at + 4) & ~3) + 4 * (op & 255)


class Game:
    """One program in the model: the first install, the linked handler and
    hook, the stage's bind and install, and the worker's checks."""

    def __init__(self, test, path, sr_mask=0):
        self.t, self.lib = test, harness()
        self.image, self.sha = program(path)
        self.model = Model(self.image)
        self.model.sr = (self.model.sr & ~0xF0) | (sr_mask << 4)
        self.read_cb = READ(self._read)
        self.call_cb = CALL(self._call)
        self.mutate, self.steps, self.releases = {}, [], []
        self.record = (U32 * 18)()
        first, second = (U32 * 5)(), (U32 * 5)()
        test.assertEqual(self.lib.harness_kui_calls(self.image, len(self.image), LOAD, self.sha,
                                                    self.record, first, second), 0)
        words = (U32 * 18)()
        self.lib.harness_heap_words(self.record, words)
        (_, _, _, _, _, _, self.init, self.startup_slot, _, self.allocate, self.release,
         self.dispatch_cell, self.dispatch_table, self.sentinel, self.cursor_cell,
         self.begin_cell, self.bytes_cell, self.copy_cell) = list(words)
        self.begin, self.heap_bytes = second[3], second[4]
        self.pr = second[2]
        rows, shas = (U32 * 5 * 2)(), (ctypes.c_uint8 * 32 * 2)()
        self.lib.harness_rows(rows, shas)
        self.row = next(list(r) for r, s in zip(rows, shas) if bytes(s) == self.sha)
        test.assertEqual(self.row[4], self.pr)
        self._first_install()
        self._load_worker()
        self._stage()
        self._arm()

    # The model's memory for the C side; any alias, RAM only.
    def _read(self, address, out):
        try:
            out[0] = self.model.read(address)
            return True
        except AssertionError:
            return False

    def _call(self, entry, argument):
        m = self.model
        m.r[4], m.pr, m.r[15] = argument, HALT, GAME_SP
        saved = m.r[8:15]
        m.go(entry, HALT)
        self.t.assertEqual(m.r[15], GAME_SP)
        self.t.assertEqual(m.r[8:15], saved)
        return m.r[0]

    def _first_install(self):
        """The game's first start with the initializer's own code, then the
        stage's bottom transaction (production checks, the game's code)."""
        self._call_init(self.begin, self.heap_bytes)
        self.lease = (U32 * 34)()
        self.t.assertEqual(self.lib.harness_bottom(self.read_cb, self.call_cb, self.record,
                                                   self.begin, self.heap_bytes, LEASE_BYTES,
                                                   ctypes.cast(self.lease, ctypes.c_void_p)), 0)
        lease = list(self.lease)
        self.header, self.payload, self.units, self.remaining = lease[25], lease[26], lease[27], lease[28]
        self.t.assertEqual(self.header, self.begin)
        self.t.assertEqual(self.payload, self.begin + 32)
        self.upper = self.header + 32 * self.units
        self.placeholder = self.upper + 32
        for at in range(self.payload, self.upper, 4):   # the worker's bytes
            self.model.write(at, (at * 2654435761) & MASK)
        self.model.writes.clear()

    def _call_init(self, begin, heap_bytes):
        m = self.model
        m.r[4], m.r[5], m.pr, m.r[15] = begin, heap_bytes, HALT, GAME_SP
        m.go(self.init, HALT)

    def _load_worker(self):
        """The linked hook and handler at CODE, their literals moved."""
        elf = read_elf(Path(BUILD) / "native-worker.elf")
        data, sections, symbols = elf[0], elf[3], elf[4]
        sym = {name.lstrip("_"): value for name, value in symbols.items()}
        hook, entry = sym["kui_vmu_native_readonly_release_hook"], sym["kui_native_heap_restart_entry"]
        self.t.assertEqual(entry[0], hook[0] + hook[1])
        begin, end = hook[0], entry[0] + entry[1]
        code = bytearray(self.elf_bytes(data, sections, begin, end - begin))
        moved = {sym["kui_native_heap_restart_block"][0]: (BLOCK, 1),
                 sym["kui_vmu_native_readonly_release_resume"][0]: (RESUME_CELL, 1),
                 sym["kui_vmu_native_readonly_release_check"][0]: (BP_CHECK, 1),
                 sym["kui_native_heap_restart_step"][0]: (BP_STEP, 1)}
        stack = [w for w in range(0, len(code), 4) if int.from_bytes(code[w:w + 4], "little") == 0x8C111000]
        self.t.assertEqual(len(stack), 2, "one worker stack literal in each")
        for at in stack:
            code[at:at + 4] = WORKER_STACK.to_bytes(4, "little")
        for value, (to, count) in moved.items():
            found = [w for w in range(0, len(code), 4) if int.from_bytes(code[w:w + 4], "little") == value]
            self.t.assertEqual(len(found), count, hex(value))
            for at in found:
                code[at:at + 4] = to.to_bytes(4, "little")
        self.model.store_block(CODE, bytes(code))
        self.hook = CODE
        self.entry = CODE + entry[0] - begin
        self.ret = CODE + sym["kui_native_heap_restart_return"][0] - begin
        self.model.write(RESUME_CELL, self.release + 20)
        exports = sym["kui_native_heap_restart_exports"][0]
        self.t.assertEqual(exports - sym["kui_vmu_native_trace_exports"][0], 68)
        descriptor = self.elf_bytes(data, sections, exports, 16)
        words = [int.from_bytes(descriptor[i:i + 4], "little") for i in range(0, 16, 4)]
        self.t.assertEqual(words, [MAGIC, 1, entry[0], sym["kui_native_heap_restart_block"][0]])
        for i, value in enumerate((MAGIC, 1, self.entry, BLOCK)):
            self.model.write(TRACE_TABLE + 68 + 4 * i, value)
        # The stage's patches: the initializer's entry and the release's.
        self.window = (ctypes.c_uint16 * 6)(*[self.model.read(self.init + 2 * i, 2) for i in range(6)])
        for address, target in ((self.init, BP_LOW), (self.release, self.hook)):
            patch = (ctypes.c_uint16 * 6)()
            self.t.assertTrue(self.lib.harness_patch((address & 0x1FFFFFFF) | 0x80000000, target, patch))
            for i in range(6):
                self.model.write(address + 2 * i, patch[i], 2)
        self.model.breaks.update({BP_CHECK: self._check, BP_STEP: self._step,
                                  BP_LOW: self._low})
        self.model.writes.clear()

    @staticmethod
    def elf_bytes(data, sections, address, count):
        for s in sections:
            if s[1] == 1 and s[3] <= address and address + count <= s[3] + s[5]:
                at = s[4] + address - s[3]
                return data[at:at + count]
        raise AssertionError(f"no section holds {address:#x}")

    def exports(self):
        e = (U32 * 20)()
        e[7], e[8], e[19] = BLOCK - 0x100, BLOCK + 0x100, TRACE_TABLE
        return e

    def _stage(self, mutate_ram=None, arena=0, exports=None, sha=None, record=None):
        """The stage's bind and install over a copy of the model's RAM."""
        ram = self.lib.harness_ram()
        ctypes.memmove(ram, bytes(self.model.memory), len(self.model.memory))
        if mutate_ram:
            mutate_ram(lambda a, v, n=4: ctypes.memmove(
                ctypes.addressof(ram.contents) + (a & 0x1FFFFFFF) - 0x0C000000, v.to_bytes(n, "little"), n))
        before = ctypes.string_at(ram, len(self.model.memory))
        selected = U32()
        result = self.lib.harness_stage(len(self.image), sha or self.sha, record or self.record, arena,
                                        self.window, exports or self.exports(), WORKER_DEST,
                                        WORKER_BYTES, ctypes.byref(selected))
        after = ctypes.string_at(ram, len(self.model.memory))
        if result or mutate_ram or sha or record or arena or exports:
            return result, selected.value, before, after
        changed = [i for i in range(0, len(after), 4) if after[i:i + 4] != before[i:i + 4]]
        slot, block = (self.row[2] & 0x1FFFFFFF) - 0x0C000000, (BLOCK & 0x1FFFFFFF) - 0x0C000000
        self.t.assertEqual(changed, [slot] + [block + 4 * i for i in range(7)])
        words = [int.from_bytes(after[block + 4 * i:block + 4 * i + 4], "little") for i in range(9)]
        self.t.assertEqual(words, [self.row[2], self.pr, self.begin_cell, self.copy_cell, self.init + 12,
                                   self.allocate, self.release, 0, 0])
        self.t.assertEqual(int.from_bytes(after[slot:slot + 4], "little"), self.entry)
        self.model.write(self.row[2], self.entry)
        for i, w in enumerate(words):
            self.model.write(BLOCK + 4 * i, w)
        return 0, selected.value, before, after

    def _arm(self, armed=1, error=0, stack_ok=1):
        self.identity = (U32 * 16)()
        block = self.lib.harness_block().contents
        for i in range(9):
            block[i] = self.model.read(BLOCK + 4 * i)
        self.t.assertEqual(self.lib.harness_setup(self.read_cb, self.lease, self.identity, self.ret,
                                                  self.row[2], self.entry, armed, error, stack_ok), 36)
        self.snapshot = self.state()
        self.model.writes.clear()

    def state(self):
        words = (self.begin_cell, self.copy_cell, self.bytes_cell, self.dispatch_cell, self.sentinel,
                 self.sentinel + 4, self.cursor_cell, self.header, self.header + 4, self.upper,
                 self.upper + 4, self.row[2])
        return {a: self.model.read(a) for a in words}

    # Breakpoints: the C the hooks call, on the model's memory.
    def _check(self, m):
        frame = m.r[4]
        out = (U32 * 4)()
        code = self.lib.harness_release_check(m.read(frame + 56), m.read(frame + 12), out)
        if code:
            raise Stop(code, *out[:3])
        self.releases.append(out[3])
        return 0

    def _step(self, m):
        step, a, b, c = m.r[4], m.r[5], m.r[6], m.r[7]
        self.t.assertEqual(m.r[15], WORKER_STACK)
        if step in self.mutate:
            a = self.mutate[step](self, a)
        out = (U32 * 4)()
        code = self.lib.harness_step(step, a, b, c, out)
        block = self.lib.harness_block().contents
        for i in (7, 8):
            m.write(BLOCK + 4 * i, block[i])
        if code:
            raise Stop(code, *out[:3])
        self.steps.append(step)
        return out[3]

    def _low(self, m):
        raise AssertionError("the initializer's own entry was reached")

    # The game's side.
    def alloc(self, size):
        return self._call(self.allocate, size)

    def free(self, address):
        self._call(self.release, address)

    def level_change(self, sp=GAME_SP, cell_value=None):
        """The game's own function that starts the pool again."""
        m = self.model
        start = self.pr - 0x28
        self.t.assertEqual(m.read(start + 2, 2), 0x2FE6)
        self.t.assertEqual(m.read(start + 4, 2), 0x4F22)
        self.t.assertEqual(m.read(start + 10, 2) & 0xFF00, 0xD100)
        cell = m.read(literal(start + 10, m.read(start + 10, 2)))
        m.write(cell, cell_value if cell_value is not None else self.begin - 32)
        m.r[15], m.pr = sp, HALT
        seen = {}

        def at_call(model):
            seen["regs"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)

        def at_return(model):
            seen["back"] = (model.r[8:15], model.sr, model.gbr, model.mach, model.macl)
        m.watches = {self.pr - 4: at_call, self.pr: at_return}
        self.steps, self.releases = [], []
        first = len(m.writes)
        saved = m.r[8:15]
        try:
            m.go(start, HALT)
        finally:
            m.watches = {}
        self.t.assertEqual(seen["back"], seen["regs"])
        self.t.assertEqual(m.r[15], sp)
        self.t.assertEqual(m.r[8:14], saved[:6])
        self.t.assertEqual(self.steps, [2, 4, 5, 6, 8])
        self.t.assertEqual(self.releases, [1, 2])        # the exception, then the placeholder
        return m.writes[first:]


class HeapRestartTests(unittest.TestCase):
    def programs(self):
        missing = [n for n, v in (("KUI_UT_PAL_STARTUP", PAL), ("KUI_UT_US_STARTUP", US),
                                  ("KUI_HEAP_RESTART_BUILD", BUILD)) if not v]
        if missing:
            self.skipTest("Not run: supply " + ", ".join(missing))
        return (("PAL", PAL), ("US", US))

    def test_rows_match_kui(self):
        """The reader's rows are K-UI's reviewed rows for the same images."""
        lib = harness()
        rows, shas = (U32 * 5 * 2)(), (ctypes.c_uint8 * 32 * 2)()
        kui, kui_sha = (U32 * 6 * 32)(), (ctypes.c_uint8 * 32 * 32)()
        self.assertEqual(lib.harness_rows(rows, shas), 2)
        n = lib.harness_kui_rows(kui, kui_sha)
        for row, sha in zip(rows, shas):
            match = [list(kui[i]) for i in range(n) if bytes(kui_sha[i]) == bytes(sha)]
            self.assertEqual(len(match), 1)
            size, slot, data, again, again_data, value = match[0]
            self.assertEqual((row[0], row[1], row[2], row[3]), (size, slot, again, again_data))
            self.assertEqual(value, 0x0CFDD000)

    def test_level_changes(self):
        """Five level patterns, each followed by the game's second start."""
        for name, path in self.programs():
            for mask in (0, 15):
                with self.subTest(program=name, imask=mask):
                    self.levels(path, mask)

    def levels(self, path, mask):
        g = Game(self, path, mask)
        m = g.model
        patterns = (
            lambda: [],
            lambda: [g.alloc(0x100 * (i + 1)) for i in range(8)],
            lambda: [g.free(p) for p in [g.alloc(0x2000 + 0x40 * i) for i in range(12)]],
            lambda: [g.free(p) for p in [g.alloc(0x800 * (i % 5 + 1)) for i in range(40)][::2]],
            lambda: self.fill(g),
        )
        payload = m.block(g.payload, g.upper - g.payload)
        for count, pattern in enumerate(patterns, 1):
            first = len(m.writes)
            g.releases = []
            pattern()
            self.assertTrue(all(r == 2 for r in g.releases))
            writes = m.writes[first:] + g.level_change()
            touched = [w for w in writes if w[1] & 0x1FFFFFFF < g.upper & 0x1FFFFFFF and
                       (w[1] + w[3]) & 0x1FFFFFFF > g.payload & 0x1FFFFFFF]
            self.assertEqual(touched, [], "nothing writes the worker's bytes")
            self.assertEqual(g.state(), g.snapshot)
            self.assertEqual(m.block(g.payload, g.upper - g.payload), payload)
            block = g.lib.harness_block().contents
            self.assertEqual((block[7], block[8]), (count, 0))
            self.assertEqual(m.sr & 0xF0, mask << 4)

    @staticmethod
    def fill(g):
        held = []
        while True:
            p = g.alloc(0x40000)
            if not p:
                break
            held.append(p)
        assert len(held) > 40
        for p in held[1::2]:
            g.free(p)

    def expect(self, g, code, at, run=None):
        with self.assertRaises(Stop) as stop:
            (run or g.level_change)()
        self.assertEqual((stop.exception.code, stop.exception.at), (code, at), str(stop.exception))

    def test_mutations(self):
        for name, path in self.programs():
            with self.subTest(program=name):
                self.mutations(path)

    def mutations(self, path):
        def fresh(**arm):
            g = Game(self, path)
            if arm:
                g._arm(**arm)
            return g
        g = fresh()
        # The call (step 2): 0x31.
        self.expect(g, 0x31, 4, lambda: g.level_change(cell_value=g.begin))          # R4
        g = fresh()
        self.expect(g, 0x31, 5, lambda: g.level_change(cell_value=(g.begin - 32) & 0x1FFFFFFF))  # R5
        g = fresh()
        self.expect(g, 0x31, 15, lambda: g.level_change(sp=BAD_SP))                    # SP
        g = fresh()

        def other_caller():                                    # PR: not the row's call
            m = g.model
            m.r[4], m.r[5], m.r[15], m.pr = g.begin, g.heap_bytes, GAME_SP, HALT
            m.go(g.entry, HALT)
        with self.assertRaises(Stop) as stop:
            other_caller()
        self.assertEqual(stop.exception.code, 0x31)
        self.assertEqual(stop.exception.value, HALT & 0x1FFFFFFF)
        for arm, at in (({"armed": 0}, 0x10), ({"error": 1}, 0x10), ({"stack_ok": 0}, 0x13)):
            g = fresh(**arm)
            self.expect(g, 0x31, at)
        g = fresh()
        g.model.write(g.row[2], g.entry | 0x20000000)          # the slot, another alias
        self.expect(g, 0x31, 0x11)
        g = fresh()
        g.model.write(g.header + 4, g.units + 1)              # the lease's header
        self.expect(g, 0x31, 0x12)
        g = fresh()
        g.model.write(g.dispatch_table, g.release)             # the dispatch table
        self.expect(g, 0x31, 0x12)
        g = fresh()
        g.model.write(g.dispatch_cell, g.dispatch_table + 8)   # the dispatch cell
        self.expect(g, 0x31, 0x12)
        g = fresh()                                            # a free block inside the lease
        inside, first = g.payload + 0x1000, g.model.read(g.sentinel)
        g.model.write(inside, first)
        g.model.write(inside + 4, 1)
        g.model.write(g.sentinel, inside)
        self.expect(g, 0x31, 0x12)
        # The exception (step 3a): 0x32, changed after the call was admitted.
        # (The initializer itself writes the cells, the dispatch cell and the
        # pool's header, so a change to those before its release is undone.)
        for what, change, at in (
                ("armed", lambda g: g.lib.harness_block().contents.__setitem__(8, g.payload + 32), lambda g: 0x10),
                ("table", lambda g: g.model.write(g.dispatch_table, g.release), lambda g: g.dispatch_table)):
            g = fresh()
            original = g._step

            def step(m, g=g, change=change, original=original):
                number = m.r[4]
                result = original(m)
                if number == 2:
                    change(g)
                return result
            g.model.breaks[BP_STEP] = step
            with self.assertRaises(Stop) as stop:
                g.level_change()
            self.assertEqual((stop.exception.code, stop.exception.at), (0x32, at(g)), what)
        lib = harness()
        for r4, pr, at in ((0, None, 4), (None, 0x8C010000, 0x14)):
            g = fresh()
            lib.harness_block().contents[8] = g.payload
            out = (U32 * 4)()
            code = lib.harness_release(g.payload if r4 is None else r4, g.ret if pr is None else pr, out)
            self.assertEqual((code, out[0]), (0x32, at))
        # The put-back (steps 4-8): 0x33-0x36.
        for step, change, code in (
                (4, lambda g, a: (g.model.write(g.cursor_cell, g.upper), a)[1], 0x33),
                (5, lambda g, a: a + 32, 0x34),
                (5, lambda g, a: (g.model.write(g.upper + 4, 1), a)[1], 0x34),
                (6, lambda g, a: a + 32, 0x35),
                (6, lambda g, a: (g.model.write(g.cursor_cell, g.upper), a)[1], 0x35),
                (8, lambda g, a: (g.model.write(g.upper + 4, g.remaining - 1), a)[1], 0x36),
                (8, lambda g, a: (g.model.write(g.header + 4, g.units + 1), a)[1], 0x36)):
            g = fresh()
            g.mutate = {step: change}
            with self.assertRaises(Stop) as stop:
                g.level_change()
            self.assertEqual(stop.exception.code, code, (step, code))

    def test_stage(self):
        """The stage's checks (0x57), descriptor (0x58) and read-back (0x59);
        any other image selects no row and changes nothing."""
        for name, path in self.programs():
            with self.subTest(program=name):
                self.stage(path)

    def stage(self, path):
        g = Game(self, path)
        init, pr, slot, data = g.init, g.pr, g.row[2], g.row[3]
        g.model.write(slot, init)                               # as before install
        cases = [
            lambda w: w(slot, init + 2),
            lambda w: w(data, 0x0CFDD001),
            lambda w: w(pr - 10, (g.model.read(pr - 10, 2) & 0xFF00) | ((g.model.read(pr - 10, 2) + 1) & 255), 2),
            lambda w: w(pr - 10, 0xD200 | (g.model.read(pr - 10, 2) & 255), 2),
            lambda w: w(pr - 8, 0x75E1, 2),
            lambda w: w(pr - 6, 0x3549, 2),
            lambda w: w(pr - 4, 0x420B, 2),
            lambda w: w(pr - 2, 0x7421, 2),
            lambda w: w(literal(init + 6, g.window[3]), g.begin_cell),
            lambda w: w(literal(init + 8, g.window[4]), g.copy_cell),
        ]
        for i, mutate in enumerate(cases):
            result, selected, before, after = g._stage(mutate_ram=mutate)
            self.assertEqual(result, 0x900 | 0x57, i)
        for i in range(6):
            window = (ctypes.c_uint16 * 6)(*g.window)
            window[i] ^= 0x0100 if i in (3, 4) else 1
            saved, g.window = g.window, window
            result, _, _, _ = g._stage(mutate_ram=lambda w: None)
            g.window = saved
            self.assertEqual(result, 0x957, ("window", i))
        record = (U32 * 18)(*g.record)
        record[7] = g.startup_slot + 4
        self.assertEqual(g._stage(record=record)[0], 0x957)
        self.assertEqual(g._stage(arena=1)[0], 0x957)
        for index, value in ((0, MAGIC ^ 1), (1, 2), (2, CODE - 0x2000), (2, g.entry | 1), (3, BLOCK + 0x200),
                             (3, BLOCK + 2)):
            result, _, _, _ = g._stage(mutate_ram=lambda w: w(TRACE_TABLE + 68 + 4 * index, value))
            self.assertEqual(result, 0x958, (index, value))
        e = g.exports()
        e[19] = TRACE_TABLE + 2
        self.assertEqual(g._stage(exports=e)[0], 0x958)
        lib = harness()
        lib.harness_drop_publish(1)
        try:
            self.assertEqual(g._stage(mutate_ram=lambda w: None)[0], 0x959)
        finally:
            lib.harness_drop_publish(0)
        sha = bytearray(g.sha)
        sha[0] ^= 1
        result, selected, before, after = g._stage(sha=bytes(sha))
        self.assertEqual((result, selected), (0, 0))
        self.assertEqual(before, after)


if __name__ == "__main__":
    unittest.main()
