#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-early-sdk-spec.md 5, check 6 (authored model): the submit
hook's two tails in a linked worker, on tests/sh4_mini.py.

From each tail's first replayed instruction through its jump, R0 to R15, T,
the MDST store, the stack and the jump target equal what the six original
instructions give from the same state: pd 1.09's words at a 2 mod 4 address
(904E 63E2 023E 12D6 904F E500, literals 10EC and 0FD0) for the new tail,
pd 1.50's (9028 63E2 023E 12C6 9029 63E2, literals 10F4 and 0FD8) for
today's. The model has no SR, so the listing is checked instead: the branch
comes before the tails' `ldc r0,sr`, and no instruction a tail runs after
that restore writes T or SR.

Usage: test_native_early_sdk_hook_tails.py BUILD/native-worker.elf
"""
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from sh4_mini import Machine  # noqa: E402

M32 = 0xFFFFFFFF
PD109 = dict(name="pd 1.09", site=0x8C039226,
             words=[0x904E, 0x63E2, 0x023E, 0x12D6, 0x904F, 0xE500],
             literals={0xA0: 0x10EC, 0xAA: 0x0FD0}, offset=0x10EC)
PD150 = dict(name="pd 1.50", site=0x8C012000,
             words=[0x9028, 0x63E2, 0x023E, 0x12C6, 0x9029, 0x63E2],
             literals={0x54: 0x10F4, 0x5E: 0x0FD8}, offset=0x10F4)
# Instructions a tail may run after `ldc r0,sr`: none writes T or SR.
SAFE = (
    (0xF000, 0xD000),  # mov.l @(disp,pc),Rn
    (0xF00F, 0x6002),  # mov.l @Rm,Rn
    (0xF00F, 0x000E),  # mov.l @(r0,Rm),Rn
    (0xF000, 0x1000),  # mov.l Rm,@(disp,Rn)
    (0xF000, 0xE000),  # mov #imm,Rn
    (0xF00F, 0x2006),  # mov.l Rm,@-Rn
    (0xF00F, 0x6006),  # mov.l @Rm+,Rn
    (0xF0FF, 0x402B),  # jmp @Rn
    (0xFFFF, 0x0009),  # nop
)


def symbols(path):
    out = Machine.symbols(path, nm=os.environ.get("NM", "sh-elf-nm"))
    return out


def halfwords(m, address, count):
    return [m.read_code(address + 2 * i) for i in range(count)]


def tails(m, hook, end):
    """The hook's branch and both tails' replay starts, read from the listing."""
    code = halfwords(m, hook, (end - hook) // 2)
    branch = [i for i, w in enumerate(code) if (w & 0xFF00) == 0x8B00]  # bf
    assert len(branch) == 1, branch
    b = branch[0]
    # The entry's own IMASK15 `ldc r0,sr` comes first; then the two tails'.
    ldc = [i for i, w in enumerate(code) if w == 0x400E]  # ldc r0,sr
    assert len(ldc) == 3 and ldc[0] < b < ldc[1], (ldc, b)
    ldc = ldc[1:]
    # mov.l @(d,pc),r0; mov.l @r0,r0; tst r0,r0; bf
    assert (code[b - 3] & 0xFF00) == 0xD000 and code[b - 2] == 0x6002 and code[b - 1] == 0x2008
    target = hook + 2 * b + 4 + 2 * ((code[b] & 0xFF) - (0x100 if code[b] & 0x80 else 0))
    starts = []
    for i in ldc:
        assert code[i - 2] == 0x60F6 and code[i - 1] == 0x61F6, "pops R0 and R1, then restores SR"
        assert code[i + 1:i + 5] == [0x0009] * 4
        starts.append(hook + 2 * (i + 5))
    assert target == hook + 2 * (ldc[1] - 2), "the branch lands on the second tail's pops"
    for start in starts:
        at = start
        while True:
            w = m.read_code(at)
            assert any((w & mask) == value for mask, value in SAFE), f"{w:04x} at {at:#x} may write T or SR"
            if (w & 0xF0FF) == 0x402B:
                w = m.read_code(at + 2)
                assert any((w & mask) == value for mask, value in SAFE)
                break
            at += 2
    return starts


def state(m, words, resume):
    """One machine state for both runs: cell, manager, MDST page, stack."""
    m.map(0x8C400000, bytes(0x20000))
    cell, manager, page = 0x8C400000, 0x8C401000, 0xAC408000
    m.write(cell, manager, 4)
    # Two MDST stand-ins: the one each layout's register offset names.
    m.write(manager + 0x10EC, page, 4)
    m.write(manager + 0x10F4, page + 0x1000, 4)
    m.r = [0x1000 + 0x111 * i for i in range(16)]
    m.r[14], m.r[13], m.r[12], m.r[5], m.r[15] = cell, 0x13131313, 0x12121212, 0x55555555, 0x8C41F000
    m.t = 1
    for i in range(32):
        m.write(m.r[15] - 64 + 4 * i, 0xA5A50000 | i, 4)
    return page


def run(m, start, stop, limit=64):
    m.pc = start
    for _ in range(limit):
        if m.pc == stop:
            return
        m.step()
    raise AssertionError(f"did not reach {stop:#x}")


def snapshot(m, page):
    # The game's stack at and above SP; the word below it is the tails'
    # (and today's) scratch for R2 and is dead at the resume.
    stack = bytes(m.bytes_at(m.r[15], 64))
    return dict(r=list(m.r), t=m.t, pc=m.pc, pages=[m.read(page + b + o, 4) for b in (0, 0x1000) for o in range(0, 0x40, 4)], stack=stack)


def compare(worker, start, form, resume_cell):
    site = form["site"]
    # The original: the six words and their two literals at the site.
    original = Machine()
    page = state(original, form, site + 12)
    image = bytearray(0x100)
    for i, w in enumerate(form["words"]):
        struct.pack_into("<H", image, 2 + 2 * i if site & 2 else 2 * i, w)
    for at, value in form["literals"].items():
        struct.pack_into("<H", image, (2 if site & 2 else 0) + at, value)
    original.map(site & ~3, image)
    run(original, site, site + 12)
    expected = snapshot(original, page)
    # The tail: the linked worker from the same state.
    model = Machine()
    model.load_elf(worker)
    page = state(model, form, site + 12)
    model.write(resume_cell, site + 12, 4)
    run(model, start, site + 12)
    actual = snapshot(model, page)
    for key in ("r", "t", "pc", "pages", "stack"):
        assert actual[key] == expected[key], (form["name"], key, actual[key], expected[key])
    store = expected["pages"][(0 if form is PD109 else 16) + 6]
    want = 0x13131313 if form is PD109 else 0x12121212
    assert store == want, (form["name"], hex(store))
    return expected


def main():
    worker = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("KUI_NATIVE_WORKER_ELF")
    if not worker:
        sys.exit(__doc__)
    table = symbols(worker)
    hook = table["_kui_vmu_native_passive_submit_hook"]
    resume_cell = table["_kui_vmu_native_passive_resume"]
    assert "_kui_vmu_native_passive_submit_pd109" in table, "the worker has no pd 1.09 tail"
    m = Machine()
    m.load_elf(worker)
    today, pd109 = tails(m, hook, table["_kui_vmu_native_passive_complete_hook"])
    compare(worker, today, PD150, resume_cell)
    final = compare(worker, pd109, PD109, resume_cell)
    print(f"PASS early SDK hook tails: today's tail at {today:#x} equals pd 1.50's six words, "
          f"pd 1.09's at {pd109:#x} equals its six words at {PD109['site']:#x} (R0={final['r'][0]:#x}, "
          f"R5={final['r'][5]:#x}, MDST store R13); branch before SR restore; no T or SR write after it")


if __name__ == "__main__":
    main()
