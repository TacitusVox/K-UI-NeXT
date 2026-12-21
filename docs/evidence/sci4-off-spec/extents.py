#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where the SCI resident's code grows between two builds, by address (a
host measurement of linked modules, not a console result).

    python3 docs/evidence/sci4-off-spec/extents.py <name>=<build directory> <name>=<build directory>

sizes.py adds up the sizes the symbols carry. The compiler writes those
before the linker's relaxation takes bytes out of a function, so their sum
can be a few bytes off. This measures each function of .text from its
address to the next function's and lists every one whose extent differs.
"""
import subprocess
import sys


def text(elf):
    for line in subprocess.check_output(["sh-elf-size", "-A", elf], text=True).splitlines():
        p = line.split()
        if len(p) == 3 and p[0] == ".text":
            return int(p[2]), int(p[1])
    raise SystemExit(f"{elf}: no .text section")


def extents(elf):
    start, size = text(elf)
    functions = []
    for line in subprocess.check_output(["sh-elf-nm", "-n", "-S", elf], text=True).splitlines():
        p = line.split()
        if len(p) == 4 and p[2] in "tT" and int(p[1], 16) and start <= int(p[0], 16) < start + size:
            functions.append((int(p[0], 16), int(p[1], 16), p[3]))
    out = {}
    for i, (address, carried, name) in enumerate(functions):
        end = functions[i + 1][0] if i + 1 < len(functions) else start + size
        out[name] = (end - address, carried)
    return out, size


def main():
    (first, a_dir), (second, b_dir) = [a.rsplit("=", 1) for a in sys.argv[1:3]]
    a, a_text = extents(a_dir + "/resident-sci.elf")
    b, b_text = extents(b_dir + "/resident-sci.elf")
    print(f"\nthe same by address, {first} to {second}: bytes from a function's address to the next")
    print("function's (in brackets the size its symbol carries):")
    total = 0
    for name in sorted(set(a) | set(b)):
        x, y = a.get(name, (0, 0)), b.get(name, (0, 0))
        if x[0] != y[0]:
            print(f"  {name:34} {x[0]:5} -> {y[0]:5}  {y[0] - x[0]:+5d}   [{x[1]} -> {y[1]}]")
            total += y[0] - x[0]
    print(f"  {'sum':34} {total:+19d}")
    print(f"  {'.text':34} {a_text:5} -> {b_text:5}  {b_text - a_text:+5d}")
    return 0 if total == b_text - a_text else 1


if __name__ == "__main__":
    sys.exit(main())
