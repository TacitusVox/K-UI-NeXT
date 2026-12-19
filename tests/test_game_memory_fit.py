#!/usr/bin/env python3
"""docs/cdda-speed-devils-5b-spec.md, check 1: the host test.

Usage: test_game_memory_fit.py [US_1ST_READ US_IP PAL_1ST_READ PAL_IP JP_1ST_READ JP_IP]
       test_game_memory_fit.py --sg2 [the six above, then SG2_TRIAL_1ST_READ SG2_TRIAL_IP
                                      SG2_JP_1ST_READ SG2_JP_IP PLASMA_US_1ST_READ PLASMA_US_IP]
The originals are the owner's files and are never committed. Without them
only the synthetic cases run. --sg2 builds the catalog as trial reader M
does (-DKUI_NATIVE_SG2=1, docs/cdda-sg2-plasma-study.md 7.1)."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")


def main():
    args = sys.argv[1:]
    sg2 = args[:1] == ["--sg2"]
    if sg2:
        args = args[1:]
    if len(args) not in (0, 12 if sg2 else 6):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "game-memory-fit")
        subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror"] + (["-DKUI_NATIVE_SG2=1"] if sg2 else []) + [
                        "-I", os.path.join(ROOT, "include"),
                        os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                        os.path.join(ROOT, "tests/test_game_memory_fit.c"), "-o", binary], check=True)
        r = subprocess.run([binary] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: test_game_memory_fit")
    print("test_game_memory_fit" + (" --sg2" if sg2 else "") + ": ok" + ("" if args else " (synthetic only)"))


if __name__ == "__main__":
    main()
