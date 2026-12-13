#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-early-sdk-pd107-spec.md 5, check 7 (authored model): family 4's
submit-hook tail replays pd 1.07's window, on tests/sh4_mini.py.

pd 1.07's window at S (2 mod 4) is 63E2 9050 023E 12D6 E500 63E2, then
9050 0356 at S+12 and S+14; its MOV.W literals are 10EC (S+0xA6) and 0FD0
(S+0xB0). A family-5 record resumes at S+12, so the hook's pd 1.09 tail
(R0=10EC, R3=@R14, R2=@(R0,R3), R13 to @(24,R2), R0=0FD0, R5=0) runs and the
game's own S+12 and S+14 follow it. From one machine state, the original
words from S through S+14 and the linked tail followed by the same S+12 and
S+14 must give the same registers (R2, R3, R5 and R13 among them), the same
MDST store, the same store at S+14 (R5 to @(R0,R3)) and the same stack.

Usage: test_native_pd107_hook_tail.py BUILD/native-worker.elf
"""
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from sh4_mini import Machine  # noqa: E402
import test_native_early_sdk_hook_tails as tails_test  # noqa: E402

# PenPen TriIcelon (J), program 868: S at 8C0727A6 [count: drv107.json].
SITE = 0x8C0727A6
WORDS = [0x63E2, 0x9050, 0x023E, 0x12D6, 0xE500, 0x63E2, 0x9050, 0x0356]
LITERALS = {0xA6: 0x10EC, 0xB0: 0x0FD0}
MARK = 0xD15EA5ED


def image():
    data = bytearray(0x100)
    base = SITE & 2
    for i, w in enumerate(WORDS):
        struct.pack_into("<H", data, base + 2 * i, w)
    for at, value in LITERALS.items():
        struct.pack_into("<H", data, base + at, value)
    return bytes(data)


def prepare(m):
    page = tails_test.state(m, None, SITE + 12)
    manager = m.read(m.r[14], 4)
    # The word S+14 stores into: R3 (the manager) + R0 (0x0FD0).
    m.write(manager + 0x0FD0, MARK, 4)
    m.map(SITE & ~3, image())
    return page, manager


def observe(m, page, manager):
    out = tails_test.snapshot(m, page)
    out["s14"] = m.read(manager + 0x0FD0, 4)
    return out


def main():
    worker = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("KUI_NATIVE_WORKER_ELF")
    if not worker:
        sys.exit(__doc__)
    table = tails_test.symbols(worker)
    hook = table["_kui_vmu_native_passive_submit_hook"]
    resume_cell = table["_kui_vmu_native_passive_resume"]
    assert "_kui_vmu_native_passive_submit_pd109" in table, "the worker has no pd 1.09 tail"
    m = Machine()
    m.load_elf(worker)
    _, pd109 = tails_test.tails(m, hook, table["_kui_vmu_native_passive_complete_hook"])

    original = Machine()
    page, manager = prepare(original)
    tails_test.run(original, SITE, SITE + 16)
    expected = observe(original, page, manager)

    model = Machine()
    model.load_elf(worker)
    page, manager = prepare(model)
    model.write(resume_cell, SITE + 12, 4)
    tails_test.run(model, pd109, SITE + 16)
    actual = observe(model, page, manager)

    for key in ("r", "t", "pc", "pages", "stack", "s14"):
        assert actual[key] == expected[key], (key, actual[key], expected[key])
    r = expected["r"]
    assert r[0] == 0x0FD0 and r[5] == 0 and r[3] == manager and r[2] == page, [hex(x) for x in r[:6]]
    assert r[13] == 0x13131313 and expected["pages"][6] == 0x13131313, "the MDST store is R13"
    assert expected["s14"] == 0, "S+14 stores R5 (0) at R3+0x0FD0"
    print(f"PASS pd 1.07 hook tail: family 4's tail at {pd109:#x} with S+12 and S+14 equals pd 1.07's "
          f"window at {SITE:#x} (R0={r[0]:#x}, R2={r[2]:#x}, R3={r[3]:#x}, R5={r[5]:#x}, "
          f"MDST store R13, S+14 store {expected['s14']:#x})")


if __name__ == "__main__":
    main()
