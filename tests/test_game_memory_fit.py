#!/usr/bin/env python3
"""docs/cdda-speed-devils-5b-spec.md, check 1: the host test.

Usage: test_game_memory_fit.py [US_1ST_READ US_IP PAL_1ST_READ PAL_IP JP_1ST_READ JP_IP]
       test_game_memory_fit.py --sg2 [the six above, then SG2_TRIAL_1ST_READ SG2_TRIAL_IP
                                      SG2_JP_1ST_READ SG2_JP_IP PLASMA_US_1ST_READ PLASMA_US_IP]
       test_game_memory_fit.py --viva [the six above, then VIVA_1ST_READ VIVA_IP]
       test_game_memory_fit.py --space-race [the six above, then SPACERACE.BIN SPACE_RACE_IP]
       test_game_memory_fit.py --yamazaki [the six above, then YAMAZAKI_1ST_READ YAMAZAKI_IP]
The originals are the owner's files and are never committed. Without them
only the synthetic cases run. --sg2 builds the catalog as trial reader M
does (-DKUI_NATIVE_SG2=1, docs/cdda-sg2-plasma-study.md 7.1); --viva as
trial reader V′ does (-DKUI_NATIVE_VIVA_STACK=1, docs/cdda-viva-stack-spec.md 2);
--space-race as trial reader S does (-DKUI_NATIVE_SPACE_RACE_FIT=1,
docs/cdda-looney-tunes-l1-spec.md 3.2); --yamazaki as reader Y does
(-DKUI_NATIVE_YAMAZAKI_FIT=1, docs/cdda-yamazaki-study.md 7.2)."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")


def main():
    args = sys.argv[1:]
    sg2 = args[:1] == ["--sg2"]
    viva = args[:1] == ["--viva"]
    space_race = args[:1] == ["--space-race"]
    yamazaki = args[:1] == ["--yamazaki"]
    if sg2 or viva or space_race or yamazaki:
        args = args[1:]
    if len(args) not in (0, 12 if sg2 else 8 if viva or space_race or yamazaki else 6):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "game-memory-fit")
        subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror"] + (["-DKUI_NATIVE_SG2=1"] if sg2 else []) + (["-DKUI_NATIVE_VIVA_STACK=1"] if viva else []) + (["-DKUI_NATIVE_SPACE_RACE_FIT=1"] if space_race else []) + (["-DKUI_NATIVE_YAMAZAKI_FIT=1"] if yamazaki else []) + [
                        "-I", os.path.join(ROOT, "include"),
                        os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                        os.path.join(ROOT, "tests/test_game_memory_fit.c"), "-o", binary], check=True)
        r = subprocess.run([binary] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: test_game_memory_fit")
    print("test_game_memory_fit" + (" --sg2" if sg2 else "") + (" --viva" if viva else "") + (" --space-race" if space_race else "") + (" --yamazaki" if yamazaki else "") + ": ok" + ("" if args else " (synthetic only)"))


if __name__ == "__main__":
    main()
