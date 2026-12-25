#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-cleopatra-study.md 4.3, commit 2 (authored model): the whole
submit hook of a linked worker built with TOY_PD202=1, on tests/sh4_mini.py
with SR, GBR, MACH and MACL added.

The word kui_vmu_native_passive_submit_pd109 picks the tail: 0 today's, 1 pd
1.09's (and pd 1.07's), any other value pd 2.02's, and it is then the manager
cell. For each, one machine state runs through the driver's own six window
words, and again through the hook from its entry to its jump. The C visitor
is a stub which changes R0 to R7 and T. R0 to R15, PR, GBR, MACH, MACL, SR
with T, the game's stack and the resume address must be the same, with one
store to the DMA start register, at the game's own SR in both.

pd 2.02's window at S (2 mod 4) is D223 6322 9037 013E E301 1136, with 10F4
at S+0x76 and the manager cell at S+0x8E.

Usage: test_native_pd202_hook_tail.py BUILD/native-worker.elf
"""
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from sh4_mini import Machine  # noqa: E402

CELL, MANAGER, PAGE = 0x8C400000, 0x8C401000, 0xAC408000
STACK = 0x8C41F000
MARK = 0x5EED0000
FORMS = (
    dict(name="pd 2.02", word=CELL, site=0x8C029F32, offset=0x10F4, value=1,
         words=[0xD223, 0x6322, 0x9037, 0x013E, 0xE301, 0x1136], half={0x76: 0x10F4}, long={0x8E: CELL}),
    dict(name="pd 1.09", word=1, site=0x8C039226, offset=0x10EC, value=0x13131313,
         words=[0x904E, 0x63E2, 0x023E, 0x12D6, 0x904F, 0xE500], half={0xA0: 0x10EC, 0xAA: 0x0FD0}, long={}),
    dict(name="pd 1.50", word=0, site=0x8C012000, offset=0x10F4, value=0x12121212,
         words=[0x9028, 0x63E2, 0x023E, 0x12C6, 0x9029, 0x63E2], half={0x54: 0x10F4, 0x5E: 0x0FD8}, long={}),
)


class SrMachine(Machine):
    """The model with the control registers the two hand-written entries use."""

    def __init__(self):
        super().__init__()
        self.sr = 0x40000000
        self.gbr = 0

    def status(self):
        return (self.sr & ~1) | self.t

    def _execute(self, op, in_slot):
        n, low = op >> 8 & 15, op & 0xF0FF
        r = self.r
        if low == 0x0002:  # stc sr,Rn
            r[n] = self.status()
        elif low == 0x400E:  # ldc Rm,sr
            assert not in_slot
            self.sr, self.t = r[n], r[n] & 1
        elif low in (0x4013, 0x4002, 0x4012):  # stc.l gbr / sts.l mach, macl,@-Rn
            r[n] = (r[n] - 4) & 0xFFFFFFFF
            self.write(r[n], {0x4013: self.gbr, 0x4002: self.mach, 0x4012: self.macl}[low], 4)
        elif low in (0x4017, 0x4006, 0x4016):  # ldc.l @Rm+,gbr / lds.l @Rm+,mach, macl
            setattr(self, {0x4017: "gbr", 0x4006: "mach", 0x4016: "macl"}[low], self.read(r[n], 4))
            r[n] = (r[n] + 4) & 0xFFFFFFFF
        else:
            super()._execute(op, in_slot)


def state(m, form, sr):
    m.map(CELL, bytes(0x20000))
    m.write(CELL, MANAGER, 4)
    # Every offset a driver may use names its own register page.
    for i, offset in enumerate((0x10EC, 0x10F4)):
        m.write(MANAGER + offset, PAGE + 0x1000 * i, 4)
    m.r = [0x1000 + 0x111 * i for i in range(16)]
    m.r[12], m.r[13], m.r[15] = 0x12121212, 0x13131313, STACK
    m.r[14] = 0xDEAD0E00 if form["name"] == "pd 2.02" else CELL  # pd 2.02 has no R14 fact
    m.r[5] = 0x55555555
    m.pr, m.gbr, m.mach, m.macl = 0x8C0AAAA0, 0x8C0BBBB0, 0x1234, 0x5678
    m.sr, m.t = sr, sr & 1
    for i in range(16):
        m.write(STACK + 4 * i, MARK | i, 4)
    m.starts = []
    for i in range(2):
        at = PAGE + 0x1000 * i + 24
        m.devices[at] = (lambda width: 0, lambda value, width, at=at: m.starts.append((at, value, width, m.status())))


def result(m):
    return dict(r=list(m.r), pr=m.pr, gbr=m.gbr, mach=m.mach, macl=m.macl, sr=m.status(), starts=m.starts,
                stack=m.bytes_at(m.r[15], 64), manager=m.bytes_at(CELL, 0x4000))


def run(m, stop, visit=None):
    visits = 0
    for _ in range(300):
        if m.pc == stop:
            return visits
        if visit is not None and m.pc == visit:
            visits += 1
            assert m.status() & 0xF0 == 0xF0, "the visitor runs at level 15"
            for i in range(8):
                m.r[i] = 0xBAD00000 | i
            m.t = visits & 1
            m.pc = m.pr
            continue
        m.step()
    raise AssertionError(f"did not reach {stop:#x} (at {m.pc:#x})")


def compare(worker, table, form, sr):
    site = form["site"]
    original = SrMachine()
    state(original, form, sr)
    image, base = bytearray(0x100), site & 3
    for i, w in enumerate(form["words"]):
        struct.pack_into("<H", image, base + 2 * i, w)
    for at, value in form["half"].items():
        struct.pack_into("<H", image, base + at, value)
    for at, value in form["long"].items():
        struct.pack_into("<I", image, base + at, value)
    original.map(site & ~3, image)
    original.pc = site
    run(original, site + 12)
    expected = result(original)

    model = SrMachine()
    model.load_elf(worker)
    state(model, form, sr)
    model.write(table["_kui_vmu_native_passive_submit_pd109"], form["word"], 4)
    model.write(table["_kui_vmu_native_passive_resume"], site + 12, 4)
    model.pc = table["_kui_vmu_native_passive_submit_hook"]
    model.r[0] = 0x0BADF00D  # the six-word veneer has used R0
    assert run(model, site + 12, table["_kui_vmu_native_passive_split_submit"]) == 1
    actual = result(model)
    for key in expected:
        assert actual[key] == expected[key], (form["name"], hex(sr), key, actual[key], expected[key])
    assert expected["starts"] == [(PAGE + (0x1000 if form["offset"] == 0x10F4 else 0) + 24, form["value"], 4, sr)], \
        expected["starts"]
    return expected


def main():
    worker = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("KUI_NATIVE_WORKER_ELF")
    if not worker:
        sys.exit(__doc__)
    table = Machine.symbols(worker, nm=os.environ.get("NM", "sh-elf-nm"))
    runs = 0
    for form in FORMS:
        for sr in (0x40000000, 0x40000001, 0x40000060, 0x400000F0, 0x400000F1, 0x40008301):
            last = compare(worker, table, form, sr)
            runs += 1
        if form["name"] == "pd 2.02":
            r = last["r"]
            assert r[0] == 0x10F4 and r[1] == PAGE + 0x1000 and r[2] == CELL and r[3] == 1, [hex(x) for x in r[:4]]
    print(f"PASS submit hook with three tails: {runs} runs of the whole hook equal the drivers' own windows "
          "(pd 2.02, pd 1.09, pd 1.50 at six SR values); one DMA start each, at the game's SR")


if __name__ == "__main__":
    main()
