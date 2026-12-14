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
Separate feature/kui-sci-driver branch only. This runs a standalone read test.

1. Use an empty spare FAT32 or exFAT SD card. Keep your regular K-UI card
   aside. If asked to replace a file, cancel and use an empty card.
2. Extract the entire ZIP to the card root. Check for /KUI/boot.kui,
   /KUI/runtime.kui and /KUI/SCI2/SAMPLE.BIN. The sample must occupy a
   single contiguous 1 MiB extent. If the test reports fragmentation,
   extract the original ZIP onto another empty spare card.
3. With the Dreamcast powered off, fit the spare card to the SCI adapter,
   remove other storage adapters and insert your existing K-UI boot CD.
   Cold boot from the CD. The test starts automatically. No buttons needed.
4. Confirm SCI and build {build} on screen. Photograph the entire final
   screen, including any errors. It stays visible until you switch off.
   Power off before removing the spare card or restoring your regular card.

The new card contains the files listed in INVENTORY.txt. Your regular card
and all its files stay untouched. No saved banks, selectors, updater or user
data are needed. KallistiOS credits and license terms are in LICENSES/.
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
    files["LICENSES/LICENSE.KOS"] = (ROOT / "LICENSES/LICENSE.KOS").read_bytes()
    files["LICENSES/AUTHORS.KOS"] = (Path(os.environ["KOS_BASE"]) / "AUTHORS").read_bytes()
    lines = [f"Source revision {stamp['commit']}", f"Local changes at link time {stamp['source_dirty']}",
             f"Runtime CRC32 {info['crc32']} | payload {len(payload)} bytes | RAM {memory} bytes",
             "Retained on spare card: none. Regular card: all files retained.",
             "Added files (SHA-256, bytes, path) plus INVENTORY.txt"]
    lines.extend(f"{sha256(data).hexdigest()}  {len(data):8d}  {path}" for path, data in files.items())
    files["INVENTORY.txt"] = ("\n".join(lines) + "\n").encode()

    now = datetime.now(ZoneInfo("America/Chicago"))
    name = f"KUI-SCI2-{now:%d%b%Y-%H%M%S-%Z}-{build}.zip"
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
