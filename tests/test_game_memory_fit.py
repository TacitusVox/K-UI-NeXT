#!/usr/bin/env python3
"""docs/cdda-speed-devils-5b-spec.md, check 1: the host test.

usage: test_game_memory_fit.py [OPTION ...] [1ST_READ IP 1ST_READ IP ...]
       test_game_memory_fit.py --each

An OPTION builds the catalog as a reader with that disc's switch does; the
list is OPTIONS below. Several options build the catalog of one reader that
holds the rows of several discs. Without options the catalog is the everyday
reader's: Speed Devils' three rows.
The files are the owner's originals and are never committed: for each row of
the catalog the disc's program and its IP.BIN, in the order of the table in
tests/test_game_memory_fit.c (Speed Devils US, PAL and JP first). A wrong
number prints that order. Without files only the synthetic cases run.
--each runs the synthetic cases for the everyday catalog, for each option
alone and for all options together."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")

# One line per option: the macro its switch gives the stage. A new disc needs
# this line, its block in tests/test_game_memory_fit.c and its entry in
# tests/test_stage_memory_fit.py. The lines that only name an option keep a
# place for work under way, so that branches merge without a conflict: put
# yours directly under its name.
OPTIONS = {
    # trial reader M, docs/cdda-sg2-plasma-study.md 7.1
    "--sg2": "KUI_NATIVE_SG2",
    # another value in reader M's rows, docs/cdda-sg2-logo-memory.md
    "--sg2-room": "KUI_NATIVE_SG2_ROOM",
    # trial reader V′, docs/cdda-viva-stack-spec.md 2
    "--viva": "KUI_NATIVE_VIVA_STACK",
    # trial reader S, docs/cdda-looney-tunes-l1-spec.md 3.2
    "--space-race": "KUI_NATIVE_SPACE_RACE_FIT",
    "--space-race-us": "KUI_NATIVE_SPACE_RACE_US_FIT",
    # reader Y, docs/cdda-yamazaki-study.md 7.2
    "--yamazaki": "KUI_NATIVE_YAMAZAKI_FIT",
    # --plasma-e
    # reader M's fourth disc, docs/cdda-nine-mb-programs-study.md 7.2
    "--plasma-e": "KUI_NATIVE_PLASMA_E",
    # reader sm, docs/cdda-sound-memory-games-study.md 8.3
    "--sound-rows": "KUI_NATIVE_SOUND_ROWS",
    # reader sm2, docs/cdda-few-tracks-failures.md
    "--sound-rows-2": "KUI_NATIVE_SOUND_ROWS2",
    # reader sm3, docs/cdda-nba-showtime.md
    "--nba-showtime": "KUI_NATIVE_NBA_SHOWTIME",
    # reader r2r, docs/stragglers-for-3.0-study.md, 2
    "--ready-2-rumble": "KUI_NATIVE_READY_2_RUMBLE",
    # reader v8, docs/lag-study-2027-01-02.md
    "--pad-queue": "KUI_NATIVE_PAD_QUEUE",
    # and five more halfwords in two of those rows
    "--quick-steer": "KUI_NATIVE_QUICK_STEER",
    # more halfwords in two of those rows, docs/cdda-roadsters-reboot.md
    "--roadsters-room": "KUI_NATIVE_ROADSTERS_ROOM",
    # reader ht, one more halfword in Hydro Thunder's row, docs/lag-study-2027-01-02.md
    "--hydro-picture": "KUI_NATIVE_HYDRO_PICTURE",
    # --rogue-spear
    # reader R, docs/cdda-rogue-spear-study.md 6.2 (R3, R4)
    "--rogue-spear": "KUI_NATIVE_ROGUE_SPEAR",
    # --v-rally
    # reader vr, docs/cdda-v-rally-study.md 7.2 (R1, R2)
    "--v-rally": "KUI_NATIVE_VRALLY",
    # --quake3
    # reader q3, docs/pack-quake3-cdda-spec.md 7.2 (R1, R2)
    "--quake3": "KUI_NATIVE_QUAKE3",
    # --mk-gold
    # reader mk, docs/cdda-mk-gold-study.md
    "--mk-gold": "KUI_NATIVE_MK_GOLD",
    # The same two rows with the music's channels kept free; with --mk-gold.
    "--mk-channels": "KUI_NATIVE_MK_CHANNELS",
    # reader mke, the European disc's row; with both.
    "--mk-europe": "KUI_NATIVE_MK_EUROPE",
    # reader hs, docs/stragglers-for-3.0-study.md, 5
    "--hoopz": "KUI_NATIVE_HOOPZ",
    "--soccer": "KUI_NATIVE_SOCCER",
    # reader ggx, docs/cdda-unknown-sound-driver-study.md 5.2
    "--ggx": "KUI_NATIVE_GGX_FIT",
    # reader ggs, section 6 of the same file
    "--ggs": "KUI_NATIVE_GGS_FIT",
    # reader W, docs/cdda-hidden-start-study.md 7.3
    "--seventh-cross": "KUI_NATIVE_SEVENTH_CROSS_FIT",
    # --coaster2: Jet Coaster Dream 2 (J), docs/cdda-jet-coaster-dream-2-study.md 8.2
    "--coaster2": "KUI_NATIVE_COASTER2_FIT",
    # --speed-devils-online: Europe, docs/cdda-speed-devils-online-study.md 9.5
    "--speed-devils-online": "KUI_NATIVE_SDO_FIT",
    "--speed-devils-online-us": "KUI_NATIVE_SDO_US_FIT",
    # --stunt-gp
    # docs/cdda-stunt-gp-study.md 6.2
    "--stunt-gp": "KUI_NATIVE_STUNT_GP",
    # --large-fit
    # docs/cdda-large-programs-study.md 6.2
    "--large-fit": "KUI_NATIVE_LARGE_FIT",
    # --speed-devils: new rows for the three, docs/cdda-speed-devils-music-study.md 7.2
    "--speed-devils": "KUI_NATIVE_SPEED_DEVILS_FIT",
}


def run(options, files):
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "game-memory-fit")
        subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror"]
                       + ["-D%s=1" % OPTIONS[o] for o in options] + [
                        "-I", os.path.join(ROOT, "include"),
                        os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                        os.path.join(ROOT, "tests/test_game_memory_fit.c"), "-o", binary], check=True)
        r = subprocess.run([binary] + files, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: test_game_memory_fit")
    print(" ".join(["test_game_memory_fit"] + options) + ": ok" + ("" if files else " (synthetic only)"), flush=True)


def main():
    args = sys.argv[1:]
    if args == ["--each"]:
        for options in [[]] + [[o] for o in OPTIONS] + [list(OPTIONS)]:
            run(options, [])
        return
    options = []
    while args and args[0].startswith("--"):
        options.append(args.pop(0))
    if [o for o in options if o not in OPTIONS] or len(set(options)) != len(options):
        sys.exit(__doc__ + "\noptions: " + " ".join(OPTIONS))
    run(options, args)


if __name__ == "__main__":
    main()
