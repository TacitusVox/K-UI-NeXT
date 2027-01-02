# SPDX-License-Identifier: GPL-3.0-only
"""The reader's own row code (include/kui/game_memory_fit.h) with the tree's table, on the owner's programs.

usage: python3 -I apply_rows.py [ID ...]     (GAMES and KUI_SH as for rows.py)

For each disc's own IP.BIN and program: the table finds the row, every old halfword matches, and what the row writes is
the program that rows.py makes. With one byte of the program changed, nothing is written. Last, no other per-game table
has a row for these programs at the same places.
The compiled check is the one of ../cdda-sound-memory-games-study/apply_test.py."""
import glob
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), "cdda-sound-memory-games-study")]
sys.dont_write_bytecode = True
import rows  # noqa: E402
from apply_test import HARNESS  # noqa: E402


def others(ident, offsets):
    """The same program's rows in the reader's other tables."""
    p = {**rows.PROGRAMS, **rows.NUMBERS}[ident]
    found = []
    for path in sorted(glob.glob(os.path.join(ROOT, "include", "kui", "*catalog*.inc"))):
        with open(path) as f:
            text = f.read()
        for m in re.finditer(r'\{"([^"]+)",\s*"([^"]+)",\s*\'(.)\',\s*(\d+)u?,\s*0x([0-9a-fA-F]+)u?,[^{}]*?(kui_\w+)', text):
            if int(m[4]) == p["size"] and int(m[5], 16) == p["crc"] and not m[6].startswith("kui_memory_fit_" + p["name"]):
                body = re.search(r"edit %s\[\]\s*=\s*\{(.*?)\n\};" % m[6], text, re.S)
                at = {int(x, 16) for x in re.findall(r"\{\s*0x([0-9a-fA-F]+)u?\s*,", body[1] if body else "")}
                found.append((os.path.basename(path), len(at), len(at & offsets)))
    return found


def main():
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        source, binary = os.path.join(tmp, "t.c"), os.path.join(tmp, "t")
        with open(source, "w") as f:
            f.write(HARNESS)
        subprocess.run(["cc", "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", "-DKUI_NATIVE_SOUND_ROWS2=1",
                        "-I", os.path.join(ROOT, "include"), source, os.path.join(ROOT, "src/core/hash.c"),
                        os.path.join(ROOT, "src/core/data.c"), "-o", binary], check=True)
        for ident in sys.argv[1:] or [*rows.PROGRAMS, *rows.NUMBERS]:
            p, data = rows.program(ident)
            edits = rows.rows(p, data)
            image, folder = rows.patched(data, edits), os.path.dirname(rows.find(ident))
            wanted, broken = os.path.join(tmp, "wanted"), os.path.join(tmp, "broken")
            with open(wanted, "wb") as f:
                f.write(image)
            other = bytearray(data)
            other[edits[0][0]] ^= 1
            with open(broken, "wb") as f:
                f.write(other)

            def run(program):
                return subprocess.run([binary, os.path.join(folder, "IP.BIN"), program, wanted, f"{p['crc']:08x}",
                                       str(p["size"])], capture_output=True, text=True)
            right, wrong = run(rows.find(ident)), run(broken)
            refused = wrong.returncode != 0 and "old halfwords DIFFER" in wrong.stdout and "NOTHING WRITTEN" in wrong.stdout
            tables = others(ident, {o for o, _, _ in edits})
            failed |= right.returncode or not refused or any(n for _, _, n in tables)
            print(f"{p['product']} {p['version']}: {right.stdout.strip() or right.stderr.strip()}; one changed byte: "
                  f"{'refused, nothing written' if refused else 'NOT REFUSED'}; rows in other tables: "
                  f"{', '.join('%s %d, %d at the same place' % t for t in tables) or 'none'}")
    sys.exit("FAIL" if failed else 0)


if __name__ == "__main__":
    main()
