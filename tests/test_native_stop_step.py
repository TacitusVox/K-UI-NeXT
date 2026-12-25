#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-deep-fighter-diag-a-spec.md 7: the stop step switch's guards.

guards CC FLAGS...
    Preprocessing src/loader/retail_async.c with the standalone's resident
    flags and KUI_NATIVE_STOP_STEP=1 succeeds; with each configuration that
    include/kui/native_stop_step.h excludes (spec 5.1) it stops with the
    switch's #error; a value other than 0 or 1 is refused.

The STEP cases themselves are tests/test_native_stop_step.c (the card/SCI/DMA
model) and the page is tools/check_native_stop_step_page.py (the SH model).
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = "src/loader/retail_async.c"
MESSAGE = "The stop step page is for the standalone native reader only"
# (name, -D prefixes dropped from the flags, flags added)
EXCLUDED = (
    ("no KUI_RETAIL_ASYNC", ["-DKUI_RETAIL_ASYNC="], []),
    ("no KUI_RETAIL_GD_ASYNC", ["-DKUI_RETAIL_GD_ASYNC="], []),
    ("Windows CE", [], ["-DKUI_RETAIL_CE=1"]),
    ("no standalone reader", ["-DKUI_NATIVE_STANDALONE_READER="], []),
    ("not structural", ["-DKUI_NATIVE_STANDALONE_STRUCTURAL="], []),
    ("64-slot map", ["-DKUI_NATIVE_STANDALONE_MAP128="], []),
    ("no stream report", ["-DKUI_NATIVE_STREAM_REPORT="], []),
    ("VMU background", [], ["-DKUI_VMU_NATIVE_BACKGROUND=1"]),
    ("standalone foreground", [], ["-DKUI_NATIVE_STANDALONE_FOREGROUND=1"]),
    ("RAM map", [], ["-DKUI_NATIVE_RAM_MAP=1"]),
    ("OCRAM bootstrap", [], ["-DKUI_NATIVE_OCRAM_BOOTSTRAP=1"]),
    ("Toy test build", [], ["-DKUI_TOY_TEST_BUILD=1"]),
    ("GD DMA stream", [], ["-DKUI_NATIVE_GD_DMA_STREAM=1"]),
    ("GD legacy stream", [], ["-DKUI_NATIVE_GD_LEGACY_STREAM=1"]),
    ("GD VRAM DMA", [], ["-DKUI_NATIVE_GD_VRAM_DMA=1"]),
    ("GD rejection details", [], ["-DKUI_RETAIL_GD_REJECTION_DETAILS=1"]),
    ("GD sound read", [], ["-DKUI_NATIVE_GD_SOUND_READ=1"]),
)


def preprocess(cc, flags):
    run = subprocess.run([cc, "-E", *flags, SOURCE, "-o", "/dev/null"], cwd=ROOT, capture_output=True, text=True)
    return run.returncode, run.stderr


def guards(cc, flags):
    flags = [f for f in flags if f.startswith(("-D", "-I", "-std", "-m")) and not f.startswith("-DKUI_NATIVE_STOP_STEP=")]
    on = flags + ["-DKUI_NATIVE_STOP_STEP=1"]
    for need in ("-DKUI_NATIVE_STANDALONE_MAP128=1", "-DKUI_NATIVE_STREAM_REPORT=1", "-DKUI_RETAIL_ASYNC=1"):
        assert need in on, f"the flags given are not the diag build's resident flags ({need} missing)"
    rc, err = preprocess(cc, on)
    assert rc == 0, f"the standalone's flags with the switch do not preprocess:\n{err}"
    print("PASS the standalone's resident flags with the switch preprocess")
    rc, err = preprocess(cc, flags + ["-DKUI_NATIVE_STOP_STEP=2"])
    assert rc and "KUI_NATIVE_STOP_STEP must be 0 or 1" in err, err
    print("PASS a switch value of 2 is refused")
    for name, drop, add in EXCLUDED:
        trial = [f for f in on if not any(f.startswith(d) for d in drop)] + add
        assert trial != on, name
        rc, err = preprocess(cc, trial)
        assert rc and MESSAGE in err, f"{name}: no #error\n{err[-2000:]}"
        print(f"PASS {name}: stopped by the switch's #error")
    print(f"guards: {len(EXCLUDED)} excluded configurations refused")


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "guards":
        guards(sys.argv[2], sys.argv[3:])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
