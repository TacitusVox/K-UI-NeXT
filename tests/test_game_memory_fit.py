#!/usr/bin/env python3
"""docs/cdda-speed-devils-5b-spec.md, check 1: the host test.

Usage: test_game_memory_fit.py [US_1ST_READ US_IP PAL_1ST_READ PAL_IP JP_1ST_READ JP_IP]
The originals are the owner's files and are never committed. Without them
only the synthetic cases run."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")


def main():
    args = sys.argv[1:]
    if len(args) not in (0, 6):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "game-memory-fit")
        subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror",
                        "-I", os.path.join(ROOT, "include"),
                        os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                        os.path.join(ROOT, "tests/test_game_memory_fit.c"), "-o", binary], check=True)
        r = subprocess.run([binary] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: test_game_memory_fit")
    print("test_game_memory_fit: ok" + ("" if args else " (synthetic only)"))


if __name__ == "__main__":
    main()
