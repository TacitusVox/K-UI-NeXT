#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix S, the controller driver's restart (docs/cdda-d1-spec-s-h1.md 2.8).

Speed Devils shuts its controller driver down and starts it again at a mode
change. A capture the CD music reader took at the last start before the
shutdown never gets its completion; with TOY_DRIVER_RESTART the next start
retires it (DRIVER RESTARTS) instead of stopping with code 1.

The linked model runs, in one SH model of main RAM shared with the
production worker C compiled for the host (tests/native_driver_restart):
  - the game's own code from the supplied original: the restart (8C0F79D8)
    with its registration (8C0F78C4) and the driver's init; the per-frame
    server (the 0x900 handler, 8C0F76F8, and 8C0F7A80) with the driver's
    start; the DMA-end handlers (8C0F773A, 8C0F7858) with the completion
    path, gate, consumer and ready routine; the shutdown (8C0F7EC4) with
    the driver's exit; and the operating system's handler registration
    (8C0E1150), removal (8C0E1458) and dispatchers (8C0E1322 for the frame
    timer's list, 8C0E1392 for ISTNRM and IML4NRM);
  - the production C at the submit hook (8C109118) and the completion hook
    (the slot at 8C0F7E10), with the frame from the SH registers, and the
    hook's replay of the six instructions it displaces. The reader's config
    is K-UI's discovery and layout proof of the program (round D-1's rules);
    its heap lease and exits stay the persistent fixture's;
  - stand-ins for what is not the game's code: the exception entry that
    calls a dispatcher (a sequence calls the dispatcher when it takes a frame
    or an end), the frame timer's start and stop (8C0F41DA), the driver's
    log call (8C109374), and the hardware: ISTNRM, IML4NRM, the Maple
    registers and DMA (it ends after a set number of steps, writes a
    controller's replies on port A and none on B to D, and latches ISTNRM
    bit 12), the Holly revision word, the scan-line and timing words the
    server reads, and the clock (TCNT0) the exit's timeout reads.

"Game IMASK" is the mask of the code that makes the mode change. At 0 a
latched end is taken as the restart restores it, before the next start; at
15 it waits until after the next start.

The host model (tests/test_native_driver_restart_host.c) runs with and
without the switch; this test runs both and compares their ordinary cycles.
Speed Devils E and J are compared with US instruction by instruction.

No game bytes are stored here. Supply the programs and the build:

  KUI_SD_US_STARTUP=/path/US/1ST_READ.BIN KUI_SD_E_STARTUP=... KUI_SD_J_STARTUP=... \\
  KUI_DRIVER_RESTART_BUILD=build/<dir> python3 tests/test_native_driver_restart.py

make -f Makefile.vmu-native-toy-suite native-driver-restart-host-tests builds
the directory (host-on, host-off, link-on.so, link-off.so) and runs this.
Without a program or the build, the tests that need them are skipped and say
so.
"""
import ctypes
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from sh4_delay_slots import validate_delay_slot  # noqa: E402

US = os.environ.get("KUI_SD_US_STARTUP")
EU = os.environ.get("KUI_SD_E_STARTUP")
JP = os.environ.get("KUI_SD_J_STARTUP")
BUILD = os.environ.get("KUI_DRIVER_RESTART_BUILD")
SHA = {"US": "622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd"}

MASK = 0xFFFFFFFF
LOAD = 0x8C010000
HALT = 0xDEADBEE0
GAME_SP = 0x8CF80000
# Speed Devils US (T17702N): the driver's callers, the operating system's
# entry points and the game's own state words (docs/cdda-d1-stops-study.md).
RESTART, REGISTER, FRAME_HANDLER, SHUTDOWN = 0x8C0F79D8, 0x8C0F78C4, 0x8C0F76F8, 0x8C0F7EC4
DRIVER_LOG = 0x8C109374
# The operating system's dispatchers: the frame timer's (code 0x900 list)
# and the one for INTEVT 0x360, which reads ISTNRM and IML4NRM and walks the
# 0xA00 + 32k lists. 8C0F41DA starts or stops the frame timer.
IRQ_DISPATCH, FRAME_TIMER = 0x8C0E1392, 0x8C0F41DA
VBR = 0x8C00F400
U32 = ctypes.c_uint32

MAPLE = {0x04: 0, 0x10: 1, 0x14: 2, 0x18: 3, 0x80: 4, 0x8C: 5}
ISTNRM, ISTERR = 0x005F6900, 0x005F6908
PVR = (0x005F8040, 0x005F80C4, 0x005F80DC, 0x005F80E8, 0x005F810C)
CONTROLLER = 0x01000000


def signed(value, bits):
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


class Stop(Exception):
    def __init__(self, code, state):
        super().__init__(f"reader stop {code:#x}: result {state['result']:#x}")
        self.code, self.state = code, state


class Model:
    """An SH-4 integer model of the game's code. Main RAM and the six Maple
    registers the reader reads are the harness's own arrays; ISTNRM,
    IML4NRM and the DMA are modelled here. An instruction outside the
    integer set, an access outside RAM and the modelled registers, or any
    touch of the fixture's kept words stops the run."""

    def __init__(self, lib, image, config, end_steps):
        self.lib = lib
        self.ram = (ctypes.c_uint8 * 0x1000000).from_address(ctypes.addressof(lib.harness_memory().contents))
        self.mem = memoryview(self.ram).cast("B")
        self.mmio = lib.harness_mmio().contents
        self.kept = []
        begin, end = U32(), U32()
        i = 0
        while lib.harness_kept(i, ctypes.byref(begin), ctypes.byref(end)):
            self.kept.append((begin.value, end.value))
            i += 1
        (self.submit, self.resume, self.slot, self.call_site, self.consumer, self.manager_cell,
         self.manager_initial, self.lock_cell, self.tx_base, self.rx_base, self.family,
         self.submit_hook, self.complete_hook, self.gate, self.ready, self.initializer) = config
        self.image = image
        self.r = [0] * 16
        self.sr, self.pr, self.gbr, self.mach, self.macl = 0x600000F0, 0, 0, 0, 0
        self.pc = 0
        # 005F689C is the system bus revision the driver's init reads (a
        # later Holly, above 1); the interrupt status and mask words follow.
        self.holly = {0x005F689C: 0x0B, 0x005F6900: 0, 0x005F6904: 0, 0x005F6908: 0}
        for base in (0x005F6910, 0x005F6920, 0x005F6930):
            for k in (0, 4, 8):
                self.holly[base + k] = 0
        self.maple_other, self.pvr = {}, {}
        self.vbr = VBR
        self.frame_timer = None      # the callback 8C0F41DA was given
        self.end_steps, self.dma_left, self.dma_source = end_steps, None, None
        self.steps = 0
        self.controller = True       # a controller on port A
        self.calls = {"submit": 0, "complete": 0, "consumer": 0}
        # The completion path's return from the gate: its result is logged.
        self.gate_return = self.call_site - 0x18
        assert self.read(self.gate_return - 4, 2) & 0xF0FF == 0x400B
        self.gates = []

    # Memory --------------------------------------------------------------
    def _phys(self, address, count):
        if address >= 0xE0000000:
            raise AssertionError(f"P4 access {address:#x} at {self.pc:#x}")
        p = address & 0x1FFFFFFF
        return p

    def _check_kept(self, p, count):
        for begin, end in self.kept:
            if p < end and begin < p + count:
                raise AssertionError(f"game touched kept fixture words at {p:#x} (pc {self.pc:#x})")

    def read(self, address, count=4):
        if address == 0xFFD8000C and count == 4:
            # TCNT0, the operating system's clock the exit's timeout reads:
            # it counts down by one each model step.
            return (MASK - self.steps) & MASK
        p = self._phys(address & MASK, count)
        if address & (count - 1):
            raise AssertionError(f"unaligned read {address:#x} at {self.pc:#x}")
        if 0x0C000000 <= p < 0x0D000000:
            self._check_kept(p, count)
            at = p - 0x0C000000
            return int.from_bytes(self.mem[at:at + count], "little")
        if 0x005F6C00 <= p < 0x005F6D00 and count == 4:
            off = p - 0x005F6C00
            if off in MAPLE:
                return self.mmio[MAPLE[off]]
            return self.maple_other.get(off, 0)
        if p in self.holly and count == 4:
            return self.holly[p]
        if p in PVR and count == 4:
            # The server's timing reads the scan line (SPG_STATUS); the gun
            # and border words it touches only when the game asks for them.
            return (self.steps >> 4) & 0x3FF if p == 0x005F810C else self.pvr.get(p, 0)
        raise AssertionError(f"read {address:#x}/{count} outside the model at {self.pc:#x}")

    def write(self, address, value, count=4):
        value &= (1 << (8 * count)) - 1
        p = self._phys(address & MASK, count)
        if address & (count - 1):
            raise AssertionError(f"unaligned write {address:#x} at {self.pc:#x}")
        if 0x0C000000 <= p < 0x0D000000:
            self._check_kept(p, count)
            at = p - 0x0C000000
            self.mem[at:at + count] = value.to_bytes(count, "little")
            return
        if 0x005F6C00 <= p < 0x005F6D00 and count == 4:
            off = p - 0x005F6C00
            if off in MAPLE:
                self.mmio[MAPLE[off]] = value
                if off == 0x18 and value & 1:
                    self._dma_start()
            else:
                self.maple_other[off] = value
            return
        if p in self.holly and count == 4:
            if p == 0x005F689C:
                raise AssertionError(f"revision write at {self.pc:#x}")
            if p in (ISTNRM, ISTERR):
                self.holly[p] &= ~value & MASK          # write one to clear
            else:
                self.holly[p] = value
            return
        if p in PVR and count == 4 and p != 0x005F810C:
            self.pvr[p] = value
            return
        raise AssertionError(f"write {address:#x}/{count} outside the model at {self.pc:#x}")

    # The Maple DMA -------------------------------------------------------
    def _dma_start(self):
        assert self.mmio[2] == 1, "MDST set with MDEN clear"
        assert self.dma_left is None, "a second start while the DMA runs"
        self.dma_source = self.mmio[0]
        self.dma_left = self.end_steps

    def dma_end(self):
        """The transfer ends: each frame's reply is written, MDST clears and
        ISTNRM bit 12 is latched."""
        at = self.dma_source
        for _ in range(32):
            control = self.read(at | 0xA0000000)
            if control == 0x700:
                at += 4
                continue
            words, port = control & 255, (control >> 16) & 3
            rx, header = self.read((at + 4) | 0xA0000000), self.read((at + 8) | 0xA0000000)
            command = header & 255
            # A reply's header: code, then the sender of the command as its
            # recipient, then the device (0x20 on the port, no sub-units).
            me, host = (port << 6) | 0x20, (header >> 16) & 255
            if port == 0 and self.controller and command in (1, 2, 9):
                code, size = (8, 3) if command == 9 else (5, 28 if command == 1 else 48)
                reply = [(size << 24) | (me << 16) | (host << 8) | code, CONTROLLER]
                reply += [0] * (size - 1)
                if command == 9:
                    reply[2] = 0xFFFF0000         # buttons up, sticks centred
                    reply[3] = 0x80808080
            else:
                reply = [0xFFFFFFFF]
            for i, word in enumerate(reply):
                self.write((rx + 4 * i) | 0xA0000000, word)
            at += 12 + 4 * words
            if control & 0x80000000:
                break
        self.mmio[3] = 0
        self.holly[ISTNRM] |= 1 << 12
        self.dma_left = None

    def dma_running(self):
        return self.dma_left is not None

    # Registers ----------------------------------------------------------
    @property
    def t(self):
        return self.sr & 1

    def set_t(self, value):
        self.sr = (self.sr & ~1) | (1 if value else 0)

    def regs(self):
        return (U32 * 21)(*self.r, self.sr, self.pr, self.gbr, self.mach, self.macl)

    # Calls and stand-ins --------------------------------------------------
    def call(self, entry, args=(), sr=None, bound=3_000_000):
        saved = (list(self.r), self.sr, self.pr, self.gbr, self.mach, self.macl, self.pc)
        if sr is not None:
            self.sr = sr
        for i, value in enumerate(args):
            self.r[4 + i] = value & MASK
        self.r[15] = sp = GAME_SP
        callee = self.r[8:15]
        self.pr, self.pc = HALT, entry
        for _ in range(bound):
            if self.pc == HALT:
                assert self.r[15] == sp, f"{entry:#x} did not restore SP"
                assert self.r[8:15] == callee, f"{entry:#x} did not preserve R8-R14"
                result = self.r[0]
                caller_sr = self.sr
                self.r, self.sr, self.pr, self.gbr, self.mach, self.macl, self.pc = saved
                self.r = list(self.r)
                return result, caller_sr
            self.step()
        raise AssertionError(f"{entry:#x} exceeded its bound")

    def stand_in(self, pc):
        if pc == FRAME_TIMER:           # (callback, 0): the frame timer on or off
            self.frame_timer = self.r[4] or None
            return 0
        if pc == DRIVER_LOG:
            return 0
        return None

    def handlers(self, code):
        """The operating system's list for one code: (entry, handler)."""
        out, entry = [], self.read(0x8C3023D4 + 4 * (code >> 4))
        while entry:
            out.append((entry, self.read(entry)))
            entry = self.read(entry + 4)
            assert len(out) < 64
        return out

    def hook(self, pc):
        """The worker's hooks: production C, then what the hook's assembly
        does on return."""
        if pc == self.submit:
            self.calls["submit"] += 1
            code = self.lib.harness_call(0, self.regs())
            if code:
                raise Stop(code, state(self.lib))
            # Replay the six instructions the patch displaced, from the
            # original program (the hook's assembly does the same).
            for i in range(6):
                op = int.from_bytes(self.image[self.submit - LOAD + 2 * i:self.submit - LOAD + 2 * i + 2], "little")
                self.execute(op, self.submit + 2 * i)
            self.pc = self.resume
            return True
        if pc == self.complete_hook:
            self.calls["complete"] += 1
            code = self.lib.harness_call(1, self.regs())
            if code:
                raise Stop(code, state(self.lib))
            self.pc = self.consumer
            return True
        return False

    # The interpreter ------------------------------------------------------
    def step(self):
        pc = self.pc
        for begin, end in self.kept:
            if begin <= (pc & 0x1FFFFFFF) < end:
                raise AssertionError(f"game ran kept fixture code at {pc:#x}")
        if self.hook(pc):
            return
        result = self.stand_in(pc)
        if result is not None:
            for i in range(1, 8):
                self.r[i] = (0xBAD00000 | i)
            self.r[0] = result & MASK
            self.pc = self.pr
            return
        if pc == self.consumer:
            self.calls["consumer"] += 1
        if pc == self.gate_return:
            self.gates.append(signed(self.r[0], 32))
        self.steps += 1
        if self.dma_left is not None:
            self.dma_left -= 1
            if self.dma_left <= 0:
                self.dma_end()
        op = self.read(pc, 2)
        target = self.branch(op, pc)
        if target is None:
            self.execute(op, pc)
            self.pc = (pc + 2) & MASK
        else:
            dest, delay = target
            if delay:
                slot = self.read(pc + 2, 2)
                validate_delay_slot(slot, pc)
                self.execute(slot, pc + 2)
            self.pc = dest & MASK

    def branch(self, op, pc):
        n = (op >> 8) & 15
        top = op >> 12
        if top == 0xA:
            return pc + 4 + 2 * signed(op & 0xFFF, 12), True
        if top == 0xB:
            self.pr = (pc + 4) & MASK
            return pc + 4 + 2 * signed(op & 0xFFF, 12), True
        if op & 0xF0FF == 0x400B:     # jsr
            dest = self.r[n]
            self.pr = (pc + 4) & MASK
            return dest, True
        if op & 0xF0FF == 0x402B:     # jmp
            return self.r[n], True
        if op & 0xF0FF == 0x0003:     # bsrf
            dest = pc + 4 + self.r[n]
            self.pr = (pc + 4) & MASK
            return dest, True
        if op & 0xF0FF == 0x0023:     # braf
            return pc + 4 + self.r[n], True
        if op == 0x000B:
            return self.pr, True
        if op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            taken = bool(self.t) == (op >> 8 in (0x89, 0x8D))
            delay = op >> 8 in (0x8D, 0x8F)
            if taken:
                return pc + 4 + 2 * signed(op & 255, 8), delay
            return (pc + 4, True) if delay else (pc + 2, False)
        if op == 0x002B or op >> 8 == 0xC3:
            raise AssertionError(f"rte/trapa at {pc:#x}")
        return None

    def execute(self, op, pc):
        r = self.r
        n, m = (op >> 8) & 15, (op >> 4) & 15
        top, low = op >> 12, op & 15
        if top == 0x0:
            if low == 2 and m in (0, 1, 2):
                r[n] = (self.sr, self.gbr, self.vbr)[m]
            elif low == 0xA and m in (0, 1, 2):
                r[n] = (self.mach, self.macl, self.pr)[m]
            elif low in (4, 5, 6):
                size = (1, 2, 4)[low - 4]
                self.write(r[0] + r[n], r[m], size)
            elif low == 7:
                self.macl = (r[n] * r[m]) & MASK
            elif op == 0x0008:
                self.set_t(0)
            elif op == 0x0018:
                self.set_t(1)
            elif op == 0x0028:
                self.mach = self.macl = 0
            elif op == 0x0009:
                pass
            elif op == 0x0019:            # div0u
                self.sr &= ~0x301
            elif low == 9 and m == 2:     # movt
                r[n] = self.t
            elif low in (0xC, 0xD, 0xE):
                size = (1, 2, 4)[low - 0xC]
                value = self.read(r[0] + r[m], size)
                r[n] = signed(value, 8 * size) & MASK if size < 4 else value
            elif low == 3 and m in (8, 9, 0xA, 0xB):   # pref, ocbi, ocbp, ocbwb
                pass
            else:
                raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")
        elif top == 0x1:
            self.write(r[n] + 4 * low, r[m])
        elif top == 0x2:
            if low in (0, 1, 2):
                self.write(r[n], r[m], (1, 2, 4)[low])
            elif low in (4, 5, 6):
                size = (1, 2, 4)[low - 4]
                value = r[m]
                r[n] = (r[n] - size) & MASK
                self.write(r[n], value, size)
            elif low == 7:            # div0s
                q, mm = r[n] >> 31, r[m] >> 31
                self.sr = (self.sr & ~0x301) | (q << 8) | (mm << 9) | (q ^ mm)
            elif low == 8:
                self.set_t(not (r[n] & r[m]))
            elif low == 9:
                r[n] &= r[m]
            elif low == 0xA:
                r[n] ^= r[m]
            elif low == 0xB:
                r[n] |= r[m]
            elif low == 0xC:
                x = r[n] ^ r[m]
                self.set_t(any(((x >> s) & 255) == 0 for s in (0, 8, 16, 24)))
            elif low == 0xD:
                r[n] = ((r[m] << 16) | (r[n] >> 16)) & MASK
            elif low == 0xE:
                self.macl = (r[n] & 0xFFFF) * (r[m] & 0xFFFF)
            elif low == 0xF:
                self.macl = (signed(r[n] & 0xFFFF, 16) * signed(r[m] & 0xFFFF, 16)) & MASK
            else:
                raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")
        elif top == 0x3:
            a, b = r[n], r[m]
            if low == 0:
                self.set_t(a == b)
            elif low == 2:
                self.set_t(a >= b)
            elif low == 3:
                self.set_t(signed(a, 32) >= signed(b, 32))
            elif low == 4:
                self.div1(n, m)
            elif low == 5:
                v = a * b
                self.mach, self.macl = (v >> 32) & MASK, v & MASK
            elif low == 6:
                self.set_t(a > b)
            elif low == 7:
                self.set_t(signed(a, 32) > signed(b, 32))
            elif low == 8:
                r[n] = (a - b) & MASK
            elif low == 0xA:
                v = a - b - self.t
                r[n] = v & MASK
                self.set_t(v < 0)
            elif low == 0xB:
                v = signed(a, 32) - signed(b, 32)
                r[n] = v & MASK
                self.set_t(not -(1 << 31) <= v < (1 << 31))
            elif low == 0xC:
                r[n] = (a + b) & MASK
            elif low == 0xD:
                v = (signed(a, 32) * signed(b, 32)) & 0xFFFFFFFFFFFFFFFF
                self.mach, self.macl = v >> 32, v & MASK
            elif low == 0xE:
                v = a + b + self.t
                r[n] = v & MASK
                self.set_t(v >> 32)
            elif low == 0xF:
                v = signed(a, 32) + signed(b, 32)
                r[n] = v & MASK
                self.set_t(not -(1 << 31) <= v < (1 << 31))
            else:
                raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")
        elif top == 0x4:
            self.four(op, pc, n, m, low)
        elif top == 0x5:
            r[n] = self.read(r[m] + 4 * low)
        elif top == 0x6:
            if low in (0, 1, 2):
                size = (1, 2, 4)[low]
                value = self.read(r[m], size)
                r[n] = signed(value, 8 * size) & MASK if size < 4 else value
            elif low == 3:
                r[n] = r[m]
            elif low in (4, 5, 6):
                size = (1, 2, 4)[low - 4]
                value = self.read(r[m], size)
                if n != m:
                    r[m] = (r[m] + size) & MASK
                r[n] = signed(value, 8 * size) & MASK if size < 4 else value
            elif low == 7:
                r[n] = ~r[m] & MASK
            elif low == 8:
                v = r[m]
                r[n] = (v & 0xFFFF0000) | ((v & 255) << 8) | ((v >> 8) & 255)
            elif low == 9:
                v = r[m]
                r[n] = ((v << 16) | (v >> 16)) & MASK
            elif low == 0xA:
                v = -r[m] - self.t
                r[n] = v & MASK
                self.set_t(v < 0)
            elif low == 0xB:
                r[n] = -r[m] & MASK
            elif low == 0xC:
                r[n] = r[m] & 255
            elif low == 0xD:
                r[n] = r[m] & 0xFFFF
            elif low == 0xE:
                r[n] = signed(r[m] & 255, 8) & MASK
            elif low == 0xF:
                r[n] = signed(r[m] & 0xFFFF, 16) & MASK
        elif top == 0x7:
            r[n] = (r[n] + signed(op & 255, 8)) & MASK
        elif top == 0x8:
            sub, disp = n, op & 15
            if sub == 0:
                self.write(r[m] + disp, r[0], 1)
            elif sub == 1:
                self.write(r[m] + 2 * disp, r[0], 2)
            elif sub == 4:
                r[0] = signed(self.read(r[m] + disp, 1), 8) & MASK
            elif sub == 5:
                r[0] = signed(self.read(r[m] + 2 * disp, 2), 16) & MASK
            elif sub == 8:
                self.set_t(r[0] == signed(op & 255, 8) & MASK)
            else:
                raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")
        elif top == 0x9:
            r[n] = signed(self.read(pc + 4 + 2 * (op & 255), 2), 16) & MASK
        elif top == 0xC:
            self.c_group(op, pc, n)
        elif top == 0xD:
            r[n] = self.read(((pc + 4) & ~3) + 4 * (op & 255))
        elif top == 0xE:
            r[n] = signed(op & 255, 8) & MASK
        else:
            raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")

    def four(self, op, pc, n, m, low):
        r = self.r
        kind = op & 0xFF
        if low == 0xC or low == 0xD:      # shad, shld
            s = r[m]
            if not s & 0x80000000:
                r[n] = (r[n] << (s & 31)) & MASK
            elif not s & 31:
                r[n] = (MASK if r[n] >> 31 else 0) if low == 0xC else 0
            else:
                count = ((~s) & 31) + 1
                r[n] = (signed(r[n], 32) >> count) & MASK if low == 0xC else r[n] >> count
            return
        if kind == 0x00 or kind == 0x20:  # shll, shal
            self.set_t(r[n] >> 31)
            r[n] = (r[n] << 1) & MASK
        elif kind == 0x01:
            self.set_t(r[n] & 1)
            r[n] >>= 1
        elif kind == 0x21:
            self.set_t(r[n] & 1)
            r[n] = (signed(r[n], 32) >> 1) & MASK
        elif kind == 0x04:
            self.set_t(r[n] >> 31)
            r[n] = ((r[n] << 1) | (r[n] >> 31)) & MASK
        elif kind == 0x05:
            self.set_t(r[n] & 1)
            r[n] = (r[n] >> 1) | ((r[n] & 1) << 31)
        elif kind == 0x24:
            t = self.t
            self.set_t(r[n] >> 31)
            r[n] = ((r[n] << 1) | t) & MASK
        elif kind == 0x25:
            t = self.t
            self.set_t(r[n] & 1)
            r[n] = (r[n] >> 1) | (t << 31)
        elif kind in (0x08, 0x18, 0x28):
            r[n] = (r[n] << {0x08: 2, 0x18: 8, 0x28: 16}[kind]) & MASK
        elif kind in (0x09, 0x19, 0x29):
            r[n] >>= {0x09: 2, 0x19: 8, 0x29: 16}[kind]
        elif kind == 0x10:
            r[n] = (r[n] - 1) & MASK
            self.set_t(r[n] == 0)
        elif kind == 0x11:
            self.set_t(not r[n] >> 31)
        elif kind == 0x15:
            self.set_t(signed(r[n], 32) > 0)
        elif kind in (0x02, 0x12, 0x22, 0x03, 0x13, 0x23):   # sts.l / stc.l to @-Rn
            value = {0x02: self.mach, 0x12: self.macl, 0x22: self.pr,
                     0x03: self.sr, 0x13: self.gbr, 0x23: self.vbr}[kind]
            r[n] = (r[n] - 4) & MASK
            self.write(r[n], value)
        elif kind in (0x06, 0x16, 0x26, 0x07, 0x17, 0x27):   # lds.l / ldc.l from @Rn+
            value = self.read(r[n])
            r[n] = (r[n] + 4) & MASK
            self.set_special(kind, value)
        elif kind in (0x0A, 0x1A, 0x2A, 0x0E, 0x1E, 0x2E):
            self.set_special(kind, r[n])
        elif kind == 0x1B:                # tas.b
            value = self.read(r[n], 1)
            self.set_t(value == 0)
            self.write(r[n], value | 0x80, 1)
        else:
            raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")

    def set_special(self, kind, value):
        target = kind & 0xF0
        if kind & 15 in (6, 0xA):
            if target == 0:
                self.mach = value
            elif target == 0x10:
                self.macl = value
            else:
                self.pr = value
        else:
            if target == 0:
                self.sr = value & 0x700083F3
            elif target == 0x10:
                self.gbr = value
            else:
                self.vbr = value

    def c_group(self, op, pc, n):
        r = self.r
        imm = op & 255
        if n in (0, 1, 2):
            size = (1, 2, 4)[n]
            self.write(self.gbr + imm * size, r[0], size)
        elif n in (4, 5, 6):
            size = (1, 2, 4)[n - 4]
            value = self.read(self.gbr + imm * size, size)
            r[0] = signed(value, 8 * size) & MASK if size < 4 else value
        elif n == 7:
            r[0] = ((pc + 4) & ~3) + 4 * imm
        elif n == 8:
            self.set_t(not (r[0] & imm))
        elif n == 9:
            r[0] &= imm
        elif n == 0xA:
            r[0] ^= imm
        elif n == 0xB:
            r[0] |= imm
        elif n in (0xC, 0xD, 0xE, 0xF):
            at = self.gbr + r[0]
            value = self.read(at, 1)
            if n == 0xC:
                self.set_t(not (value & imm))
            else:
                self.write(at, {0xD: value & imm, 0xE: value ^ imm, 0xF: value | imm}[n], 1)
        else:
            raise AssertionError(f"unmodelled {op:04x} at {pc:#x}")

    def div1(self, n, m):
        r = self.r
        old_q, mm = (self.sr >> 8) & 1, (self.sr >> 9) & 1
        q = r[n] >> 31
        value = ((r[n] << 1) | self.t) & MASK
        if old_q == mm:
            result = value - r[m]
            carry = result < 0
        else:
            result = value + r[m]
            carry = result > MASK
        r[n] = result & MASK
        q = q ^ mm ^ int(carry) if old_q == mm else q ^ mm ^ int(carry)
        # The manual's table reduces to Q = Q0 xor M xor carry-or-borrow.
        self.sr = (self.sr & ~0x100) | (q << 8)
        self.set_t(q == mm)


def state(lib):
    out = (U32 * 12)()
    lib.harness_state(out)
    keys = ("submitted", "completed", "pending", "pair", "error", "result", "at", "value",
            "expect", "prepared", "restarts", "switch")
    return dict(zip(keys, out))


def harness(build, switch):
    path = Path(build) / {False: "link-off.so", True: "link-on.so", "shut": "link-shut.so"}[switch]
    lib = ctypes.CDLL(str(path))
    lib.harness_memory.restype = ctypes.POINTER(ctypes.c_uint8)
    lib.harness_mmio.restype = ctypes.POINTER(U32 * 6)
    lib.harness_call.restype = ctypes.c_uint
    lib.harness_layout_rule.restype = U32
    lib.harness_discover.restype = ctypes.c_int
    return lib


class Game:
    """Speed Devils US's driver in the model, with the reader armed on it."""

    def __init__(self, build, path, switch, end_steps=5000):
        self.lib = harness(build, switch)
        self.image = Path(path).read_bytes()
        out = (U32 * 16)()
        code = self.lib.harness_setup(self.image, len(self.image), out)
        if code:
            raise AssertionError(f"harness setup refused: {code}")
        self.m = Model(self.lib, self.image, list(out), end_steps)
        self.rule = self.lib.harness_layout_rule()

    def restart(self, imask=0):
        """The game's restart: registration, the driver's init, the server on
        (8C0F79D8 with the buffers K-UI's layout proof reads)."""
        m = self.m
        rx, tx = m.rx_base & 0x1FFFFFFF | 0x80000000, m.tx_base & 0x1FFFFFFF | 0x80000000
        result, sr = m.call(RESTART, (rx, tx), sr=0x60000000 | (imask << 4))
        assert (sr >> 4) & 15 == imask, "the restart did not restore the caller's IMASK"
        return result

    def shutdown(self, imask=0):
        result, sr = self.m.call(SHUTDOWN, (), sr=0x60000000 | (imask << 4))
        assert (sr >> 4) & 15 == imask
        return result

    def frame(self):
        """One tick of the frame timer: the operating system's dispatcher for
        the 0x900 list, which runs the server (8C0F76F8, 8C0F7A80)."""
        m = self.m
        if m.frame_timer is None:
            return False
        m.call(m.frame_timer, (), sr=0x600000F0)
        return True

    def take_end(self):
        """The level-4 interrupt: the operating system's dispatcher reads
        ISTNRM and IML4NRM and runs the 0xA00 list (8C0F773A, 8C0F7858)."""
        m = self.m
        if not (m.holly[ISTNRM] & m.holly[0x005F6920] & 0x1000):
            return False
        m.call(IRQ_DISPATCH, (0x360,), sr=0x600000F0)
        return True

    def run_dma(self):
        """Let the transfer end (the set number of steps passes)."""
        if self.m.dma_running():
            self.m.dma_end()

    def ordinary(self):
        """A frame whose transfer ends and whose end is taken."""
        self.frame()
        self.run_dma()
        self.take_end()

    def word(self, address):
        return self.m.read(address)

    def state(self):
        return state(self.lib)


def need(test, *names):
    missing = [n for n in names if not os.environ.get(n)]
    if missing:
        test.skipTest("not supplied: " + ", ".join(missing))


def digest(game):
    """The game's driver area and the reader's counters, for the comparison
    of the two builds."""
    m = game.m
    manager = m.manager_initial & 0x1FFFFFFF
    area = bytes(m.mem[manager - 0x0C000000:manager - 0x0C000000 + 0x1100])
    return hashlib.sha256(area).hexdigest()[:16], game.lib.harness_bus_reads(), dict(m.calls), \
        {k: v for k, v in game.state().items() if k not in ("restarts", "switch")}


class Linked(unittest.TestCase):
    """Speed Devils US's driver with the production reader (2.8, linked)."""

    def setUp(self):
        need(self, "KUI_SD_US_STARTUP", "KUI_DRIVER_RESTART_BUILD")
        data = Path(US).read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(), SHA["US"], "not Speed Devils US (T17702N)")

    def game(self, switch):
        g = Game(BUILD, US, switch)
        self.assertEqual(g.m.family, 2)
        self.assertEqual((g.m.submit, g.m.call_site, g.m.slot, g.m.consumer),
                         (0x8C109118, 0x8C0F7D62, 0x8C0F7E10, 0x8C10922E))
        self.assertEqual(g.restart(), 0)
        return g

    def test_1_ordinary_frames(self):
        """(1) Ordinary frames: no retire, count 0, and the same calls, reads
        and state with and without the switch."""
        seen = []
        for switch in (False, True):
            g = self.game(switch)
            for _ in range(8):
                g.ordinary()
            st = g.state()
            self.assertEqual((st["submitted"], st["completed"], st["pending"], st["error"]), (8, 8, 0, 0))
            self.assertEqual(st["restarts"], 0)
            self.assertEqual(g.m.gates, [0] * 8)
            seen.append(digest(g))
            print(f"ordinary switch={int(switch)}: {seen[-1]}")
        self.assertEqual(seen[0], seen[1])

    def d1(self, switch, imask):
        """(2) D-1's case: a start, the shutdown before its end is taken, the
        restart, the next start."""
        g = self.game(switch)
        for _ in range(3):
            g.ordinary()
        g.frame()                                       # the last start: a capture
        before = g.state()
        self.assertEqual((before["pending"], before["submitted"]), (1, 4))
        g.shutdown(imask)                               # the exit waits; the DMA ends
        self.assertFalse(g.m.dma_running())
        self.assertTrue(g.m.holly[ISTNRM] & 0x1000, "the end is latched")
        self.assertFalse(g.m.holly[0x005F6920] & 0x3000, "the shutdown masked it")
        self.assertEqual(g.state(), before, "the shutdown did not reach the reader")
        g.restart(imask)
        return g, before

    def test_2_d1_without_switch(self):
        for imask in (0, 15):
            g, before = self.d1(False, imask)
            if imask == 0:
                self.assertTrue(g.take_end())
            with self.assertRaises(Stop) as stop:
                g.frame()
            st = stop.exception.state
            print(f"D-1 without the switch, IMASK {imask}: code {stop.exception.code}, result {st['result']:#x}")
            self.assertEqual((stop.exception.code, st["result"]), (1, 0))
            self.assertEqual((st["pending"], st["submitted"], st["completed"]), (1, 4, 3))

    def test_3_stale_end_before_the_start(self):
        """(2) with the switch and (3): at game IMASK 0 the latched end is
        taken as the restart restores the mask: gate -3, the reader is not
        called, the bit is acknowledged. The next start retires the capture."""
        g, before = self.d1(True, 0)
        calls = dict(g.m.calls)
        self.assertTrue(g.take_end())
        self.assertEqual(g.m.gates[-1], -3)
        self.assertEqual(g.m.calls, calls, "neither the consumer nor the reader ran")
        self.assertFalse(g.m.holly[ISTNRM] & 0x1000, "acknowledged")
        g.frame()
        st = g.state()
        self.assertEqual((st["restarts"], st["submitted"], st["completed"], st["pending"]), (1, 5, 4, 1))
        g.run_dma()
        self.assertTrue(g.take_end())
        self.assertEqual(g.m.gates[-1], 0)
        st = g.state()
        self.assertEqual((st["submitted"], st["completed"], st["pending"], st["error"]), (5, 5, 0, 0))
        for _ in range(4):
            g.ordinary()
        st = g.state()
        print(f"stale end before the start: gates {g.m.gates[-7:]}, {st}")
        self.assertEqual((st["submitted"], st["completed"], st["restarts"]), (9, 9, 1))

    def test_4_stale_end_after_the_start(self):
        """(4) at game IMASK 15 the latched end waits until after the next
        start: gate -1 while the new DMA runs, then one completion."""
        g, before = self.d1(True, 15)
        g.frame()                                       # retire, new capture, DMA running
        st = g.state()
        self.assertEqual((st["restarts"], st["submitted"], st["completed"]), (1, 5, 4))
        self.assertTrue(g.m.dma_running())
        complete = g.m.calls["complete"]
        self.assertTrue(g.take_end())                   # the stale end
        self.assertEqual(g.m.gates[-1], -1)
        self.assertEqual(g.m.calls["complete"], complete)
        self.assertFalse(g.m.holly[ISTNRM] & 0x1000)
        g.run_dma()
        self.assertTrue(g.take_end())                   # the new transfer's end
        self.assertEqual(g.m.gates[-1], 0)
        self.assertEqual(g.m.calls["complete"], complete + 1)
        st = g.state()
        self.assertEqual((st["submitted"], st["completed"], st["pending"], st["error"]), (5, 5, 0, 0))
        print(f"stale end after the start: gates {g.m.gates[-3:]}, {st}")

    def test_5_five_mode_changes(self):
        """(5) Five mode changes in a row, at game IMASK 0 and 15."""
        for imask in (0, 15):
            g = self.game(True)
            for change in range(5):
                g.ordinary()
                g.frame()
                g.shutdown(imask)
                g.restart(imask)
                if imask == 0:
                    g.take_end()
            for _ in range(3):
                g.ordinary()
            st = g.state()
            print(f"five mode changes, IMASK {imask}: {st}")
            self.assertEqual(st["restarts"], 5)
            self.assertEqual((st["submitted"], st["completed"], st["pending"], st["error"]), (13, 13, 0, 0))

    def test_6_polled_completion_between(self):
        """(6) A polled completion between the shutdown and the restart:
        0x47, unchanged. The shutdown removes the ids it keeps at +4 to +16
        of 8C34697C; the server's, at +0, stays, so a frame between the
        shutdown and the restart runs it: its start fails (-3) and its
        completion path finds the transfer ended."""
        for switch in (False, True):
            g = self.game(switch)
            g.ordinary()
            g.frame()
            g.shutdown(0)
            self.assertEqual([h for _, h in g.m.handlers(0x900)], [FRAME_HANDLER])
            self.assertEqual(g.m.handlers(0xA00), [])
            with self.assertRaises(Stop) as stop:
                g.frame()
            st = stop.exception.state
            print(f"polled completion between, switch={int(switch)}: code {stop.exception.code:#x}, "
                  f"result {st['result']:#x} at {st['at']:#x} value {st['value']:#x} expect {st['expect']:#x}, "
                  f"gates {g.m.gates[-1:]}")
            self.assertEqual(stop.exception.code, 0x47)
            self.assertEqual(st["restarts"], 0)


class Between(unittest.TestCase):
    """docs/cdda-speed-devils-pal-stop.md, on Speed Devils E: a frame between
    the shutdown and the restart. TOY_EARLY_SHUTDOWN (link-shut.so) lets the
    proof of a stopped driver take the early family; the exit routine's own
    instructions, literals and timer helpers are still all checked. A start
    with MDEN clear does nothing in this model."""

    E = {"RESTART": 0x8C0F7E38, "REGISTER": 0x8C0F7D24, "FRAME_HANDLER": 0x8C0F7B58, "SHUTDOWN": 0x8C0F8324,
         "DRIVER_LOG": 0x8C109DE4, "IRQ_DISPATCH": 0x8C0E17DE, "FRAME_TIMER": 0x8C0F463A}
    EXIT = 0x8C109D40
    SHA_E = "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a"

    def setUp(self):
        need(self, "KUI_SD_E_STARTUP", "KUI_DRIVER_RESTART_BUILD")
        self.assertEqual(hashlib.sha256(Path(EU).read_bytes()).hexdigest(), self.SHA_E, "not Speed Devils E")
        saved = {name: globals()[name] for name in self.E}
        start = Model._dma_start
        self.addCleanup(lambda: (globals().update(saved), setattr(Model, "_dma_start", start)))
        globals().update(self.E)

        def dma_start(m):
            if not m.mmio[MAPLE[0x14]]:
                m.mmio[MAPLE[0x18]] = 0
                return
            start(m)
        Model._dma_start = dma_start

    def game(self, switch):
        g = Game(BUILD, EU, switch)
        self.assertEqual((g.m.family, g.m.consumer + 0xA2), (2, self.EXIT))
        self.assertEqual(g.restart(), 0)
        for _ in range(3):
            g.ordinary()
        return g

    def between(self, g, open_transfer):
        if open_transfer:
            g.frame()
        g.shutdown()
        self.assertEqual(g.m.mmio[MAPLE[0x14]], 0)
        g.frame()
        g.frame()
        g.restart()

    def test_1_stops_without_the_switch(self):
        for open_transfer, code in ((False, 0x46), (True, 0x47)):
            for switch in (False, True):
                g = self.game(switch)
                with self.assertRaises(Stop) as stop:
                    self.between(g, open_transfer)
                self.assertEqual(stop.exception.code, code)
                print(f"between, open={int(open_transfer)} switch={int(switch)}: code {stop.exception.code:#x}, "
                      f"result {stop.exception.state['result']:#x}")

    def test_2_passes_with_it(self):
        for open_transfer in (False, True):
            g = self.game("shut")
            for _ in range(5):
                self.between(g, open_transfer)
                consumed = g.state()["completed"]
                for _ in range(3):
                    g.ordinary()
                self.assertGreaterEqual(g.state()["completed"], consumed + 2)
            st = g.state()
            print(f"between x5, open={int(open_transfer)}, early shutdown: {st['completed']} completed, "
                  f"{st['submitted']} submitted, error {st['error']}")
            self.assertEqual((st["submitted"] - st["completed"], st["pending"], st["error"]), (0, 0, 0))

    def test_3_same_ordinary_cycles(self):
        seen = [digest(self.game(switch)) for switch in (True, "shut")]
        self.assertEqual(seen[0], seen[1])

    def test_4_another_exit_is_refused(self):
        """One changed bit in any of the exit's 82 instructions."""
        refused = 0
        for i in range(82):
            g = self.game("shut")
            g.shutdown()
            at = (self.EXIT & 0x1FFFFFFF) - 0x0C000000 + 2 * i + 1
            g.m.mem[at] ^= 0x10
            with self.assertRaises(Stop) as stop:
                g.frame()
            self.assertEqual(stop.exception.code, 0x46)
            refused += 1
        print(f"a changed exit instruction: {refused} of 82 refused")


# Speed Devils E and J against US (2.8): the driver's functions by their
# offset from the gate, the game's shutdown and restart by their offset from
# the completion call, each as K-UI's proof finds it in that program.
DRIVER = {"init": 0x8C108BDC, "start": 0x8C109006, "gate": 0x8C1091D6, "ready": 0x8C109218,
          "consumer": 0x8C10922E, "exit": 0x8C1092D0}
GAME = {"shutdown": SHUTDOWN, "restart": RESTART, "registration": REGISTER}


def reach(image, entry):
    """The instructions a function reaches from its entry, calls not followed."""
    seen, work = set(), [entry]
    while work:
        pc = work.pop()
        while pc not in seen:
            assert 0 <= pc - LOAD < len(image) - 1, hex(pc)
            seen.add(pc)
            op = int.from_bytes(image[pc - LOAD:pc - LOAD + 2], "little")
            if op >> 12 == 0xA:
                seen.add(pc + 2)
                pc = pc + 4 + 2 * signed(op & 0xFFF, 12)
            elif op == 0x000B or op & 0xF0FF == 0x402B:
                seen.add(pc + 2)
                break
            elif op & 0xF0FF in (0x0003, 0x0023) or op in (0x002B,) or op >> 8 == 0xC3:
                raise AssertionError(f"computed branch at {pc:#x}")
            elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                work.append(pc + 4 + 2 * signed(op & 255, 8))
                pc += 2
            else:
                pc += 2
            assert len(seen) < 4000
    return sorted(seen)


def compare(us, other, entry, delta):
    """Instruction by instruction; a call's or branch's displacement to a
    target outside the function and the PC-relative literals' values are
    set aside (their displacement within the function is compared)."""
    body = reach(us, entry)
    inside = set(body)
    differ, literals = [], 0
    for pc in body:
        a = int.from_bytes(us[pc - LOAD:pc - LOAD + 2], "little")
        b = int.from_bytes(other[pc + delta - LOAD:pc + delta - LOAD + 2], "little")
        mask = 0xFFFF
        if a >> 12 in (0xA, 0xB) and (pc + 4 + 2 * signed(a & 0xFFF, 12)) not in inside:
            mask = 0xF000
        if a & mask != b & mask:
            differ.append(pc)
        if a >> 12 in (0x9, 0xD):
            at = (pc + 4 + 2 * (a & 255)) if a >> 12 == 0x9 else ((pc + 4) & ~3) + 4 * (a & 255)
            size = 2 if a >> 12 == 0x9 else 4
            if us[at - LOAD:at - LOAD + size] != other[at + delta - LOAD:at + delta - LOAD + size]:
                literals += 1
    return len(body), differ, literals


class Regions(unittest.TestCase):
    """Speed Devils E and J: their driver and the game's shutdown and
    restart against US's, instruction by instruction."""

    def test_e_and_j_match_us(self):
        need(self, "KUI_SD_US_STARTUP", "KUI_SD_E_STARTUP", "KUI_SD_J_STARTUP", "KUI_DRIVER_RESTART_BUILD")
        lib = harness(BUILD, False)
        proofs = {}
        for name, path in (("US", US), ("E", EU), ("J", JP)):
            image = Path(path).read_bytes()
            out = (U32 * 16)()
            self.assertEqual(lib.harness_discover(image, len(image), out), 0, name)
            proofs[name] = (image, list(out))
        us, proof = proofs["US"]
        self.assertEqual((proof[13], proof[3]), (0x8C1091D6, 0x8C0F7D62))
        for name in ("E", "J"):
            image, other = proofs[name]
            gate, call = other[13] - proof[13], other[3] - proof[3]
            for label, base in DRIVER.items():
                count, differ, literals = compare(us, image, base, gate)
                print(f"{name} {label}: {count // 1} instructions, {len(differ)} differ, {literals} literal values differ "
                      f"(offset {gate:+#x})")
                self.assertEqual(differ, [], f"{name} {label}")
            for label, base in GAME.items():
                count, differ, literals = compare(us, image, base, call)
                print(f"{name} {label}: {count} instructions, {len(differ)} differ, {literals} literal values differ "
                      f"(offset {call:+#x})")
                self.assertEqual(differ, [], f"{name} {label}")


class Host(unittest.TestCase):
    """The host model (tests/test_native_driver_restart_host.c), built with
    and without the switch: (a)-(f) run in the C; here both run and their
    ordinary cycles are compared."""

    def run_model(self, name):
        path = Path(BUILD) / name
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
        result = subprocess.run([str(path)], capture_output=True, text=True, env=env)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def test_both_builds(self):
        need(self, "KUI_DRIVER_RESTART_BUILD")
        on, off = self.run_model("host-on"), self.run_model("host-off")
        print(on + off, end="")
        line = re.compile(r"^ordinary .*$", re.M)
        self.assertEqual(line.findall(on), line.findall(off))
        self.assertEqual(len(line.findall(on)), 1)
        self.assertIn("retire CAPTURED", on)
        self.assertIn("refusal 9", on)
        self.assertNotIn("retire", off)


if __name__ == "__main__":
    unittest.main()
