#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make a standalone SCI2 bench for a spare card and the existing K-UI CD."""
import argparse
from datetime import datetime
from hashlib import sha256
import json
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile
from zoneinfo import ZoneInfo

from runtime_package import envelope, flatten_elf, verify

ROOT = Path(__file__).resolve().parents[1]
ALIASES = ("KUI/boot.kui", "KUI/runtime.kui")
SAMPLE = "KUI/SCI2/SAMPLE.BIN"

# Check the unzipped bytes with the bootstrap's own predicates. The SCI
# handoff must be applied to a private copy only, after checking its CRC.
CHECK = r"""
#include "kui/boot_image.h"
#include "kui/storage_policy.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    static uint8_t image[KUI_RUNTIME_HEADER_BYTES + KUI_RUNTIME_MAX_BYTES];
    struct kui_runtime_info info;
    size_t size = fread(image, 1, sizeof(image), stdin);
    uint8_t *payload = image + KUI_RUNTIME_HEADER_BYTES;
    enum kui_boot_mode mode = kui_boot_autostart_mode(false);
    if (argc != 3 || ferror(stdin) || getchar() != EOF ||
        strcmp(kui_boot_image_mode_path(mode, 0), argv[1]) ||
        strcmp(kui_boot_image_mode_path(mode, 1), argv[2]) ||
        kui_runtime_header(image, size, &info) != KUI_RUNTIME_OK ||
        kui_crc32(0, payload, info.payload_bytes) != info.crc32)
        return 1;
    if (!kui_storage_patch_boot(payload, info.payload_bytes, KUI_STORAGE_SCI)) {
        fputs("Expected exactly one unpatched SCI boot marker\n", stderr);
        return 1;
    }
    return 0;
}
"""


def check_boot(image, directory):
    checker = directory / "check"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-ffunction-sections", "-Wl,--gc-sections", "-Iinclude", "-Ifatfs/source",
                    "src/core/boot_image.c", "src/core/runtime_image.c", "src/core/data.c",
                    "src/core/storage_policy.c", "-x", "c", "-", "-o", checker],
                   cwd=ROOT, input=CHECK, text=True, check=True)
    subprocess.run([checker, *("0:/" + name for name in ALIASES)], input=image, check=True)


def sample():
    data = bytearray(1024 * 1024)
    for i in range(len(data) // 4):
        struct.pack_into("<I", data, 4 * i, ((i + 1) * 0x9e3779b1) & 0xffffffff)
    return bytes(data)


def instructions(build):
    return f"""K-UI SCI2 by TacitusVox | experimental build {build}
SCI2 adaptive gap test with automatic TXT capture.

1. Use the spare FAT32 card from the first test. Keep your regular
   K-UI and games card aside. The benchmark replaces both GUI files.
2. On a prepared SCI2 card replace only KUI/boot.kui and KUI/runtime.kui.
   Keep KUI/SCI2/SAMPLE.BIN and your old reports. On an empty spare card
   extract the whole ZIP to the root. The 1 MiB sample must be contiguous.
3. With the Dreamcast off, fit the test card in the SCI adapter, remove
   other storage adapters and insert the existing K-UI boot CD. Cold boot.
4. Confirm Gap test and build {build}. No buttons needed. Wait through
   72 passes until Saved and a filename appear. Power off before removing
   the card. Send that one TXT from KUI/SCI2. With FAT32-0001.TXT already
   present this will normally be FAT32-0002.TXT. No exFAT run is needed.

Reading the results

The driver learns the gap between SD frames on each card. For 4 to 7 fill
bytes it allows more room per frame in the same buffers. EndCap is the burst
limit after learning. DMA_retry counts two-block rereads of a truncated last
frame. Check Recovery_PIO for blocks that needed programmed reads. Planned
one-block tails are counted separately. All retries are timed and CRC checked.

Each cap is the maximum number of 512-byte payload blocks in one DMA burst.
0 is the existing K-UI synchronous reader. 128 repeats the full SCI2 control.
30 fits the 32 KiB ring space but exceeds the background DMA segment limit.
15, 14 and 6 fit the 8192-byte segment limit. The benchmark reuses one pool
with two bounded slots per test. The reported workspace excludes the card,
port, stack, output buffer and instrumentation.

Seq and Step give sequential and scattered rates. Hold shows the percentage
of this run's full SCI2 sequential rate. Game is the data share of a synthetic
test alternating 6 KiB of game data with 1 KiB of audio. Compare audio_B/s
with 176400 and look at latency in the TXT. The benchmark uses raw sectors.
It does not run a game, play sound or change the installed CDDA reader.

A stopped test can still produce a useful report. Ignore .TMP files. If
the screen says No TXT, type that message and any STOP line. No photo needed.

The new card contains the files listed in INVENTORY.txt. Your regular card
and all its files stay untouched. No saved banks, selectors, updater or user
data are needed. KallistiOS and FatFs notices are in LICENSES/.
The SCI/SD baseline includes adaptations by K-UI contributors (2026) of
work by Ruslan Rostovtsev (2023, 2025), Lawrence Sebald (2012, 2013),
Paul Cercueil (2023, 2024), Megan Potter (2000-2002) and Falco Girgis (2023).
""".encode()


def package(elf, dist):
    stamp = json.loads(elf.with_suffix(".compile.json").read_text())
    binary = elf.read_bytes()
    build = stamp["commit"][:12]
    if sha256(binary).hexdigest() != stamp["elf_sha256"]:
        raise ValueError("ELF differs from its link record")
    payload, memory = flatten_elf(binary)
    if build.encode() not in payload:
        raise ValueError("Bench build label differs from its link record")
    image = envelope(payload, memory, build)
    info = verify(image)
    files = {name: image for name in ALIASES}
    files[SAMPLE] = sample()
    files["README.txt"] = instructions(build)
    files["LICENSE"] = (ROOT / "LICENSE").read_bytes()
    files["LICENSES/LICENSE.FatFs"] = (ROOT / "LICENSES/LICENSE.FatFs").read_bytes()
    files["LICENSES/LICENSE.KOS"] = (ROOT / "LICENSES/LICENSE.KOS").read_bytes()
    files["LICENSES/AUTHORS.KOS"] = (Path(os.environ["KOS_BASE"]) / "AUTHORS").read_bytes()
    lines = [f"Source revision {stamp['commit']}", f"Local changes at link time {stamp['source_dirty']}",
             f"Runtime CRC32 {info['crc32']} | payload {len(payload)} bytes | RAM {memory} bytes",
             "Keep previous SCI2 reports. Use a dedicated test card.",
             "Changed from 85a6c5b5798c: both GUI aliases, README.txt and this inventory.",
             "Unchanged: KUI/SCI2/SAMPLE.BIN and all license files.",
             "Package files (SHA-256, bytes, path) plus INVENTORY.txt"]
    lines.extend(f"{sha256(data).hexdigest()}  {len(data):8d}  {path}" for path, data in files.items())
    files["INVENTORY.txt"] = ("\n".join(lines) + "\n").encode()

    now = datetime.now(ZoneInfo("America/Chicago"))
    name = f"KUI-SCI2-Gaps-{now:%d%b%Y-%H%M%S-%Z}-{build}.zip"
    dist.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dist) as tmp:
        archive = Path(tmp) / name
        with ZipFile(archive, "w", ZIP_DEFLATED) as out:
            for path, data in files.items():
                out.writestr(path, data)
        with ZipFile(archive) as saved:
            if saved.namelist() != list(files) or any(saved.read(k) != v for k, v in files.items()):
                raise ValueError("ZIP differs from the staged manual copy")
            check_boot(saved.read(ALIASES[0]), Path(tmp).resolve())
        archive.rename(dist / name)
    print(lines[2])
    print(sha256((dist / name).read_bytes()).hexdigest(), dist / name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("dist", type=Path)
    args = parser.parse_args()
    package(args.elf, args.dist)
