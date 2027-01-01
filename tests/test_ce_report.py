#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The saved report of the Windows CE CD music modules (KUI_CE_REPORT_SAVE):
both halves on card models, for each kind of module, and the tools' reading
of the file they leave."""
import os
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import toy_survey  # noqa: E402

COMMON = ["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "include"),
          "-I" + str(ROOT / "src/loader"), "-I" + str(ROOT / "src")]
READER = ["-DKUI_RETAIL_CE=1", "-DKUI_RETAIL_ASYNC=1", "-DKUI_ARMADA_CE_EXCERPT=1", "-DKUI_ARMADA_CE_STREAM=1",
          "-DKUI_ARMADA_CE_STREAM_RUNS=1", "-DKUI_ARMADA_CE_STREAM_REPORT=1"]
KINDS = {"World Party": ["-DKUI_WINCE_CDDA_WWP=1"], "Armageddon": ["-DKUI_WINCE_CDDA_WORMS=1"],
         "no DirectSound": ["-DKUI_WINCE_CDDA_BAM4=1", "-DKUI_ARMADA_CE_STREAM_MANATEE=1",
                            "-DKUI_WINCE_CDDA_BAM4_KERNEL=KUI_WINCE_CDDA_BAM4_KERNEL_SUPER_RUNABOUT"], "Armada": []}


def main():
    cc = shlex.split(os.environ.get("HOST_CC", "cc"))
    core = [str(ROOT / "src/core" / n) for n in ("toy_survey.c", "retail_image.c", "data.c", "wce_probe_fat.c")]
    with tempfile.TemporaryDirectory() as scratch:
        base = Path(scratch)
        left = base / "STREAM.TXT"
        for kind, flags in KINDS.items():
            # Text addresses are 32-bit words in the page's record: no PIE, as the player's test.
            subprocess.run([*cc, *COMMON, *READER, *flags, "-fsanitize=undefined", "-fno-sanitize-recover=all",
                            "-fno-pie", "-no-pie", str(ROOT / "tests/test_ce_report.c"),
                            str(ROOT / "src/loader/sd_reader.c"), str(ROOT / "src/dreamcast/sci_sd_storage.c"), *core,
                            "-o", str(base / "reader")], check=True)
            subprocess.run([str(base / "reader"), str(left)], check=True)
            found = toy_survey.read_file(left.read_bytes())
            states = [entry["state"] for entry in found["entries"]]
            assert states == ["empty", "report saved", "empty"], (kind, states)
            assert found["entries"][1]["launch"]["bootfile"] == "0WINCEOS.BIN"
        said = subprocess.run([sys.executable, "-I", str(ROOT / "tools/toy_cdda_report.py"), str(left)], check=True,
                              stdout=subprocess.PIPE, text=True).stdout
        for line in ("   G: music commands 1; bind status 2; source bytes 3; gaps 4; worker status 5\n",
                     "   D: read steps 6699; sectors the game read 74565; ", "   R: card blocks 298261; ",
                     "   last gap, U: ms 0; bytes ready 1; "):
            assert line in said, said
        # The hold seen from Windows CE's timer (KUI_CE_REPORT_TICK), and the rows of that build.
        for name, source in (("tick", "test_ce_report_tick.c"), ("tick-save", "test_ce_report.c")):
            subprocess.run([*cc, *COMMON, *READER, *KINDS["World Party"], "-DKUI_CE_REPORT_TICK=1", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-fno-pie", "-no-pie", str(ROOT / "tests" / source),
                            str(ROOT / "src/loader/sd_reader.c"), str(ROOT / "src/dreamcast/sci_sd_storage.c"), *core,
                            "-o", str(base / name)], check=True)
            subprocess.run([str(base / name)], check=True)
        # The stage's half needs FatFs with its formatter.
        fatfs = ROOT / ".deps/fatfs/source"
        fatfs = fatfs if fatfs.is_dir() else ROOT / "fatfs/source"
        config = (ROOT / "config/ffconf.h").read_text()
        marker = "#define FF_USE_MKFS 0"
        assert config.count(marker) == 1
        header = base / "report-ffconf.h"
        header.write_text(config.replace(marker, "#define FF_USE_MKFS 1"))
        subprocess.run([*cc, *COMMON, "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-include", str(header),
                        "-I" + str(fatfs), '-DKUI_BUILD_ID="0123456789ab"', "-DKUI_RETAIL_EXTENDED_MAP=1",
                        str(ROOT / "tests/test_ce_report_stage.c"), str(ROOT / "src/core/retail_image.c"),
                        str(ROOT / "src/core/data.c"), str(fatfs / "ff.c"), str(fatfs / "ffunicode.c"),
                        "-o", str(base / "stage")], check=True)
        subprocess.run([str(base / "stage")], check=True, env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})
    print("PASS WinCE CD music saved report: every kind of module, and the tools' reading")


if __name__ == "__main__":
    main()
