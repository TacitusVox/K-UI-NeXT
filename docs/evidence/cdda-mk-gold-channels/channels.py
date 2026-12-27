# SPDX-License-Identifier: GPL-3.0-only
"""Mortal Kombat Gold: which sound channels the game's own play routines take, before and after the reader's edits.

usage: B2_CORPUS=DIR python3 channels.py

The game's two play routines, its stop-all, and (V1.001) the sound library's
play and voice allocator run as the program has them, on tests/sh4_mini.py.
The routines below them (the driver's open, play, stop, close, volume and pan,
and the library's search of a bank) are answered here; every channel number
they are given is noted. Three lives of a sound: none ever ends, every one
ends at once, and a random mix, 1,300 plays each (twenty rounds of 64).
"""
import collections
import os
import random
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "cdda-mk-gold-study"), os.path.join(ROOT, "tests")]
sys.dont_write_bytecode = True
import mk_rows  # noqa: E402,F401
import read_rows  # noqa: E402
import read_test  # noqa: E402

STACK_LOW, STACK_TOP = 0x8C00E000, 0x8C00F000
PLAYS = 1300
# objects: the game's block; table: its list of sounds (16 bytes each: -, bank, sound, volume); a, b: the two play
# routines (a: 15 fixed sounds from number 60, b: by list number); own: the game's sound code; lib: the parts of
# the library that run as they are; open_, stop: the driver's; clear: the library frees a voice whose sound ended.
GAMES = {
    "758-T-9701N-MORTAL-KOMBAT-GOLD": dict(
        name="V1.006", objects=0x8C2E7824, table=0x8C2EBD4C, volume=0x8C3369A7, a=0x8C0606C0, b=0x8C060840, stop_all=0x8C060920,
        own=(0x8C05F000, 0x8C061000), lib=[], fetch=0x8C172EC6, open_=0x8C170484, play=0x8C170014, clear=None, flags=None),
    "759-T-9701N-MORTAL-KOMBAT-GOLD": dict(
        name="V1.001", objects=0x8C2E49AC, table=0x8C2E8E6C, volume=0x8C333AAB, a=0x8C05F7A0, b=0x8C05F920, stop_all=0x8C05FA00,
        own=(0x8C05E000, 0x8C060000), lib=[(0x8C171F4C, 0x8C171F82), (0x8C17211E, 0x8C1722D8), (0x8C172348, 0x8C172700),
                                           (0x8C172CFC, 0x8C172D94), (0x8C172E9C, 0x8C172FF8)],
        fetch=0x8C171DC2, open_=0x8C16F2D4, play=None, clear=0x8C172CFC, flags=(0x8C58EB28, 0x8C58DA44)),
    "757-T9701D-MORTAL-KOMBAT-GOLD": dict(
        name="Europe V1.006", objects=0x8C2E7E04, table=0x8C2EC32C, volume=0x8C336F87, a=0x8C0606C0, b=0x8C060840, stop_all=0x8C060920,
        own=(0x8C05F000, 0x8C061000), lib=[], fetch=0x8C173386, open_=0x8C170944, play=0x8C1704D4, clear=None, flags=None),
}


class Machine(read_test.Machine):
    """Everything outside the ranges that run as they are is answered."""
    keep = ()

    def _branch(self, target, delayed):
        super(read_test.Machine, self)._branch(target, delayed)
        pc = self.pc
        if pc != self.RETURN and not any(a <= pc < b for a, b in self.keep):
            self.answer(pc)
            self.pc = self.pr

    def _execute(self, op, in_slot):
        n, m = op >> 8 & 15, op >> 4 & 15
        if op & 0xF0FF == 0x4002:  # sts.l mach,@-Rn
            self.r[n] -= 4
            self.write(self.r[n], self.mach, 4)
        elif op & 0xF0FF == 0x4006:  # lds.l @Rn+,mach
            self.mach = self.read(self.r[n], 4)
            self.r[n] += 4
        elif op & 0xF0FF == 0x000A:  # sts mach,Rn
            self.r[n] = self.mach
        elif op & 0xF00F == 0x300D:  # dmuls.l Rm,Rn
            a, b = (x - (x >> 31 << 32) for x in (self.r[m], self.r[n]))
            self.macl, self.mach = a * b & 0xFFFFFFFF, a * b >> 32 & 0xFFFFFFFF
        else:
            super()._execute(op, in_slot)


def run(g, image, life, seed=0):
    m = Machine()
    m.keep = [g["own"], *g["lib"]]
    end = read_rows.BASE + len(image)
    m.map(read_rows.BASE, image)
    m.map(end, bytes(0x8CA00000 - end))
    m.map(STACK_LOW, bytes(STACK_TOP + 0x100 - STACK_LOW))
    rnd = random.Random(seed)
    calls, opened = collections.Counter(), []

    def answer(pc):
        calls[pc] += 1
        r0 = 1
        if pc == g["fetch"]:  # an object of 64 bytes, cleared, then a sound of 1,000 samples
            obj = m.r[6]
            assert (obj - g["objects"] - 0x1C) % 64 == 0
            for i in range(0, 64, 4):
                m.write(obj + i, 0, 4)
            for at, value in ((4, 0), (36, 2000), (52, 0xA0810000), (0, 11025), (44, 1)):
                m.write(obj + at, value, 4)
        elif pc == g["open_"]:
            opened.append(m.r[4])
        m.r[0] = r0
        for r in range(1, 8):
            m.r[r] = 0xBAD00000 | r

    m.answer = answer
    if g["flags"]:
        voices, count = g["flags"]
        m.write(count, 64, 4)
        for i in range(0, 0x504, 4):
            m.write(voices + i, 0, 4)
    for i in range(0x10FC, 0x1140, 4):
        m.write(g["objects"] + i, 0, 4)
    m.write(g["objects"] + 24, 0, 4)
    for bank in range(3):
        m.write(g["objects"] + 12 + 4 * bank, 0x8C900000 + 0x100 * bank, 4)
    m.write(g["volume"], 100, 1)
    for i in range(0x667):
        for at, value in ((4, 0), (8, i), (12, 90)):
            m.write(g["table"] + 16 * i + at, value, 4)
    refused, indexes = 0, set()
    for n in range(PLAYS):
        before = len(opened)
        if n % 5 == 4:
            answer_ = m.call(g["a"], 60 + n // 5 % 15, stack=STACK_TOP)
        else:
            answer_ = m.call(g["b"], n % 0x667, stack=STACK_TOP)
        indexes.add(m.read(g["objects"] + 24, 4))
        assert len(opened) - before <= 1, "one play, more than one channel"
        refused += len(opened) == before
        assert answer_ in (0, 0xFFFFFFFE, 0xFFFFFFFF), hex(answer_)
        if g["clear"]:
            voices = g["flags"][0]
            for port in range(64):
                if m.read(voices + 0x204 + 4 * port, 4) and (life == "ends" or life == "mix" and rnd.random() < 0.1):
                    m.call(g["clear"], port, stack=STACK_TOP)
    ports = collections.Counter(opened)
    m.call(g["stop_all"], stack=STACK_TOP)
    return ports, refused, indexes


def main():
    for ident, g in GAMES.items():
        p, data = read_rows.program(ident)
        listed = read_rows.rows(p, data)
        for what, image in (("as it is", bytearray(data)), ("with the reader's edits", read_rows.patched(data, listed)),
                            ("with the two channels kept out", read_rows.patched(data, sorted(listed + mk_rows.channels(ident))))):
            for life in ("stays", "ends", "mix"):
                ports, refused, indexes = run(g, bytearray(image), life)
                taken = sum(ports[x] for x in (62, 63))
                print(f"{g['name']} {what}, a sound {life}: {sum(ports.values())} plays on {len(ports)} channels "
                      f"({min(ports)}-{max(ports)}), {taken} on 62 and 63; {refused} not played")
                if what.startswith("with the two"):
                    assert not taken and max(ports) <= 61 and all(0 <= x <= 61 for x in ports)
    print("PASS")


if __name__ == "__main__":
    main()
