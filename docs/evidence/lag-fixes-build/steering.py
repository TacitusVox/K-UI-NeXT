# SPDX-License-Identifier: GPL-3.0-only
"""How long the wheels take to turn in the two Vigilante 8 games: the games' own steering step (integer code) on tests/sh4_mini.py.
usage: python3 steering.py GAME 1ST_READ.BIN...     GAME: second-battle or second-offense"""
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../tests"))
import sh4_mini  # noqa: E402

B, FULL = 0x8C010000, 682
START, TABLE, CURVE = {"second-battle": (0x8C0D52AE, 0x8C2C0A88, 0x8C0CFD94), "second-offense": (0x8C0D28AE, 0x8C2BA848, None)}[sys.argv[1]]
END, WRITE = START + 0x168, START + 0x166                # behind the step, and its last store


def table(code):
    """The wheel angle each stick value asks for, as the game fills it (Second Battle's filler; the other's is the same table)."""
    first, later, low, high = struct.unpack_from("<4f", code, CURVE - B)
    t, v = [0] * 256, 0.0
    for i in range(128):
        t[128 + i], t[128 - i] = int(v), -int(v)
        v = max(low, min(high, v + (later if i > 59 else first)))
    t[0] = -int(v)
    return t


def steps(code, angles, angle, goal, stick=0, keys=0, held=0):
    b = bytearray(code)
    struct.pack_into("<256i", b, TABLE - B, *angles)
    m = sh4_mini.Machine()
    m.map(B, b)
    m.map(0x8C500000, bytes(0x1000))
    record = 0x8C500100
    m.write(record, angle & 0xFFFF, 2)
    for n in range(1, 400):
        m.r[9], m.r[11], m.r[12], m.r[14], m.r[15], m.pc = record, keys, stick & 0xFFFFFFFF, held, 0x8C500F00, START
        while m.pc not in (END, WRITE):
            m.step()
        if m.pc == WRITE:
            m.write(record, m.r[1] & 0xFFFF, 2)
        x = m.read(record, 2)
        x -= 0x10000 if x & 0x8000 else 0
        assert abs(x) <= FULL
        if x == goal:
            return n
    raise SystemExit("never reached")


ANGLES = None
for path in sys.argv[2:]:
    with open(path, "rb") as f:
        code = f.read()
    if CURVE:
        ANGLES = table(code)
    else:                                               # a straight table does for the speed
        ANGLES = [max(-FULL, min(FULL, (i - 128) * 8)) for i in range(256)]
    print("%s, %s" % (sys.argv[1], "changed" if "applied" in path else "as shipped"))
    for name, a, goal, kw in (("stick, middle to full lock", 0, FULL, {"stick": 127}), ("stick, middle to full lock the other way", 0, -FULL, {"stick": -127}),
                              ("stick, full left to full right", -FULL, FULL, {"stick": 127}), ("stick let go to half, from full", FULL, ANGLES[192], {"stick": 64}),
                              ("stick, the other button held", 0, FULL, {"stick": 127, "held": 1}),
                              ("direction pad left, middle to full", 0, -FULL, {"keys": 0x800}), ("direction pad right, middle to full", 0, FULL, {"keys": 0x1000})):
        n = steps(code, ANGLES, a, goal, **kw)
        print("  %-42s %2d steps, %.2f s at 60 a second" % (name, n, n / 60))
