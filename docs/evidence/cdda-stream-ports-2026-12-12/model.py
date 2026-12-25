# SPDX-License-Identifier: GPL-3.0-only
"""The repo's small SH-4 interpreter (tests/sh4_mini.py) with what a game's
own sound library needs added: the status register read and written (STC,
LDC: the library masks interrupts around its command queue), a few more
integer instructions, and plain memory where the console has hardware
registers. It runs code as it lies in the program. It is not the Dreamcast.
"""
import importlib.util
import os
import struct

M32 = 0xFFFFFFFF


def mini(root):
    spec = importlib.util.spec_from_file_location("sh4_mini", os.path.join(root, "tests", "sh4_mini.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def machine(root):
    base = mini(root)

    class Model(base.Machine):
        def __init__(self):
            super().__init__()
            self.sr = 0x600000F0
            self.gbr = 0
            self.high = {}       # stores above 0xE0000000 (on-chip registers), by address
            self.log = []        # (pc, address, value, width) of every store, when logging
            self.logging = False
            self.q = self.m = 0
            self.stray = []      # (pc, address) of stores to where nothing is mapped
            self.literals = []   # the last PC-relative long loads: (pc, where, value)
            self.calls = None    # when a list: every call made, as [depth, from, target, r4..r7, r0 at return]
            self.frames = []

        def read(self, address, width):
            address &= M32
            if address >= 0xE0000000:
                return self.high.get(address, 0) & ((1 << 8 * width) - 1)
            return super().read(address, width)

        def write(self, address, value, width):
            address &= M32
            if self.logging:
                self.log.append((self.pc, address, value & ((1 << 8 * width) - 1), width))
            if address >= 0xE0000000:
                self.high[address] = value & ((1 << 8 * width) - 1)
                return
            try:
                super().write(address, value, width)
            except base.Fault:
                # A store to where the console has no memory (not a null
                # pointer's first 64 KiB): counted and dropped.
                if self.physical(address) < 0x10000 or address & (width - 1):
                    raise
                self.stray.append((self.pc, address))

        def _execute(self, op, in_slot):
            r = self.r
            n, m = op >> 8 & 15, op >> 4 & 15
            top, low = op >> 12, op & 15
            c = self._count
            if top == 0xD:
                where = (self.pc & ~3) + 4 + (op & 255) * 4
                self.literals.append((self.pc, where, self.read(where, 4)))
                del self.literals[:-64]
            if top == 0x0 and op & 0xFF == 0x02:
                c("stc sr"); r[n] = (self.sr & ~1) | self.t
            elif top == 0x4 and op & 0xFF == 0x0E:
                c("ldc sr"); self.sr = r[n]; self.t = r[n] & 1
            elif top == 0x0 and op & 0xFF == 0x12:
                c("stc gbr"); r[n] = self.gbr
            elif top == 0x4 and op & 0xFF == 0x1E:
                c("ldc gbr"); self.gbr = r[n]
            elif top == 0x0 and op & 0xFF == 0x03:
                if in_slot:
                    raise base.Fault("branch in a delay slot")
                c("bsrf"); self.pr = self.pc + 4; self._branch(self.pc + 4 + r[n], True)
            elif op == 0x0019:
                c("div0u"); self.q = self.m = self.t = 0
            elif top == 0x2 and low == 0x7:
                c("div0s"); self.q = r[n] >> 31; self.m = r[m] >> 31; self.t = self.q ^ self.m
            elif top == 0x3 and low == 0x4:
                # DIV1 as the SH-4 manual gives it: subtract where the old Q
                # equals M, else add; the new Q is the shifted-out bit, the
                # borrow or carry and M exclusive-ored; T says Q equals M.
                c("div1")
                old_q = self.q
                self.q = r[n] >> 31
                r[n] = (r[n] << 1 | self.t) & M32
                before = r[n]
                if old_q == self.m:
                    r[n] = (r[n] - r[m]) & M32
                    step = int(r[n] > before)
                else:
                    r[n] = (r[n] + r[m]) & M32
                    step = int(r[n] < before)
                self.q = self.q ^ step ^ self.m
                self.t = int(self.q == self.m)
            elif top == 0x3 and low == 0x5:
                c("dmulu.l"); total = r[n] * r[m]; self.macl = total & M32; self.mach = total >> 32
            elif top == 0x3 and low == 0xD:
                c("dmuls.l"); total = base._s32(r[n]) * base._s32(r[m]); self.macl = total & M32; self.mach = total >> 32 & M32
            elif top == 0x4 and op & 0xFF == 0x1B:
                c("tas.b"); v = self.read(r[n], 1); self.t = int(v == 0); self.write(r[n], v | 0x80, 1)
            else:
                super()._execute(op, in_slot)

        def step(self):
            if self.calls is None:
                super().step()
                return
            pc = self.pc
            op = self.read_code(pc)
            call = op & 0xF0FF in (0x400B, 0x0003) or op >> 12 == 0xB
            # A JMP out of the routine being watched itself is its tail call.
            tail = op & 0xF0FF == 0x402B and not self.frames
            back = op == 0x000B
            super().step()
            if call or tail:
                record = [len(self.frames), pc, self.pc, self.r[4], self.r[5], self.r[6], self.r[7], None]
                # (The callee's RTS ends either: a tail call's answer is the
                # routine's own.)
                self.calls.append(record)
                self.frames.append(record)
            elif back and self.frames:
                self.frames.pop()[7] = self.r[0]

    return Model, base.Fault
