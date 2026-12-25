#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The controller driver across Shutokou Battle trial's restart.

The program's own second start-up copy (8C010340) runs in the SH model of
tests/test_native_driver_restart.py with its hardware start (8C045300), the
clearing of its interrupt lists (8C04532A) and its controller driver
(8C044880); its interrupt dispatchers, server, submit and completion run as
the game's frames do. The production worker C (fix S included) answers at the
reader's two hooks (its two libraries come from build_link.sh). Stand-ins: the heap start (proved by twin_restart.py),
the graphics set-up, the disc library's start, the frame timer and the
driver's log. A write of 0 to MDEN while a transfer runs ends it without an
interrupt, as the hardware does."""
import ctypes
import hashlib
import os
import sys
from pathlib import Path
sys.path.insert(0, os.environ["PROOF"] + "/tests")
sys.path.insert(0, os.environ["PROOF"] + "/tools")
sys.path += [os.environ["TREE"] + "/tests", os.environ["TREE"] + "/tools"]
import test_native_driver_restart as R  # noqa: E402

TRIAL = os.environ["TRIAL"]
SHA = "e7d61e11a1e917c7652dce944e75338173ff0b829ca0eb04625f0b9bada7ea41"
COPY_A, COPY_B = 0x8C0101A0, 0x8C010340
R.IRQ_DISPATCH = 0x8C0BA082
STAND_INS = {0x8C0A9784: ("heap", 0), 0x8C0AA1A8: ("graphics 1", 0), 0x8C0AA39E: ("graphics 2", 0),
             0x8C0A7EDC: ("gdFsInit", 0), 0x8C0491A8: ("driver log", 0)}
TIMERS = {0x8C0C5BDA: "vblank", 0x8C0C5BFC: "hblank"}


class Model(R.Model):
    def __init__(self, lib, image, config, end_steps):
        # The gate's return lies 0x1e before the completion call here.
        self.other = {}
        self.seen = []
        self.late = 0
        base = R.Model.read

        def probe(model, address, count=4):
            return base(model, address, count)
        call_site = config[3]
        config = list(config)
        try:
            super().__init__(lib, image, config, end_steps)
        except AssertionError:      # the parent looks for the gate's return at pd 1.05's distance
            pass
        self.gate_return = call_site - 0x1E
        assert probe(self, self.gate_return - 4, 2) & 0xF0FF == 0x400B
        self.gates = []
        self.call_site = call_site

    # Every other hardware register of the start-up: kept, never acted on.
    def other_register(self, address):
        a = address & 0xFFFFFFFF
        if a >= 0xE0000000:
            return a
        p = a & 0x1FFFFFFF
        return p if p < 0x0C000000 else None

    def read(self, address, count=4):
        a = address & 0xFFFFFFFF
        if a < 0xE0000000 and 0x0C000000 <= a & 0x1FFFFFFF < 0x0D000000:
            return super().read(address, count)
        try:
            return super().read(address, count)
        except AssertionError:
            at = self.other_register(a)
            if at is None:
                raise
            return self.other.get(at, 0) & ((1 << (8 * count)) - 1)

    def write(self, address, value, count=4):
        a = address & 0xFFFFFFFF
        p = a & 0x1FFFFFFF
        if a < 0xE0000000 and p == 0x005F6C14 and count == 4 and not value & 1 and self.dma_left is not None:
            self.dma_left, self.dma_source = None, None      # a forced end: no interrupt
            self.mmio[R.MAPLE[0x18]] = 0
            self.seen.append("transfer cut by MDEN 0")
        if a < 0xE0000000 and 0x0C000000 <= p < 0x0D000000:
            return super().write(address, value, count)
        try:
            return super().write(address, value, count)
        except AssertionError:
            at = self.other_register(a)
            if at is None:
                raise
            self.other[at] = value

    def stand_in(self, pc):
        if pc in TIMERS:
            if TIMERS[pc] == "vblank":
                self.frame_timer = self.r[4] or None
            return 0
        if pc in STAND_INS:
            self.seen.append(STAND_INS[pc][0])
            return STAND_INS[pc][1]
        return None

    def execute(self, op, pc):
        if op & 0xF0FF == 0x0093 or op in (0x001B,):          # ocbi group / sleep: nothing
            return
        super().execute(op, pc)


class Game(R.Game):
    def __init__(self, build, switch, end_steps=5000):
        self.lib = R.harness(build, switch)
        self.image = Path(TRIAL).read_bytes()
        out = (R.U32 * 16)()
        code = self.lib.harness_setup(self.image, len(self.image), out)
        if code:
            raise AssertionError(f"harness setup refused: {code}")
        self.m = Model(self.lib, self.image, list(out), end_steps)
        self.config = list(out)

    def start(self, copy, imask=0):
        m = self.m
        m.seen = []
        result, sr = m.call(copy, (0, 0, 1), sr=0x60000000 | (imask << 4), bound=8_000_000)
        # The start-up ends with the mask at 0 whatever it was before.
        assert (sr >> 4) & 15 == 0
        return result, list(m.seen)


def main():
    data = Path(TRIAL).read_bytes()
    assert hashlib.sha256(data).hexdigest() == SHA
    build = os.environ["OUT"]
    g = Game(build, True)
    c = g.config
    print("driver: submit %08x resume %08x, completion call %08x slot %08x, consumer %08x, manager cell %08x -> %08x, "
          "lock cell %08x, tx %08x rx %08x, family %d, gate %08x ready %08x init %08x" % (
              c[0], c[1], c[3], c[2], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[13], c[14], c[15]))
    result, seen = g.start(COPY_A)
    print("first copy: result %d; %s; frame timer %s" % (result, ", ".join(seen), hex(g.m.frame_timer or 0)))
    st = g.state()
    assert st["submitted"] == 0 and st["error"] == 0

    def ordinary(g, n=6):
        for _ in range(n):
            g.ordinary()
    ordinary(g, 8)
    st = g.state()
    print("8 frames:", {k: st[k] for k in ("submitted", "completed", "pending", "error", "restarts")}, "gates", g.m.gates)
    assert (st["submitted"], st["completed"], st["error"], st["restarts"]) == (8, 8, 0, 0) and g.m.gates == [0] * 8

    for name, prepare in (("no transfer pending", lambda g: None),
                          ("a transfer running", lambda g: g.frame()),
                          ("a transfer ended, its interrupt not taken", lambda g: (g.frame(), g.run_dma()))):
        for switch in (True, False):
            for _ in (0,):
                g = Game(build, switch)
                g.start(COPY_A)
                ordinary(g, 3)
                gates = []
                stopped = None
                for turn in range(5):
                    prepare(g)
                    before = g.state()
                    _, seen = g.start(COPY_B)
                    # The mask is 0 again: a latched end is taken now.
                    taken = g.take_end()
                    gates.append(g.m.gates[-1] if taken else None)
                    try:
                        ordinary(g, 4)
                    except R.Stop as stop:
                        stopped = (stop.code, stop.state)
                        break
                st = g.state()
                cut = "transfer cut by MDEN 0" in seen
                print("restart, %-50s fix S %-3s: %s" % (
                    name + (" (cut)" if cut else "") + ",", "on" if switch else "off",
                    "stop %d, result %#x" % (stopped[0], stopped[1]["result"]) if stopped else
                    "5 restarts, submitted %d completed %d pending %d error %d, DRIVER RESTARTS %d, late ends' gates %s" % (
                        st["submitted"], st["completed"], st["pending"], st["error"], st["restarts"], gates)))
                if switch:
                    assert not stopped and st["error"] == 0 and st["submitted"] == st["completed"]


if __name__ == "__main__":
    main()
