#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""spr_layout_model.py TESTS_DIR PATHS.tsv: a host model, not a console result. South Park Rally's own start-up routine run
in tests/sh4_mini.py, on RAM filled with one byte outside the program and its cleared BSS. Calls into the SDK's code
(8C010000-8C030000) and the hook's routine are not run: they return 0 and are listed. The run ends at the call of the SDK's
upper wrapper, whose R5 and R6 are the raw receive and transmit buffers. Repeated with another fill, with every skipped call
returning 1, and with the literal that gives the heap's end lowered by 0x67000. Prints addresses only."""
import struct, sys
sys.path.insert(0, sys.argv[1])
from sh4_mini import Machine
P = dict(l.rstrip("\n").split("\t") for l in open(sys.argv[2]))
# id: start-up routine, the hook's routine, RX cell, TX cell, literal of the heap's end
R = {"1204": (0x8C0A0E00, 0x8C0B5A00, 0x8C0DE4AC, 0x8C0DE4B0, 0x8C0AE3B4),
     "1205": (0x8C0A0680, 0x8C0B5280, 0x8C0DDCAC, 0x8C0DDCB0, 0x8C0ADC34)}
UPPER, BASE, RAM = 0x8C012644, 0x8C010000, 0x8C000000
class Float(Machine):
    """The interpreter has no floating point. Its loads and stores keep their addressing here (a store writes zero); other
    floating-point instructions do nothing and are counted: a run that needs a value from one is not vouched for."""
    ignored = compares = 0
    def _execute(self, op, in_slot):
        if op & 0xF0FF in (0x000A, 0x001A):
            self.r[op >> 8 & 15] = self.mach if op & 0x10 == 0 else self.macl; return
        if op & 0xF0FF == 0x0002: self.r[op >> 8 & 15] = 0x40000000; return  # STC SR
        if op & 0xF0FF == 0x400E: return  # LDC SR
        n, m, low = op >> 8 & 15, op >> 4 & 15, op & 15
        if op >> 12 != 15 and op & 0xF0FF not in (0x405A, 0x005A, 0x406A, 0x006A, 0x4056, 0x4066, 0x4052, 0x4062, 0x4002, 0x4006,
                                                 0x4003, 0x4007, 0x4013, 0x4017, 0x4012, 0x4016):
            if op & 0xF00F == 0x3005:  # DMULU.L
                v = self.r[n] * self.r[m]; self.mach, self.macl = v >> 32, v & 0xFFFFFFFF; return
            return super()._execute(op, in_slot)
        if op >> 12 != 15:
            if op & 0xF0FF == 0x405A: self.fpul = self.r[n]
            elif op & 0xF0FF == 0x005A: self.r[n] = getattr(self, "fpul", 0)
            elif op & 0xF0FF == 0x006A: self.r[n] = 0x40001
            elif low in (6, 7): self.r[n] += 4
            elif low in (2, 3): self.r[n] -= 4; self.write(self.r[n], 0, 4)
        elif low == 9: self.r[m] += 4
        elif low == 11: self.r[n] -= 4; self.write(self.r[n], 0, 4)
        elif low == 10: self.write(self.r[n], 0, 4)
        elif low == 7: self.write(self.r[0] + self.r[n], 0, 4)
        else:
            self.ignored += 1
            if low in (4, 5): self.compares += 1
def run(name, fill=0, answer=0, top=None):
    start, hook, rx, tx, end = R[name.split("-")[0]]
    data = open(P[name], "rb").read()
    ram = bytearray([fill]) * 0x1000000
    ram[0x10000:0x10000 + len(data)] = data
    bss, stop = (struct.unpack_from("<I", data, a - BASE)[0] for a in (0x8C030B38, 0x8C030B44))
    ram[bss - RAM:stop - RAM] = bytes(stop - bss)
    if top is not None: struct.pack_into("<I", ram, end - RAM, top)
    m = Float(); m.map(RAM, ram); skipped = []
    m.r[15] = 0x8C00F300; m.pr = m.RETURN; m.pc = start
    for i in range(8, 15): m.r[i] = 0xC0DE0000 | i << 8 | i
    for steps in range(5_000_000):
        if m.pc == UPPER: break
        if m.pc == hook or BASE <= m.pc < 0x8C030000:
            skipped.append(m.pc); m.r[0] = 0 if m.pc == hook else answer; m.pc = m.pr; continue
        if m.pc == m.RETURN: return "returned before the wrapper", skipped
        m.step()
    else: return "step limit", skipped
    return (m.r[4], m.r[5], m.r[6], m.read(rx, 4), m.read(tx, 4), stop, m.r[15], steps, m.compares), skipped
for name in P:
    if name.split("-")[0] not in R: continue
    print(name)
    for label, kw in (("zero fill", {}), ("fill A5", {"fill": 0xA5}), ("skipped calls return 1", {"answer": 1}),
                      ("heap end literal 0CF99000", {"top": 0x0CF99000})):
        try: got, skipped = run(name, **kw)
        except Exception as e: print("  %-26s stopped: %s" % (label, e)); continue
        if isinstance(got, str): print("  %-26s %s" % (label, got)); continue
        print("  %-26s mode %d raw RX %08X raw TX %08X (cells hold %08X %08X) heap start cell %08X R15 %08X, %d steps, %d floating-point compares ignored, %d calls skipped: %s"
              % (label, *got, len(skipped), " ".join("%08X" % a for a in sorted(set(skipped)))))
