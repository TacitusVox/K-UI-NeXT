#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The faster block check of the Windows CE reader (src/loader/sci_stream_fast.h)
as linked: the loop is found in a module's background reader and run by the
interpreter of tests/sh4_mini.py, with its own registers, against a CRC16
taken bit by bit. It must read a block's 512 bytes and the two tables, write
nothing, and leave every other register alone. The tables come from the
header's own fill, compiled for the console and run the same way.

It checks the code. It does not check the Dreamcast.

usage: test_ce_fast_check_linked.py resident-scia.elf [more.elf ...]
"""
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from sh4_mini import Machine

ROOT = Path(__file__).resolve().parents[1]
OPS = sorted("mov.l dt bf.s shlr16".split() + 4 * ["mov.w"] + 3 * ["extu.b"] + 4 * ["add"] +
             3 * ["mov"] + 2 * ["shlr8"] + 4 * ["xor"] + 2 * ["extu.w"])
SIZE = len(OPS)
TABLES, AREA, STACK = 0x8C700000, 0x8C710000, 0x8C730000


def check(ok, what):
    if not ok:
        raise SystemExit("FAIL " + what)


def crc16(data):
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def swapped(crc):
    return crc >> 8 | (crc & 0xFF) << 8


def lines(elf):
    text = subprocess.run(["sh-elf-objdump", "-d", str(elf)], check=True, capture_output=True, text=True).stdout
    out = []
    for line in text.splitlines():
        m = re.match(r"^([0-9a-f]{8}):\t[0-9a-f ]+\t(\S+)(?:\t([^!]*))?", line)
        if m:
            out.append((int(m[1], 16), m[2], (m[3] or "").strip()))
    return out


def find(elf):
    """[(address, {role: register})] of every copy of the loop: SIZE
    instructions from a load of the next word to the branch back and its
    delay slot. The linker may exchange independent neighbours, so what lies
    between is counted here and proved by the run."""
    code, found = lines(elf), []
    for i in range(len(code) - SIZE + 1):
        body = code[i:i + SIZE]
        load, branch, last = re.fullmatch(r"@(r\d+)\+,(r\d+)", body[0][2]), body[-2], body[-1]
        if body[0][1] != "mov.l" or not load or branch[1] != "bf.s" or not branch[2].startswith("%x" % body[0][0]):
            continue
        if sorted(op for _, op, _ in body) != OPS:
            continue
        table = [re.fullmatch(r"@\(r0,(r\d+)\),(r\d+)", args) for _, op, args in body if op == "mov.w"]
        count = [args for _, op, args in body if op == "dt"]
        names = {"P": load[1], "N": count[0], "Q": table[0][1], "S": table[1][1],
                 "C": last[2].split(",")[1], "A": load[2], "B": table[1][2]}
        check(len(set(names.values()) | {"r0"}) == 8, "the loop's registers are distinct")
        found.append((body[0][0], {k: int(v[1:]) for k, v in names.items()}))
    return found


def tables():
    with tempfile.TemporaryDirectory() as d:
        source, elf = Path(d) / "fill.c", Path(d) / "fill.elf"
        source.write_text('#include "sci_stream_fast.h"\nvoid fill(uint16_t *t) { kui_sci_fast_fill(t); }\n'
                          'uint32_t check(const void *p, const uint16_t *t) { return kui_sci_fast_check(p, t); }\n')
        subprocess.run(["sh-elf-gcc", "-m4-single-only", "-ml", "-Os", "-ffreestanding", "-nostdlib", "-I",
                        str(ROOT / "include"), "-I", str(ROOT / "src/loader"), "-Wl,-Ttext=0x8c008300,-e,_fill",
                        str(source), "-lgcc", "-o", str(elf)], check=True)
        m = Machine()
        m.load_elf(str(elf))
        out = m.map(TABLES, bytes(1024))
        m.map(STACK - 256, bytes(256))
        m.call(Machine.symbols(str(elf))["_fill"], TABLES, stack=STACK)
        want = [swapped(crc16(bytes([i]))) for i in range(256)] + [swapped(crc16(bytes([i, 0]))) for i in range(256)]
        check(bytes(out) == b"".join(x.to_bytes(2, "little") for x in want), "the tables as filled on the console")
        # The whole check as a compiled call: its count, its second table and its zero start are the compiler's.
        area, at = m.map(AREA, bytes(512)), Machine.symbols(str(elf))["_check"]
        for _ in range(100):
            area[:] = random.Random(_).randbytes(512)
            check(m.call(at, AREA, TABLES, stack=STACK) == swapped(crc16(area)), "the check as a compiled call")
    return bytes(out)


def main():
    table, rnd = tables(), random.Random(20261229)
    print("PASS the two tables, filled by the compiled code; the check as a compiled call, 100 blocks")
    for elf in sys.argv[1:]:
        found = find(elf)
        check(len(found) == 1, f"{elf}: {len(found)} copies of the loop, not one")
        begin, r = found[0]
        end = begin + 2 * SIZE
        m = Machine()
        m.load_elf(elf)
        m.map(TABLES, table)
        area = m.map(AREA, bytes(544))
        blocks = [bytes(512), b"\xff" * 512] + [rnd.randbytes(512) for _ in range(300)]
        steps = 0
        for block in blocks:
            area[:] = block + rnd.randbytes(32)
            before, stores, loads = bytes(area), m.stores, m.loads
            m.r = [0xC0DE0000 | i for i in range(16)]
            m.r[r["P"]], m.r[r["N"]], m.r[r["C"]] = AREA, 128, 0
            m.r[r["S"]], m.r[r["Q"]] = TABLES, TABLES + 512
            kept = {i: m.r[i] for i in range(16) if i and i not in (r["P"], r["N"], r["C"], r["A"], r["B"])}
            m.pc, steps = begin, 0
            while m.pc != end:
                m.step()
                steps += 1
                check(steps < 5000, "the loop ends")
            check(m.r[r["C"]] == swapped(crc16(block)), "the CRC16")
            check(m.stores == stores and bytes(area) == before, "nothing is written")
            check(m.loads - loads == 5 * 128 and m.r[r["P"]] == AREA + 512, "it reads the block and the tables")
            check(all(m.r[i] == v for i, v in kept.items()), "every other register is left alone")
        print(f"PASS {elf}: the loop at {begin:#x}, {len(blocks)} blocks; {SIZE} instructions for four bytes, "
              f"{steps} steps a block, nothing written")


if __name__ == "__main__":
    main()
