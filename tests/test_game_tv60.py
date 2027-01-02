#!/usr/bin/env python3
"""docs/pal-60hz-tv-catalog.md, check 1: the host test and its mutations.

Usage: test_game_tv60.py [GIGA_1ST_READ GIGA_IP MONACO_1ST_READ MONACO_IP]
       test_game_tv60.py --speed-devils [the four above, then SPEED_DEVILS_PAL_1ST_READ SPEED_DEVILS_PAL_IP]
       test_game_tv60.py --rally-europe [the first four, then SOUTH_PARK_RALLY_PAL_1ST_READ SOUTH_PARK_RALLY_PAL_IP]
       test_game_tv60.py --rogue-spear [the first four, then ROGUE_SPEAR_PAL_RELEASE.BIN ROGUE_SPEAR_PAL_IP]
"-" for both files of a game leaves its original out.
--rally-europe builds the catalog with -DKUI_NATIVE_RALLY_EUROPE=1
(docs/cdda-south-park-lock.md).
--speed-devils builds the catalog with -DKUI_NATIVE_SPEED_DEVILS_FIT=1
(docs/cdda-speed-devils-music-study.md 7.3).
The originals are the owner's files and are never committed. Each mutant
(the cable check dropped, the region check dropped, one expected value
altered) is compiled from a changed copy of the header and must fail."""
import os, shutil, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")
MUTANTS = [
    ("cable check dropped", "game_tv60.h",
     "if (!profile || !tv_cable) return KUI_GAME_TV60_NONE;",
     "(void)tv_cable; if (!profile) return KUI_GAME_TV60_NONE;"),
    ("region check dropped", "game_tv60.h",
     "return kui_game_tv60_region_ntsc(region) ? KUI_GAME_TV60_APPLY : KUI_GAME_TV60_NOT_NTSC;",
     "(void)region; return KUI_GAME_TV60_APPLY;"),
    ("Giga Wing expected value altered", "game_tv60_catalog.inc",
     "{0x01d402, 0xe33a, 0xe338}", "{0x01d402, 0xe33b, 0xe338}"),
    ("Monaco expected value altered", "game_tv60_catalog.inc",
     "{0x0f61e6, 0x8b02, 0x0009}", "{0x0f61e6, 0x8b03, 0x0009}"),
]

SPEED_DEVILS = ("Speed Devils expected value altered", "game_tv60_catalog.inc",
                "{0x06df7e, 0x6430, 0xe401}", "{0x06df7e, 0x6431, 0xe401}")
RALLY = ("South Park Rally expected value altered", "game_tv60_catalog.inc",
         "{0x09ebe0, 0xe002, 0xe001}", "{0x09ebe0, 0xe003, 0xe001}")
ROGUE = ("Rogue Spear expected value altered", "game_tv60_catalog.inc",
         "{0x2023be, 0xe472, 0xe430}", "{0x2023be, 0xe473, 0xe430}")
FLAGS = []

def build(include, out):
    cmd = [CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror"] + FLAGS + ["-I", include,
           "-I", os.path.join(ROOT, "include"), os.path.join(ROOT, "src/core/hash.c"),
           os.path.join(ROOT, "src/core/data.c"), os.path.join(ROOT, "tests/test_game_tv60.c"), "-o", out]
    subprocess.run(cmd, check=True)

def run(binary, args):
    return subprocess.run([binary] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

def main():
    args = sys.argv[1:]
    speed_devils = args[:1] == ["--speed-devils"]
    if speed_devils:
        args = args[1:]
        FLAGS.append("-DKUI_NATIVE_SPEED_DEVILS_FIT=1")
        MUTANTS.append(SPEED_DEVILS)
    rally = args[:1] == ["--rally-europe"]
    if rally:
        args = args[1:]
        FLAGS.append("-DKUI_NATIVE_RALLY_EUROPE=1")
        MUTANTS.append(RALLY)
    rogue = args[:1] == ["--rogue-spear"]
    if rogue:
        args = args[1:]
        FLAGS.append("-DKUI_NATIVE_ROGUE_SPEAR_TV60=1")
        MUTANTS.append(ROGUE)
    if len(args) not in (0, 6 if speed_devils or rally or rogue else 4):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "base")
        build(os.path.join(ROOT, "include"), base)
        r = run(base, args)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: the unchanged catalog")
        for name, header, old, new in MUTANTS:
            inc = os.path.join(tmp, name.replace(" ", "-"))
            shutil.copytree(os.path.join(ROOT, "include"), inc)
            path = os.path.join(inc, "kui", header)
            text = open(path).read()
            assert text.count(old) == 1, name
            open(path, "w").write(text.replace(old, new))
            binary = inc + ".bin"
            build(inc, binary)
            r = run(binary, args)
            if r.returncode == 0:
                sys.exit("FAIL: mutant survived: " + name)
            print("mutant failed as required:", name)
    print("test_game_tv60" + (" --speed-devils" if speed_devils else " --rally-europe" if rally else " --rogue-spear" if rogue else "") + ": ok" + ("" if args else " (synthetic only)"))

if __name__ == "__main__":
    main()
