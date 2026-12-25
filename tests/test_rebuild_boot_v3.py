#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Validate a V3 rebuild. With no arguments, exercise a resized test fixture.
For release verification pass --bootstrap raw.bin --cdi rebuilt.cdi.
"""
import argparse
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
from test_boot_disc import compile_loader
import rebuild_boot_v3 as v3
from rebuild_boot_v3 import disc, require


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def verify_sector(raw):
    """Check zero CRC residue and both syndromes of each P and Q codeword."""
    require(raw[:8] == b"\x00\x00\x09\x00" * 2, "bad XA subheader")
    crc = 0
    for x in raw[:2060]:
        crc = (crc >> 8) ^ v3.EDC[(crc ^ x) & 255]
    require(crc == 0, "bad XA EDC")
    block = bytes(4) + raw
    for rows, cols, step, stride in ((86, 24, 2, 86), (52, 43, 86, 88)):
        size = rows * cols
        for row in range(rows):
            start = row // 2 * step + row % 2
            codeword = [block[(start + j * stride) % size] for j in range(cols)]
            codeword.extend([block[size + row], block[size + rows + row]])
            s1 = s2 = 0
            for x in codeword:
                s1 ^= x
                s2 = ((s2 << 1) ^ (0x11d if s2 >= 128 else 0)) ^ x
            require(s1 == s2 == 0, "bad XA parity")


def readback(reference, empty, data, image):
    track = disc.CdiDataTrack(data, v3.START)
    files = track.files()
    disc.check_layout(files, len(image), 64)
    fads = [files[name][0] + 150 for name in disc.COPY_NAMES]
    table = disc.build_table(image, fads)
    stage = disc.descramble(track.file(*files["1ST_READ.BIN"]))
    require(stage == disc.patch_stage1(empty, table), "stage-1 code or table changed")
    disc.verify(data, v3.START, image, stage, fads, v3.BADGE)
    require(track.base == reference.base == 1413504, "unexpected track start")
    first = track.base + 16 * disc.CDI_SECTOR
    require(data[:first] == reference.cdi[:first], "audio session or IP.BIN changed")

    # Check the lengths independently from the builder. Volume sizes exclude
    # the postgap, whereas the CDI index includes it.
    trailer_size = u32(data, len(data) - 4)
    require(trailer_size == 745, "CDI trailer missing")
    footer = data[-trailer_size:]
    sectors, remainder = divmod(len(data) - trailer_size - track.base, disc.CDI_SECTOR)
    require(not remainder and u32(footer, 385) == sectors, "bad CDI sector count")
    require(u32(footer, 415) == u32(footer, 444) == sectors + 150, "bad track lengths")
    require(u32(footer, 411) == v3.START and u32(footer, 662) == v3.START + sectors + 6900,
            "bad session start or disc length")
    end = v3.START + sectors - 2
    last, length = files[disc.COPY_NAMES[-1]]
    require(last + length // disc.SECTOR == end, "unexpected last sector")
    seen = set()
    for offset in range(track.base, track.base + (sectors - 2) * disc.CDI_SECTOR, disc.CDI_SECTOR):
        raw = data[offset:offset + disc.CDI_SECTOR]
        if raw not in seen:
            verify_sector(raw)
            seen.add(raw)
    for i in (16, 17):
        desc = track.read(v3.START + i)
        require(desc[80:88] == v3.both(sectors - 2), "bad ISO volume length")
        v3.directory(track.read(u32(desc, 158)), files, files, i == 17)

    # Pass the table from the disc itself to the C loader.
    saved = stage.index(table)
    return track, stage[saved:saved + disc.TABLE_BYTES]


def test_loader(work, track, table, image):
    loader = compile_loader(work)
    sys.stdout.flush()
    subprocess.run([loader], check=True)
    (work / "table").write_bytes(table)
    (work / "bootstrap.bin").write_bytes(image)
    lbas = [track.files()[n][0] for n in disc.COPY_NAMES]
    # A sparse file avoids writing 128 MiB of zeros to the test host.
    flat = work / "track"
    with flat.open("wb") as dst:
        for n in disc.COPY_NAMES:
            lba, size = track.files()[n]
            dst.seek((lba - v3.START) * disc.SECTOR)
            dst.write(track.file(lba, size))

    def attempt(expect):
        result = subprocess.run([loader, work / "table", work / "bootstrap.bin", flat, str(v3.START)],
                                text=True, capture_output=True)
        require(result.returncode == expect, result.stdout + result.stderr)

    def damage(copy, sector):
        with flat.open("r+b") as dst:
            pos = (lbas[copy] + sector - v3.START) * disc.SECTOR + 11
            dst.seek(pos)
            byte = dst.read(1)
            dst.seek(pos)
            dst.write(bytes([byte[0] ^ 1]))

    attempt(0)
    damage(0, 1)
    attempt(0)
    damage(1, 4)
    damage(2, 8)
    attempt(0)  # three different damaged sectors in a single chunk
    damage(1, 1)
    damage(2, 1)
    attempt(1)  # identical damage in all three must never be accepted
    print("PASS stage 1 loaded the disc, recovered isolated and distributed damage,"
          " refused unrecoverable damage")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bootstrap", type=Path)
    parser.add_argument("--cdi", type=Path)
    args = parser.parse_args()
    if bool(args.bootstrap) != bool(args.cdi):
        parser.error("--bootstrap and --cdi must be supplied together")
    reference, empty, original = v3.template()
    with tempfile.TemporaryDirectory(prefix="kui-v3-") as temp:
        work = Path(temp)
        output = work / "image.cdi"
        baseline = v3.publish(reference, empty, original, output)
        require(baseline["cdi_sha256"] == v3.TEMPLATE_SHA, "could not reproduce pinned disc")
        print("PASS byte-identical V3 reconstruction with original EDC/ECC")
        output.unlink()
        output.write_bytes(b"existing output")
        try:
            v3.publish(reference, empty, original, output)
        except FileExistsError:
            require(output.read_bytes() == b"existing output", "existing image changed")
        else:
            raise AssertionError("overwrote output")
        output.unlink()
        for bad in (b"", b"\x7fELF" + original, bytes(64) + original, original[:32]):
            try:
                v3.publish(reference, empty, bad, output)
            except ValueError:
                require(not output.exists(), "failed build left output")
            else:
                raise AssertionError("non-bootstrap input accepted")
        image = args.bootstrap.read_bytes() if args.bootstrap else original + b"test" * 6317 + b"!"
        # Check the complete supplied surface, including EDC/ECC, against
        # a deterministic rebuild made with the specified payload.
        expected = v3.publish(reference, empty, image, output)
        data = (args.cdi or output).read_bytes()
        require(v3.sha(data) == expected["cdi_sha256"], "disc differs from deterministic rebuild")
        track, table = readback(reference, empty, data, image)
        print("PASS ISO, Joliet, both sessions, boot badge, copy table, three copies and track lengths")
        test_loader(work, track, table, image)
        print("PASS CDI SHA-256", v3.sha(data))


if __name__ == "__main__":
    main()
