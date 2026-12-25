#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The boot disc measuring job, run whole on the PC (tests/test_boot_measure.c)
with the image of the V4 boot disc in the drive: a normal run, every fault that
has its own answer, B at 60 moments and each buffer that may not fit."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import rebuild_boot_v3 as v3

TOOLS = ROOT / "resources/distribution/tools.kui"      # the V4 program and its card envelope
FAT = ROOT / ".deps/fatfs/source"
FLAGS = ("-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined "
         "-fno-omit-frame-pointer -fno-pie -no-pie").split()
SOURCES = """tests/test_boot_measure.c src/bootmeasure/measure.c src/bootmeasure/disc_table.c
    src/bootstage/stage1_load.c src/dreamcast/disc.c src/dreamcast/shell_font.c src/apps/boot_splash.c
    src/apps/splash_art.c src/core/command.c src/core/data.c src/core/drive_controls.c src/core/capture_plan.c
    src/core/diskio.c src/core/storage_probe.c src/core/storage_policy.c src/core/boot_volume.c
    src/core/runtime_image.c src/core/runtime_file.c third_party/miniz/miniz.c""".split()
CONSOLE = {   # the three console calls that have no stand-in header yet
    "kos/cache.h": "#include <arch/cache.h>\n#define dcache_purge_range arch_dcache_purge_range\n",
    "dc/sq.h": "#include <stddef.h>\nvoid sq_cpy(void *,const void *,size_t);\nvoid sq_wait(void);\n",
    "dc/video.h": "void vid_empty(void);\n",
    "dc/spu.h": "#include <stddef.h>\n#include <stdint.h>\n#define SPU_RAM_SIZE (2u<<20)\n"
                "void spu_disable(void);\nint spu_init(void);\nvoid spu_memset_sq(uintptr_t,uint32_t,size_t);\n",
}


def build(work):
    for name, text in CONSOLE.items():
        path = work / "console" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    main = (ROOT / "src/dreamcast/main.c").read_text()
    job = re.findall(r"^static void measure_operation\(void\) \{\n.*?^\}\n", main, re.M | re.S)
    assert len(job) == 1
    (work / "measure_operation.inc").write_text(job[0])
    config = (ROOT / "config/ffconf.h").read_text()
    (work / "formatter.h").write_text(config.replace("#define FF_USE_MKFS 0", "#define FF_USE_MKFS 1"))
    cc = os.environ.get("CC", "cc")
    fat = [str(FAT / "ff.c"), str(FAT / "ffunicode.c")]
    commands = [
        [cc, *FLAGS, "-Iinclude", f"-I{FAT}", "-include", str(work / "formatter.h"),
         "tests/format_fatfs_fixture.c", *fat, "-o", str(work / "format")],
        [cc, *FLAGS, f"-I{work}", f"-I{work / 'console'}", "-Iinclude", f"-I{FAT}", "-Itests/stubs",
         "-Isrc/dreamcast", "-Isrc/experimental/sci2", "-Ithird_party/miniz",
         "-Ifirmware/kui-wifi/components/kwlink/include", "-DKUI_MEASURE_PROGRAM=1", "-DKUI_BOOT_V4=1",
         "-DKUI_SCI2_BOOT=1", "-DKUI_BOOT_READONLY=0", "-DMINIZ_NO_ARCHIVE_APIS", "-DMINIZ_NO_STDIO",
         "-DMINIZ_NO_TIME", "-DMINIZ_NO_ZLIB_APIS", "-DMINIZ_NO_MALLOC", *SOURCES, *fat,
         "-Wl,--wrap=aligned_alloc", "-o", str(work / "job")],
    ]
    with ThreadPoolExecutor() as pool:
        for done in pool.map(lambda c: subprocess.run(c, cwd=ROOT, capture_output=True, text=True), commands):
            assert not done.returncode, done.stderr[-4000:]


def main():
    with tempfile.TemporaryDirectory(prefix="kui-boot-measure-") as directory:
        work = Path(directory)
        build(work)
        environment = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0", "UBSAN_OPTIONS": "halt_on_error=1"}

        def call(*arguments):
            done = subprocess.run([str(a) for a in arguments], cwd=work, env=environment,
                                  capture_output=True, text=True)
            assert not done.returncode, (arguments, done.stdout[-3000:], done.stderr[-3000:])
            return done.stdout

        track, stage1, _ = v3.template()
        report = v3.build(track, stage1, TOOLS.read_bytes()[64:], work / "disc.cdi")
        copies = v3.disc.CdiDataTrack((work / "disc.cdi").read_bytes(), v3.START).files()
        copies = [copies[name][0] + 150 for name in v3.disc.COPY_NAMES]
        for name, kind, content in (("fat32", "fat32", "good"), ("exfat", "exfat", "good"),
                                    ("damaged", "exfat", "damaged"), ("empty", "fat32", "empty")):
            call(work / "format", kind, name)
            call(work / "job", "seed", name, TOOLS, content)

        def run(case="", number=0, card="exfat"):
            log, page = call(work / "job", "run", card, "disc.cdi", track.base, copies[1], case, number).split(
                "--- closing page ---\n")
            return log, page

        def expect(result, reports, *texts):
            log, page = result
            assert f"--- {reports} reports" in page, page
            for text in texts:
                assert text in page, (text, page)
            return page

        NORMAL = ("Copy 1 MiB: today ", "Check 1 MiB: K-UI ", "Unpack a picture: ", "Clear: sound 2 MiB 54.3",
                  "Load K-UI: today ", "MEASURING FINISHED.")
        START = "Start: main 888.8, picture 888.8, stop at rest 888.8, VMU 888.8 ms"
        SAVED = "Saved: /KUI/probes/p0002/diagnostics.txt"
        AGAIN = "Saved without the CD part. Please photograph this page."
        for card in ("fat32", "exfat"):
            result = run(card=card)
            page = expect(result, 2, START, SAVED, *NORMAL)
            assert "WRONG" not in page and "FAILED" not in page
            speeds = re.findall(r"CD copy (\d): (\d+) KiB/s, read (\d+)\.\d, check \d+\.\d ms, no errors", page)
            assert [s[0] for s in speeds] == ["1", "2", "3"], page
            # 1 ms a sector, 300 ms for the way to a copy: the way is in the time, not in the speed.
            # The first copy follows the starter on the disc, so there is no way to it.
            assert all(1900 < int(s[1]) <= 2000 for s in speeds) and 500 < int(speeds[0][2]) < 560, speeds
            assert all(800 < int(s[2]) < 860 for s in speeds[1:]), speeds
            assert result[0].count("  its first command, the way there included: 316.") == 2
            assert result[0].count("  then the search for the card record ") == 2
            assert f"{report['bootstrap_bytes']} bytes, 3 copies at {copies[0]}, {copies[1]}, {copies[2]}" in result[0]
            assert result[0].count("(boot disc measuring, first part: complete)") == 1
            assert result[0].count("(boot disc measuring: complete)") == 1
        print(page)
        total = int(re.search(r"(\d+) us$", page.strip()).group(1))

        cases = {
            "open": (2, SAVED, "CD not measured: the lid is open", *NORMAL),
            "nodisc": (2, SAVED, "CD not measured: no disc in the drive", *NORMAL),
            "gdrom": (2, SAVED, "CD not measured: this is not a CD", *NORMAL),
            "music": (2, SAVED, "CD not measured: no data on it", *NORMAL),
            "mode": (2, SAVED, "CD not measured: its sectors were refused", *NORMAL),
            "othercd": (2, SAVED, "CD not measured: no file system on it", *NORMAL),
            "scratch": (2, SAVED, "ms, UNREADABLE", "CD copy 3", "ms, no errors", *NORMAL),
            "dust": (2, SAVED, "ms, MENDED", "ms, no errors", *NORMAL),
            "silent": (2, SAVED, "ms, DAMAGED", "ms, no errors", *NORMAL),
            "hang": (1, AGAIN, "stop 0.0, again 0.0 ms FAILED", "MEASURING FINISHED."),
            "cardopen": (2, "Load K-UI: not measured, the log says why", "CD copy 3"),
            "cardread": (2, "Load K-UI: not measured, the log says why", "CD copy 3"),
            "cardhalt": (0, "Load K-UI: not measured, the log says why", "NOT SAVED. Please photograph this page."),
            "nosave": (0, "CD copy 3", "NOT SAVED. Please photograph this page."),
        }
        with ThreadPoolExecutor() as pool:
            for case, result in zip(cases, pool.map(run, cases)):
                expect(result, *cases[case])
            for card in ("damaged", "empty"):
                expect(run(card=card), 2, "Load K-UI: not measured, the log says why", "CD copy 3")
            # Each big buffer in turn does not fit: that part says so, the rest goes on.
            for number, result in enumerate(pool.map(lambda n: run("room", n), range(1, 9)), 1):
                page = expect(result, 2, SAVED, "MEASURING FINISHED.")
                assert "no room" in page or "Load K-UI: not measured" in page, (number, page)
            seen = set()
            for log, page in pool.map(lambda n: run("stop", 1 + total * n // 60), range(60)):
                saved = int(re.search(r"--- (\d) reports", page).group(1))
                seen.add(saved)
                expect((log, page), saved, SAVED if saved == 2 else "STOPPED. Open Card tools again to repeat it.")
            assert seen >= {0, 1}, seen
        print(f"PASS boot disc measuring: 2 card formats, {len(cases) + 2} faults, 8 missing buffers, 60 stops")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("This test requires Python assertions")
    main()
