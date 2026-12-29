#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""sound_trial.py copies TREE OUT            : trial copies of the reader's sound output and disc player, for the build's
                                             commits 4 and 5 (nothing in src/ or include/ changes)
sound_trial.py run TREE AICADRV.BIN OUT    : those copies, compiled for the host (sound_trial.c), over the sound memory that
                                             the game's own driver left when it ran on an ARM7 model (pool_model.py)

Needs the Python package unicorn for run. The driver file is the owner's: it is read in place, its memory goes to the
harness by a pipe, and what is printed is the reader's own account: numbers, never program bytes.
"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
OUTPUT = [
    ("#define CRI UINT32_C(0x1dfe00)    /* CRI's stream slots begin here */\n",
     "#if KUI_TOY_CDDA_AICADRV\n"
     "/* AICADRV (docs/cdda-unknown-sound-driver-study.md): its id word at 0x20, its interrupt count, its list of the channels\n"
     " * it may hand out (count, write, read, a spare byte: the fit row's witness) and a place that no set of the game's packs\n"
     " * and no size of its echo memory reaches (music_place.py). */\n"
     "#define ID_AICADRV UINT32_C(0x2f324d41)\n#define COUNT_AICADRV UINT32_C(0xb238)\n#define LIST_AICADRV UINT32_C(0xb300)\n"
     "#define WITNESS_AICADRV 0x4bu\n#define PLACE_AICADRV UINT32_C(0x1dc400)\n#define END_AICADRV UINT32_C(0x1e0000)\n"
     "#define TIMED(family) ((family) == KUI_TOY_CDDA_FAMILY_AUDIO64 || (family) == KUI_TOY_CDDA_FAMILY_AICADRV)\n#else\n"
     "#define TIMED(family) ((family) == KUI_TOY_CDDA_FAMILY_AUDIO64)\n#endif\n"
     "#define CRI UINT32_C(0x1dfe00)    /* CRI's stream slots begin here */\n"),
    ("    if(version >> 24)return 0u;\n",
     "#if KUI_TOY_CDDA_AICADRV\n    if(version == ID_AICADRV)return KUI_TOY_CDDA_FAMILY_AICADRV;\n#endif\n    if(version >> 24)return 0u;\n"),
    ("    if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)return COUNT_AUDIO64;\n#endif\n",
     "    if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)return COUNT_AUDIO64;\n#endif\n#if KUI_TOY_CDDA_AICADRV\n"
     "    if(O.family == KUI_TOY_CDDA_FAMILY_AICADRV)return COUNT_AICADRV;\n#endif\n"),
    ("    return O.frames - (O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 ? DRIFT_FRAMES : 0u);\n",
     "    return O.frames - (TIMED(O.family) ? DRIFT_FRAMES : 0u);\n"),
    ("    busy[0] = busy[1] = true;\n#if KUI_TOY_CDDA_AUDIO64\n",
     "    busy[0] = busy[1] = true;\n#if KUI_TOY_CDDA_AICADRV\n    if(O.family == KUI_TOY_CDDA_FAMILY_AICADRV) {\n"
     "        if(!sound(b, LIST_AICADRV, &word))return -1;\n"
     "        if(word >> 24 != WITNESS_AICADRV || (word & 255u) < 2u)return 0;\n"
     "        busy[0] = busy[1] = false;\n        return 1;\n    }\n#endif\n#if KUI_TOY_CDDA_AUDIO64\n"),
    ("        end = END_AUDIO64;\n    }\n#endif\n",
     "        end = END_AUDIO64;\n    }\n#endif\n#if KUI_TOY_CDDA_AICADRV\n    if(O.family == KUI_TOY_CDDA_FAMILY_AICADRV) {\n"
     "        at = PLACE_AICADRV;\n        end = END_AICADRV;\n    }\n#endif\n"),
    ("    if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {\n        (void)put(b, CHANNELS + 0x80u * 62u, 0u);\n",
     "    if(TIMED(O.family)) {\n        (void)put(b, CHANNELS + 0x80u * 62u, 0u);\n"),
    ("            if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 && !O.broken)return;\n", "            if(TIMED(O.family) && !O.broken)return;\n"),
    ("    if(O.broken && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {\n", "    if(O.broken && TIMED(O.family)) {\n"),
    ("counted = O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 ?\n", "counted = TIMED(O.family) ?\n"),
    ("        if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)return;\n#endif\n        if(O.broken)restart(b, busy);\n",
     "        if(TIMED(O.family))return;\n#endif\n        if(O.broken)restart(b, busy);\n"),
]
PLAYER = [
    ("        if(!play2_range(s,s->outputs[0],s->outputs[1],&first,&end,&track))break;\n",
     "#if KUI_TOY_PLAY2_FAD24\n"
     "        /* The drive takes the low 24 bits; Guilty Gear X leaves the table of contents' type byte above them. */\n"
     "        if(!play2_range(s,s->outputs[0]&0xffffffu,s->outputs[1]&0xffffffu,&first,&end,&track))break;\n#else\n"
     "        if(!play2_range(s,s->outputs[0],s->outputs[1],&first,&end,&track))break;\n#endif\n"),
]
SURVEY = [("    KUI_TOY_CDDA_FAMILY_RESET = 7u     /* the sound CPU is held in reset */\n",
           "    KUI_TOY_CDDA_FAMILY_RESET = 7u,    /* the sound CPU is held in reset */\n"
           "    KUI_TOY_CDDA_FAMILY_AICADRV = 8u   /* 'AM2/': AICADRV */\n")]


def copies(tree, out):
    os.makedirs(os.path.join(out, "include/kui"), exist_ok=True)
    for name, to, edits in (("src/loader/toy_cdda_output.c", "toy_cdda_output.c", OUTPUT), ("src/loader/toy_cdda_player.c", "toy_cdda_player.c", PLAYER),
                            ("include/kui/toy_cdda_survey.h", "include/kui/toy_cdda_survey.h", SURVEY)):
        s = open(os.path.join(tree, name)).read()
        for old, new in edits:
            assert s.count(old) == 1, (name, s.count(old), old[:90])
            s = s.replace(old, new)
        open(os.path.join(out, to), "w").write(s)


def run(tree, driver, out):
    sys.dont_write_bytecode = True
    sys.path.insert(0, HERE)
    import pool_model as pm
    copies(tree, out)
    switches = "HOOK DRIVE KEEP PICKUP SLIM SHARE CARD YIELD OUTPUT VOLUME ADPCM SPARE AUDIO64 RETURN LEND RESERVE WAIT WAIT_ALL AICADRV"
    program = os.path.join(out, "sound_trial")
    subprocess.check_call(["cc", "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-I" + os.path.join(out, "include"),
                           "-I" + os.path.join(tree, "include"), "-I" + os.path.join(tree, "src/loader"), "-DKUI_TOY_CDDA_OUTPUT_HOST_TEST=1"] +
                          ["-DKUI_TOY_CDDA_%s=1" % s for s in switches.split()] +
                          [os.path.join(HERE, "sound_trial.c"), os.path.join(out, "toy_cdda_output.c"), "-o", program])
    image = open(driver, "rb").read()
    build = dict(pm.BUILDS[pm.le(image, 0xC4) & 0xFFFF])
    build.update(pm.places(image))
    good = True
    for title, way, word, want in (("the driver as the game starts it, without the channel store", None, None, "why=4"),
                                   ("the store there, its witness byte lost", "store", 0x00003E02, "why=4"),
                                   ("the store there, one channel given back", "store", 0x4B003F01, "why=4"),
                                   ("the store there", "store", None, "phase=2")):
        m = pm.start(image, build, way)
        if word is not None:
            m.w32(build["pool"], word)
        memory = bytes(m.mu.mem_read(0, 0x10000))
        p = subprocess.run([program], input=memory, stdout=subprocess.PIPE, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
        line = p.stdout.decode().strip()
        ok = p.returncode == 0 and want in line.split()
        good = good and ok
        print("%s:\n  %s\n  %s" % (title, line, "as expected" if ok else "NOT as expected"))
    print("all good" if good else "FAILED")
    return 0 if good else 1


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "copies":
        copies(sys.argv[2], sys.argv[3])
    elif len(sys.argv) == 5 and sys.argv[1] == "run":
        sys.exit(run(*sys.argv[2:]))
    else:
        sys.exit(__doc__)
