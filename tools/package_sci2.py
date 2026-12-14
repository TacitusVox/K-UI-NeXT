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


def instructions(build, write):
    heading = f"K-UI SCI2 by Michael Goers (TacitusVox) | experimental build {build}\n"
    if write:
        body = f"""SCI2 Poll alignment write benchmark with automatic TXT capture.

Use only a spare SCI test card with no irreplaceable files. This diagnostic
performs real SD writes. Keep the regular K-UI and games card aside.

1. Use the same spare exFAT card as the last write test. Allow 4 MiB free
   with room for a contiguous 2.13 MiB temporary file and the TXT.
2. On a prepared card replace only KUI/boot.kui and KUI/runtime.kui.
   Keep KUI/SCI2/SAMPLE.BIN and the earlier reports. On an empty spare
   card extract this ZIP to the root. The sample must be contiguous.
3. With the Dreamcast off, insert the SCI adapter and test card, disconnect
   other storage adapters and cold boot with the existing K-UI CD.
4. Check for Poll alignment and build {build}. No buttons needed. Let the
   single and multi-block checks and 16 timed passes finish. Keep power
   on until Saved or No TXT. Power off before removing the card.
5. Send the new TXT in KUI/SCI2, normally EXFAT-0007.TXT if you kept the
   earlier six. If you see No TXT, type the STOP and pass lines.
   No photo or FAT32 test is needed.

The existing K-UI driver checks the sample and creates a new numbered
TXnnnn.BIN. The test overwrites only its 2 MiB interior. The reference
driver remounts and verifies the entire file after each pass, then removes
it after the final successful check. An interrupted run may leave that
file behind. Existing scratch files and reports are never reused.
A failed write, uncertain port or failed readback prevents further writes,
including publishing a TXT. Do not remove or reinsert a live card.

Reading the results

Each pass writes the same 2 MiB window with a new data pattern.
All modes use the fast ready loop, stock clock and CRC checks. The
timer includes status and sync. All block counts are in 512-byte units.

Poll    Previous winner. Use 27 ripper-sized requests of 147 blocks
        and one final request of 127 blocks.
Stage   Keep those requests and preload the disabled DMA channel for
        the next block while the card is busy.
Split   Use two 128-block requests, then fifteen 256-block requests.
Shift   Put one 128-block request at each end of the fifteen full ones.
Wide    Send sixteen 256-block requests.
WideS   Use Wide with the same DMA change as Stage.

Split and Shift move the full requests by 64 KiB while keeping their
sizes, count and total data the same. Compare Stage with Poll and
WideS with Wide to measure the DMA change at each request size.

Passes 1-12 run the table forward and backward. Passes 13-14 repeat Poll
and the fastest challenger from the two rounds. The last two passes
time ready waits separately, including waits of 1 ms or more. They do
not count toward the scores. Requests_us gives the pass number followed
by the time for each request in issue order.

The screen and TXT show whether the two finalists each exceeded
1,400 KiB/s in both rounds and the rematch, and whether the challenger
beat Poll three times. The decisions use elapsed times before rounding.

This measures raw writes to allocated space. No GD-ROM data is ripped,
no game is started and no production reader is replaced by this driver.
"""
    else:
        body = f"""SCI2 stream test with automatic TXT capture.

1. Use the spare exFAT card from the memory test. Keep the regular games
   card aside. The test occupies both K-UI GUI filenames.
2. Replace only KUI/boot.kui and KUI/runtime.kui on the prepared test card.
   Leave KUI/SCI2/SAMPLE.BIN and earlier reports in place. On an empty
   spare card extract the entire ZIP to the root. The 1 MiB sample must be
   contiguous. No FAT32 retest is needed.
3. With the Dreamcast off, put the card in the SCI adapter, disconnect
   other storage adapters and cold boot with the existing K-UI CD.
4. Check for Stream test and build {build}. No buttons needed.
   Let the test run 20 passes and an automatic confirmation if a setting
   qualifies. Wait for Saved and the filename. Power off before removal.
   Send that one TXT from KUI/SCI2, normally EXFAT-0003.TXT if you kept
   both earlier reports.

Reading the results

KUI-1 uses the existing K-UI reference reader. Burst starts a new SD read
for each DMA transfer. Open keeps a multi-block command running across
transfers when the spacing between sectors is stable. The two SCI2 modes
use the same two 7,808-byte slots. S reads 1 MiB sequentially. R scatters
32 requests of 32 KiB each. Compare Cmd, Arms, Restart and elapsed time.

The numbered tests read 768 KiB of game data and 128 KiB of audio in
6+1, 12+2 or 24+4 KiB batches. Need is the peak audio deficit in bytes
with an initially full 8 KiB buffer. Each SCI2 candidate must sustain
176,400 audio bytes/s and fit that buffer in both orders. The fastest
by its slower pass gets a fresh confirmation. Check the Confirmation
line for the result. Data verification alone says nothing about speed.

This reads raw sectors at the stock clock with CRC16 verification.
The audio buffer is modeled. No game or live CDDA playback is involved.
The test changes no game reader or settings.

A stopped test can still produce a useful report. Ignore .TMP files. If
the screen says No TXT, type that message and any STOP line. No photo needed.
"""
    notices = """
The new card contains the files listed in INVENTORY.txt. Your regular card
and all its files stay untouched. No saved banks, selectors, updater or user
data are needed. KallistiOS and FatFs notices are in LICENSES/.
The SCI/SD baseline includes adaptations by K-UI contributors (2026) of
work by Ruslan Rostovtsev (2023, 2025), Lawrence Sebald (2012, 2013),
Paul Cercueil (2023, 2024), Megan Potter (2000-2002) and Falco Girgis (2023).
"""
    return (heading + body + notices).encode()


def package(elf, dist, write=False):
    stamp = json.loads(elf.with_suffix(".compile.json").read_text())
    binary = elf.read_bytes()
    build = stamp["commit"][:12]
    if sha256(binary).hexdigest() != stamp["elf_sha256"]:
        raise ValueError("ELF differs from its link record")
    payload, memory = flatten_elf(binary)
    if build.encode() not in payload:
        raise ValueError("Bench build label differs from its link record")
    if (b"Poll alignment" in payload) != write or (b"Stream test" in payload) == write:
        raise ValueError("Wrong benchmark for these instructions")
    image = envelope(payload, memory, build)
    info = verify(image)
    files = {name: image for name in ALIASES}
    files[SAMPLE] = sample()
    files["README.txt"] = instructions(build, write)
    files["LICENSE"] = (ROOT / "LICENSE").read_bytes()
    files["LICENSES/LICENSE.FatFs"] = (ROOT / "LICENSES/LICENSE.FatFs").read_bytes()
    files["LICENSES/LICENSE.KOS"] = (ROOT / "LICENSES/LICENSE.KOS").read_bytes()
    files["LICENSES/AUTHORS.KOS"] = (Path(os.environ["KOS_BASE"]) / "AUTHORS").read_bytes()
    previous = "428afaf5f258" if write else "410352f32096"
    lines = [f"Source revision {stamp['commit']}", f"Local changes at link time {stamp['source_dirty']}",
             f"Runtime CRC32 {info['crc32']} | payload {len(payload)} bytes | RAM {memory} bytes",
             "Keep previous SCI2 reports. Use a dedicated test card.",
             f"Changed from {previous}: both GUI aliases, README.txt and this inventory.",
             "Unchanged: KUI/SCI2/SAMPLE.BIN and all license files.",
             "Package files (SHA-256, bytes, path) plus INVENTORY.txt"]
    lines.extend(f"{sha256(data).hexdigest()}  {len(data):8d}  {path}" for path, data in files.items())
    files["INVENTORY.txt"] = ("\n".join(lines) + "\n").encode()

    now = datetime.now(ZoneInfo("America/Chicago"))
    kind = "Align" if write else "Stream"
    name = f"KUI-SCI2-{kind}-{now:%d%b%Y-%H%M%S-%Z}-{build}.zip"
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
    parser.add_argument("--write", action="store_true", help="package the separate TX diagnostic")
    args = parser.parse_args()
    package(args.elf, args.dist, args.write)
