#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Whether tests/test_native_gd_sound.c notices each of the sixteen defects
docs/cdda-sound-memory-read-spec.md section 6 lists, each made in a copy of
src/loader/native_gd_sound.c or include/kui/native_gd_sound.h, built and run
on its own with the GD service (src/core/retail_gd.c) as the test is.

usage: test_native_gd_sound_mutations.py [--jobs N] [--work DIR]

The unchanged copy must pass first. Every mutation must then apply exactly
(each old text found once), compile, and make the test fail on one of its
own checks. Run from the repository root (Makefile.vmu-native-toy-suite,
native-gd-sound-mutation-check). Host models only.
"""
import argparse
import concurrent.futures
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = "src/loader/native_gd_sound.c"
HEADER = "include/kui/native_gd_sound.h"
TEST = ROOT / "tests/test_native_gd_sound.c"
SERVICE = ROOT / "src/core/retail_gd.c"
FLAGS = ["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
         "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
         "-DKUI_NATIVE_GD_SOUND_READ=1", "-DKUI_RETAIL_GD_ASYNC=1", "-DKUI_NATIVE_GD_SOUND_HOST_TEST=1"]

SPAN_A = "!(offset < KUI_NATIVE_GD_SOUND_REFUSED_A_END && KUI_NATIVE_GD_SOUND_REFUSED_A_BEGIN < end)"
SPAN_B = "!(offset < KUI_NATIVE_GD_SOUND_REFUSED_B_END && KUI_NATIVE_GD_SOUND_REFUSED_B_BEGIN < end)"
# (name, file, old text(s), new text(s))
MUTATIONS = [
    ("1 no check of the AUDIO64 span", SOURCE, SPAN_A, "true"),
    ("2 no check of the MANATEE span", SOURCE, SPAN_B, "true"),
    ("3a each span's end taken as inclusive", SOURCE,
     ("offset < KUI_NATIVE_GD_SOUND_REFUSED_A_END", "offset < KUI_NATIVE_GD_SOUND_REFUSED_B_END"),
     ("offset <= KUI_NATIVE_GD_SOUND_REFUSED_A_END", "offset <= KUI_NATIVE_GD_SOUND_REFUSED_B_END")),
    ("3b each span one word short", HEADER,
     ("REFUSED_A_END UINT32_C(0x10000)", "REFUSED_B_END UINT32_C(0x18000)"),
     ("REFUSED_A_END UINT32_C(0xfffc)", "REFUSED_B_END UINT32_C(0x17ffc)")),
    ("4 GETSCD admitted", SOURCE,
     "    else if(access == (int)KUI_NATIVE_GD_SOUND_PIO) align = 4u;\n",
     "    else if(access == (int)KUI_NATIVE_GD_SOUND_PIO) align = 4u;\n"
     "    else if(access == (int)KUI_NATIVE_GD_SOUND_GETSCD) align = 1u;\n"),
    ("5 DMA with 4-byte alignment", SOURCE, "align = 32u;", "align = 4u;"),
    ("6 no recheck at the write", SOURCE,
     "        sound_stop(KUI_NATIVE_GD_SOUND_STOP | KUI_NATIVE_GD_SOUND_RECHECK, address);", "        (void)0;"),
    ("7a no FIFO wait", SOURCE,
     "if(!(at & (KUI_NATIVE_GD_SOUND_BURST * 4u - 1u)) && !fifo_empty())",
     "if(0 && !fifo_empty())"),
    ("7b bursts of 9", SOURCE,
     "if(!(at & (KUI_NATIVE_GD_SOUND_BURST * 4u - 1u)) && !fifo_empty())",
     "if(!(at % 36u) && !fifo_empty())"),
    ("8 no G2 DMA check", SOURCE,
     "for(uint32_t polls = 0; !g2_dma_idle();)", "for(uint32_t polls = 0; 0 && !g2_dma_idle();)"),
    ("9 SR not restored", SOURCE,
     "    sr_write(sr);\n    return (uint8_t *)context;", "    return (uint8_t *)context;"),
    ("10 NULL returned after a write", SOURCE,
     "    sr_write(sr);\n    return (uint8_t *)context;", "    sr_write(sr);\n    return 0;"),
    ("11 the last word not written", SOURCE,
     "for(uint32_t at = 0; at < bytes; at += 4u)", "for(uint32_t at = 0; at + 4u < bytes; at += 4u)"),
    ("12 (b) left out: the write lands at 8C830040", HEADER,
     "(((destination) & UINT32_C(0x1fffffff)) | UINT32_C(0x80000000))",
     "(((destination) & UINT32_C(0x00ffffff)) | UINT32_C(0x8c000000))"),
    ("13 (c) left out: the map sees the old context", HEADER,
     "#define KUI_NATIVE_GD_SOUND_PIECE(source, context) ((void *)(uintptr_t)(source))",
     "#define KUI_NATIVE_GD_SOUND_PIECE(source, context) (context)"),
    ("14 sound writes chained to the resident", SOURCE,
     "if(access != 1 || !sound_form(address)) return RESIDENT_MAP", "if(1) return RESIDENT_MAP"),
]


def run(index, work):
    """index -1 is the unchanged copy."""
    texts = {SOURCE: (ROOT / SOURCE).read_text(), HEADER: (ROOT / HEADER).read_text()}
    if index >= 0:
        name, where, old, new = MUTATIONS[index]
        text = texts[where]
        for o, n in zip(*((old, new) if isinstance(old, tuple) else ((old,), (new,)))):
            if text.count(o) != 1:
                return index, "not applied (%d matches)" % text.count(o)
            text = text.replace(o, n)
        texts[where] = text
    directory = Path(work) / ("m%03d" % (index + 1))
    (directory / "include/kui").mkdir(parents=True, exist_ok=True)
    (directory / "src").mkdir(parents=True, exist_ok=True)
    source = directory / "src/native_gd_sound.c"
    source.write_text(texts[SOURCE])
    (directory / "include/kui/native_gd_sound.h").write_text(texts[HEADER])
    binary = directory / "test"
    built = subprocess.run([os.environ.get("HOST_CC", "cc")] + FLAGS +
                           ["-I" + str(directory / "include"), "-Iinclude", "-Isrc/loader",
                            str(TEST), str(source), str(SERVICE), "-o", str(binary)],
                           cwd=ROOT, capture_output=True, text=True)
    if built.returncode:
        (directory / "log.txt").write_text(built.stdout + built.stderr)
        return index, "did not build"
    try:
        result = subprocess.run([str(binary)], cwd=ROOT, capture_output=True, text=True, timeout=600,
                                env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
    except subprocess.TimeoutExpired:
        return index, "did not end"
    log = result.stdout + result.stderr
    (directory / "log.txt").write_text(log)
    if result.returncode == 0:
        return index, "passed" if index < 0 else "SURVIVED"
    if index < 0:
        return index, "FAILED"
    if "test_native_gd_sound.c:" in log or "AddressSanitizer" in log or "runtime error" in log:
        return index, "caught"
    return index, "failed otherwise"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    parser.add_argument("--work")
    args = parser.parse_args()
    assert len(MUTATIONS) == 16
    with tempfile.TemporaryDirectory(dir=args.work) as work:
        index, outcome = run(-1, work)
        print("unchanged copy:", outcome)
        if outcome != "passed":
            return 1
        bad = 0
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            for index, outcome in pool.map(lambda i: run(i, work), range(len(MUTATIONS))):
                print("%-50s %s" % (MUTATIONS[index][0], outcome))
                bad += outcome != "caught"
    print("%d of %d mutations caught" % (len(MUTATIONS) - bad, len(MUTATIONS)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
