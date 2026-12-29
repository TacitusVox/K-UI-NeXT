#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-deep-fighter-fix-a-spec.md 7: fix A's host tests.

hook RESIDENT_ELF
    The linked kui_retail_menu_hook of a standalone resident built with
    STANDALONE_DISC_HEADER=1, run on tests/sh4_mini.py:
    - R4 = 2 with a header starting SEGA at 8C008000 and TOC1 at 8C008100:
      R0 = 0, the return goes to PR, 8C008100-81FF equal 8C008000-80FF, no
      other byte changes, R4-R15, MACH and MACL unchanged, and OCBWB covers
      each of the 8 written lines (and nothing else is a cache operation);
    - R4 = 2 without SEGA: R0 = 0, no byte changes, no cache operation;
    - R4 = 1 reaches the stop path, as before;
    - R4 = 0, 3 and 4 jump through kui_retail_original_menu, as before.

guards CC FLAGS...
    FLAGS are the standalone's, or those of a dual reader's SDK low reader
    (docs/cdda-deep-fighter-build.md), where the legacy low reader is
    excluded in the standalone's place.
    Preprocessing src/loader/retail_resident.S with the switch and each
    excluded configuration stops with the switch's #error; with the
    standalone's own flags and the switch it does not, and a value other
    than 0 or 1 is refused.

It checks the code as linked. It does not check the Dreamcast.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from sh4_mini import Fault, Machine  # noqa: E402

BOOT = 0x8C008000
CURRENT = 0x8C008100
AREA = 0x4000  # 8C008000-8C00BFFF: the IP and the game's area above it
FORWARD = 0x8C00A000  # where the test points kui_retail_original_menu
MARKS = {i: 0xA5A50000 | i << 8 | i for i in range(4, 15)}
MARKS[15] = BOOT + AREA - 0x100  # a stack in the game's area; the hook must not use it


def machine(elf, table):
    m = Machine()
    m.load_elf(elf)
    for base, store in list(m.regions):
        if base < Machine.physical(BOOT + AREA) and Machine.physical(BOOT) < base + len(store):
            raise AssertionError(f"a resident segment overlaps the IP area at {base:#x}")
    area = bytearray(AREA)
    for i in range(AREA):
        area[i] = (i * 7 + 3) & 0xFF
    m.map(BOOT, area)
    m.write(table["_kui_retail_original_menu"], FORWARD, 4)
    for i in range(4):
        m.r[i] = 0x5EED0000 | i
    for i, v in MARKS.items():
        m.r[i] = v
    m.mach, m.macl = 0x0BADCAFE, 0x0FEEDBED
    return m


def header(m, magic):
    data = bytearray(magic + b" SEGAKATANA SEGA ENTERPRISES" + bytes(range(256)))[:256]
    for i in range(0, 256, 4):
        m.write(BOOT + i, int.from_bytes(data[i:i + 4], "little"), 4)
    m.write(CURRENT, int.from_bytes(b"TOC1", "little"), 4)
    m.touched.clear()
    return bytes(data)


def snapshot(m):
    return [bytes(store) for _, store in m.regions]


def changed(m, before):
    out = set()
    for (base, store), old in zip(m.regions, before):
        out.update(base + i for i in range(len(store)) if store[i] != old[i])
    return out


def kept_registers(m, r4):
    expect = {**MARKS, 4: r4}
    bad = {i: hex(m.r[i]) for i, v in expect.items() if m.r[i] != v}
    assert not bad, f"registers changed: {bad}"
    assert (m.mach, m.macl) == (0x0BADCAFE, 0x0FEEDBED), "MACH or MACL changed"


def hook(elf):
    table = Machine.symbols(elf)
    entry = table["_kui_retail_menu_hook"]

    # R4 = 2, header present.
    m = machine(elf, table)
    data = header(m, b"SEGA")
    before = snapshot(m)
    m.cache_ops.clear()
    r0 = m.call(entry, 2)
    assert r0 == 0, f"R0 = {r0:#x}"
    assert m.bytes_at(CURRENT, 256) == data == m.bytes_at(BOOT, 256), "8C008100-81FF != 8C008000-80FF"
    diff = changed(m, before)
    outside = sorted(a for a in diff if not Machine.physical(CURRENT) <= a < Machine.physical(CURRENT) + 256)
    assert not outside, f"bytes changed outside 8C008100-81FF: {[hex(a) for a in outside[:8]]}"
    kept_registers(m, 2)
    kinds = {k for k, _ in m.cache_ops}
    assert kinds == {"ocbwb"}, f"cache operations {kinds}"
    lines = {a & ~31 for _, a in m.cache_ops}
    assert lines == {CURRENT + 32 * i for i in range(8)}, sorted(hex(a) for a in lines)
    assert all(CURRENT <= a < CURRENT + 256 for _, a in m.cache_ops), "OCBWB outside the header"
    print(f"PASS fn2 with SEGA: R0=0, 256 bytes copied to {CURRENT:08X}, nothing else written, "
          f"{len(m.cache_ops)} OCBWB over 8 lines, R4-R15/MACH/MACL kept")

    # R4 = 2, no header.
    m = machine(elf, table)
    header(m, b"XEGA")
    before = snapshot(m)
    m.cache_ops.clear()
    r0 = m.call(entry, 2)
    assert r0 == 0, f"R0 = {r0:#x}"
    assert not changed(m, before), "bytes changed without SEGA"
    assert not m.cache_ops, f"cache operations without SEGA: {m.cache_ops}"
    kept_registers(m, 2)
    print("PASS fn2 without SEGA: R0=0, no byte changed, no cache operation")

    # R4 = 1: the stop path.
    m = machine(elf, table)
    word = m.read_code(entry + 4)
    assert word >> 8 == 0x89, f"hook+4 is {word:04x}, not BT"
    stop = entry + 8 + ((word & 0xFF) - 0x100 if word & 0x80 else word & 0xFF) * 2
    before = snapshot(m)
    m.r[4] = 1
    m.pc, m.pr = entry, Machine.RETURN
    for _ in range(16):
        if m.pc == stop:
            break
        m.step()
    assert m.pc == stop, "function 1 did not reach the stop path"
    # The stop path ends in MOV.L <kui_retail_menu_return>,R0; JMP @R0.
    for at in range(stop, stop + 32, 2):
        op = m.read_code(at)
        if op >> 8 == 0xD0 and m.read((at & ~3) + 4 + (op & 0xFF) * 4, 4) == table["_kui_retail_menu_return"]:
            assert m.read_code(at + 2) == 0x402B, "the stop path does not jump to kui_retail_menu_return"
            break
    else:
        raise AssertionError("the stop path does not load kui_retail_menu_return")
    assert not changed(m, before) and not m.cache_ops
    print(f"PASS fn1 reaches the stop path at {stop:08X}")

    # R4 = 0, 3, 4: forwarded through kui_retail_original_menu.
    for r4 in (0, 3, 4):
        m = machine(elf, table)
        header(m, b"SEGA")
        before = snapshot(m)
        m.cache_ops.clear()
        m.r[4] = r4
        m.pc, m.pr = entry, Machine.RETURN
        for _ in range(16):
            if m.pc in (FORWARD, Machine.RETURN):
                break
            m.step()
        assert m.pc == FORWARD, f"function {r4} was not forwarded (pc {m.pc:#x})"
        assert not changed(m, before) and not m.cache_ops, f"function {r4} wrote or touched the cache"
        assert m.r[4] == r4
        print(f"PASS fn{r4} jumps through kui_retail_original_menu")


EXCLUDED = (
    ("no disc check", ["-DKUI_RETAIL_NATIVE_DISC_CHECK="], []),
    ("no low resident", ["-DKUI_RETAIL_LOW_RESIDENT="], []),
    ("no standalone", ["-DKUI_NATIVE_STANDALONE_READER="], []),
    ("Windows CE", [], ["-DKUI_RETAIL_CE=1"]),
    ("session controls", [], ["-DKUI_NATIVE_SESSION_CONTROLS=1"]),
    ("Smash native menu", [], ["-DKUI_SMASH_NATIVE_MENU=1"]),
    ("Smash CE child", [], ["-DKUI_SMASH_CE_CHILD=1"]),
    ("VC2 late", [], ["-DKUI_VC2_VMU_LATE=1"]),
)
MESSAGE = "The disc header answer is for the standalone and the SDK low native reader only"


def preprocess(cc, flags):
    run = subprocess.run([cc, "-E", *flags, "src/loader/retail_resident.S", "-o", "/dev/null"],
                         cwd=ROOT, capture_output=True, text=True)
    return run.returncode, run.stderr


def guards(cc, flags):
    flags = [f for f in flags if not f.startswith(("-MMD", "-MP", "-DKUI_RETAIL_NATIVE_DISC_HEADER="))]
    on = flags + ["-DKUI_RETAIL_NATIVE_DISC_HEADER=1"]
    rc, err = preprocess(cc, on)
    assert rc == 0, f"the reader's flags with the switch do not preprocess:\n{err}"
    print("PASS the reader's flags with the switch preprocess")
    rc, err = preprocess(cc, flags + ["-DKUI_RETAIL_NATIVE_DISC_HEADER=2"])
    assert rc and "must be 0 or 1" in err, err
    print("PASS a switch value of 2 is refused")
    dual = "-DKUI_NATIVE_DUAL_READERS=1" in flags
    for name, drop, add in EXCLUDED:
        if dual and name == "no standalone":
            name, drop, add = "the legacy low reader", ["-DKUI_RETAIL_NATIVE_HYBRID="], ["-DKUI_RETAIL_NATIVE_HYBRID=0"]
        trial = [f for f in on if not any(f.startswith(d) for d in drop)] + add
        assert trial != on or add, name
        rc, err = preprocess(cc, trial)
        assert rc and MESSAGE in err, f"{name}: no #error\n{err}"
        print(f"PASS {name}: stopped by the switch's #error")


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "hook":
        hook(sys.argv[2])
    elif len(sys.argv) >= 3 and sys.argv[1] == "guards":
        guards(sys.argv[2], sys.argv[3:])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    try:
        main()
    except Fault as e:
        sys.exit(f"FAIL {e}")
