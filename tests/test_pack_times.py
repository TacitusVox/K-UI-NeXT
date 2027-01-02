#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The compressed sector timing program (src/packtime): its codecs on the PC
and, where an SH-4 compiler and emulator are installed, the console's own
unpackers with the same answers to the same damaged blocks; then the whole job
on FAT32 and exFAT cards made here."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FAT = ROOT / ".deps/fatfs/source"
CODECS = ["src/packtime/lz4_sector.c", "src/packtime/lzo_sector.c", "src/packtime/zx_sector.c",
          "third_party/minilzo/minilzo.c"]
COMMON = ["-std=c11", "-g", "-Wall", "-Wextra", "-Iinclude", "-Isrc/packtime", "-Ithird_party/minilzo", "-DLZO_CFG_NO_UNALIGNED=1"]
CHECKS = ["-O1", "-Werror", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
JOB = """tests/test_pack_times.c src/packtime/pack_time.c src/dreamcast/shell_font.c src/core/data.c
    src/core/diskio.c src/core/storage_probe.c src/core/boot_volume.c""".split()
SYNC = b"\0" + b"\xff" * 10 + b"\0"


def call(*command, cwd=ROOT):
    done = subprocess.run([str(c) for c in command], cwd=cwd, capture_output=True, text=True,
                          env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0", "UBSAN_OPTIONS": "halt_on_error=1"})
    assert not done.returncode, (command, done.stdout[-3000:], done.stderr[-3000:])
    return done.stdout


def card(work, kind, files):
    """A card with these files, put there by the system's own tools."""
    image, tree = work / f"{kind}.img", work / f"{kind}-files"
    with image.open("wb") as stream:
        stream.truncate(64 << 20)
    for name, content in files.items():
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_bytes(content)
    call("mkfs.fat", "-F", "32", image)
    for top in sorted(tree.iterdir()):
        call("mcopy", "-s", "-i", image, top, "::/")
    return image


def main():
    main_c = (ROOT / "src/dreamcast/main.c").read_text()
    job = re.findall(r"^static void measure_operation\(void\) \{\n.*?^\}\n", main_c, re.M | re.S)
    assert len(job) == 1
    cc = os.environ.get("CC", "cc")
    with tempfile.TemporaryDirectory(prefix="kui-pack-times-") as directory:
        work = Path(directory)
        (work / "measure_operation.inc").write_text(job[0])
        builds = [
            [cc, *COMMON, *CHECKS, "tests/test_sector_codecs.c", *CODECS, "-o", work / "codecs"],
            [cc, *COMMON, *CHECKS, f"-I{work}", f"-I{FAT}", "-Itests/stubs", "-Isrc/dreamcast",
             "-Isrc/experimental/sci2", "-Ifirmware/kui-wifi/components/kwlink/include", "-DKUI_MEASURE_PROGRAM=1",
             "-DKUI_PACK_TIMES=1", "-DKUI_SCI2_BOOT=1", "-DKUI_BOOT_READONLY=0", *JOB, *CODECS,
             FAT / "ff.c", FAT / "ffunicode.c", "-Wl,--wrap=aligned_alloc", "-o", work / "job"],
        ]
        cross, emulator = shutil.which("sh4-linux-gnu-gcc"), shutil.which("qemu-sh4")
        if cross and emulator:
            builds.append([cross, *COMMON, "-O2", "-static", "-Wl,-z,noexecstack", "-DKUI_ZX_LINUX_TEST", "tests/test_sector_codecs.c", *CODECS,
                           "src/packtime/zx_sector_sh4.S", "-o", work / "codecs-sh4"])
        with ThreadPoolExecutor() as pool:
            list(pool.map(lambda c: call(*c), builds))

        # Program code and text stand in for a game. Never game data here.
        sample = (ROOT / "src/dreamcast/main.c").read_bytes() + (ROOT / "src/core/shell.c").read_bytes()
        (work / "sample.bin").write_bytes(sample[:400 * 2048])
        pc = call(work / "codecs", work / "sample.bin")
        if cross and emulator:
            assert call(emulator, work / "codecs-sh4", work / "sample.bin") == pc
            print("PASS the console's unpackers give the PC's answers, damaged blocks included")
        print("PASS sector codecs:", "; ".join(pc.splitlines()))

        noise = random.Random(7)
        data = [(sample * 3)[i * 2048:(i + 1) * 2048] for i in range(1400)]
        raw = b"".join(SYNC + bytes((0, 0, i % 75, 1)) + d + bytes(288) for i, d in enumerate(data))
        form1 = b"".join(SYNC + bytes((0, 0, i % 75, 2)) + bytes(8) + d + bytes(280) for i, d in enumerate(data))
        music = noise.randbytes(3 << 20)
        full = {"Games/Mono/track01.bin": raw[:2352 * 500], "Games/Mono/track03.bin": raw,
                "Games/A/Second/disc.iso": b"".join(data), "Games/A/Second/track02.raw": music,
                "Games/Music only/track02.bin": music, "Games/Third/track03.bin": form1,
                "Games/notes.txt": b"x" * 2000000,
                "Games/Cooked/track03.bin": b"SEGA SEGAKATANA " + b"".join(data)[16:]}
        cards = {"games": card(work, "games", full),
                 "none": card(work, "none", {"KUI/runtime.kui": b"".join(data)}),
                 "empty": card(work, "empty", {"KUI/settings.bin": b"1"})}
        seven = work / "exfat.img"
        with seven.open("wb") as stream:
            stream.truncate(64 << 20)
        call("mkfs.exfat", seven)
        cards["exfat"] = seven

        def run(name, fault="", number=0):
            log, page = call(work / "job", cards[name], fault, number).split("--- closing page ---\n")
            return log, page

        log, page = run("games")
        assert "Sectors from 3 of the 5 games in /Games" in page, page
        assert re.search(r"\d+ sectors, all came out right\. Damaged blocks were all caught\.", page), page
        assert "FINISHED." in page and "--- 1 reports" in page and "complete)" in log
        for name in ("LZ4", "LZO", "LZO unchecked", "ZX0 type"):
            assert re.search(rf"^{name}: unpack \d+\.\d us, slowest \d+, size \.\d{{3}}$", page, re.M), page
        assert not re.search("Mono|Second|Third|Cooked", log + page), "a game's name in the log"
        log, page = run("none")
        assert "No game image in /Games" in page and "all came out right" in page
        for name in ("empty", "exfat"):
            log, page = run(name)
            assert "incomplete)" in log and "FINISHED." in page
        for fault, text in (("room", "no room"), ("cardopen", "did not open"), ("nosave", "photograph")):
            assert text in run("games", fault)[1]
        log, page = run("games", "cardread")
        assert "the card did not read" in log and "incomplete)" in log
        stops = [3000 + 211000 * i for i in range(30)]
        with ThreadPoolExecutor() as pool:
            for log, page in pool.map(lambda at: run("games", "stop", at), stops):
                assert "STOPPED." in page or "FINISHED." in page
        print("PASS timing job: three of five games, raw, cooked and mode 2 tracks, no game, no card, B, read fault")


if __name__ == "__main__":
    main()
