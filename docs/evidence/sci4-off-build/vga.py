#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The VGA code in the three test modules of the Virtual VMU Off reader (a
host check of linked modules, not a console result).

    python3 docs/evidence/sci4-off-build/vga.py <control dir> <dir> ...

AGENTS.md asks a changed native reader to keep its VGA: "verify the linked
catalog and the handoff in the module the GUI actually selects". With
Virtual VMU Off K-UI selects KUI/apps/games/retail-physical.kui, which is
each directory's module. For every directory, as
tools/check_native_test_vga.py does for its own reader: the stage's
assembly relay refers to the VGA handoff, the linked stage defines the
handoff, the candidate and the catalog, and the packaged module carries
the linked stage. Then every VGA symbol of each stage against the first
directory's (the control): same names and sizes, and which bytes differ.

Run from the top of the tree with the SH toolchain on PATH. Exit 1 if a
check fails."""
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
from retail_package import STAGE_ADDRESS, STAGE_BLOB_OFFSET  # noqa: E402
from runtime_package import verify  # noqa: E402


def nm(*options):
    lines = subprocess.check_output(["sh-elf-nm", *options], text=True).splitlines()
    return [line.split() for line in lines if line.split()]


def vga_symbols(stage):
    """name: (address, size) of every defined symbol of the stage whose name holds vga."""
    out = {}
    for p in nm("-S", "--defined-only", str(stage)):
        if len(p) == 4 and "vga" in p[3].lower():
            out[p[3]] = (int(p[0], 16), int(p[1], 16))
    return out


def check(directory):
    failures = []
    undefined = {tuple(p[-2:]) for p in nm("-u", str(directory / "retail_stage_asm.o"))}
    if ("U", "_kui_native_vga_handoff") not in undefined:
        failures.append("the stage's relay does not refer to the VGA handoff")
    defined = {tuple(p[-2:]) for p in nm("--defined-only", str(directory / "stage.elf"))}
    for wanted in (("T", "_kui_native_vga_handoff"), ("b", "_native_vga_profile"), ("r", "_kui_game_vga_profiles")):
        if wanted not in defined:
            failures.append("the linked stage lacks %s %s" % wanted)
    package = (directory / "retail-physical.kui").read_bytes()
    verify(package)
    stage = (directory / "stage.bin").read_bytes()
    carried = package[64 + STAGE_BLOB_OFFSET:]
    if carried[:len(stage)] != stage or any(carried[len(stage):]) or len(carried) - len(stage) > 3:
        failures.append("the packaged module does not carry the linked stage")
    return failures


def stage_bytes(directory):
    """stage.bin, which is loaded at the stage's address."""
    return (directory / "stage.bin").read_bytes()


def main():
    directories = [Path(a) for a in sys.argv[1:]]
    status = 0
    for directory in directories:
        failures = check(directory)
        print("%s: %s" % (directory, "; ".join(failures) if failures else
                          "relay refers to the handoff; the stage defines the handoff, the candidate and the "
                          "catalog; the packaged module carries the linked stage"))
        status |= bool(failures)
    control = directories[0]
    reference = vga_symbols(control / "stage.elf")
    c_bytes = stage_bytes(control)

    def contents(data, address, size):
        """A symbol's loaded bytes, or None for one that lies past stage.bin (BSS)."""
        at = address - STAGE_ADDRESS
        return bytes(data[at:at + size]) if at + size <= len(data) else None

    for directory in directories[1:]:
        symbols = vga_symbols(directory / "stage.elf")
        data = stage_bytes(directory)
        if set(symbols) != set(reference):
            print("%s: VGA symbols differ in name from the control's" % directory)
            status = 1
            continue
        moved = sum(1 for name in symbols if symbols[name][0] != reference[name][0])
        resized = [name for name in symbols if symbols[name][1] != reference[name][1]]
        differ, bss = [], 0
        for name, (address, size) in sorted(symbols.items()):
            a = contents(c_bytes, *reference[name])
            b = contents(data, address, size)
            if a is None and b is None:
                bss += 1
            elif a != b:
                differ.append(name)
        print("%s: %d VGA symbols (%d of them BSS), the control's names and sizes%s; %d at another address; "
              "loaded bytes differ in %d: %s" % (
                  directory, len(symbols), bss, "" if not resized else " EXCEPT THE SIZES OF " + ", ".join(resized),
                  moved, len(differ), ", ".join(differ) or "none"))
        status |= bool(resized)
        table = "_kui_game_vga_profiles"
        same = contents(c_bytes, *reference[table]) == contents(data, *symbols[table])
        print("%s: the profile table (%d bytes) is %s" % (directory, symbols[table][1],
                                                          "identical" if same else "DIFFERENT"))
        status |= not same
    return status


if __name__ == "__main__":
    sys.exit(main())
