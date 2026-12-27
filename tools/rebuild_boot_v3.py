#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the data track of the pinned V3 MIL-CD with a new flat bootstrap.

Keeps the tested first session, IP.BIN, first-stage code, 64 MiB spacers,
pregaps and postgap. Only the copy table, bootstrap copies, ISO/Joliet
layout, sector checks and track lengths can change. No mkdcdisc required.
The fixed locations below are valid only for the checked template SHA-256.

  python3 tools/rebuild_boot_v3.py --bootstrap bootstrap.bin --output new.cdi

With --pack the two spacers carry a K-UI folder made by pack_boot_disc.py, each
the whole of it, zeros after it (docs/boot-disc-plan.md 2.9). Names, places and
sizes stay as they are without it.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import tempfile
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import boot_disc as disc
from boot_badge import BADGE
import pack_boot_disc

TEMPLATE = disc.ROOT / "resources/boot-disc/v3-0e4ab5a.cdi.gz"
TEMPLATE_SHA = "9cc3b808fef4a2bdc7f8c446d3a21ab34ce9ed127a12014ef25b89eddb5a1b0a"
STAGE_SHA = "fb42c01f1365f2eed573190c0da0f20a9616b1e30e98836ba8977af3f2e348b1"
START = 11702
FIRST = 11731
PAD_SECTORS = 64 * 1024 * 1024 // disc.SECTOR
OLD_SECTORS = 66210
TRAILER = 745
POSTGAP = 2
# The origin record of boot disc 5's disc program (include/kui/boot_origin.h).
DISC_ROLE = struct.pack("<4I", 0x4249554B, 0x4749524F, 2, 1)
MODE2 = b"\x00\x00\x09\x00" * 2


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def tables():
    # CD-ROM XA Mode 2 Form 1 EDC uses the reflected CRC polynomial below.
    # The two Reed-Solomon parity products use GF(256), primitive 0x11d.
    edc, forward, inverse = [], [], [0] * 256
    for x in range(256):
        v = x
        for _ in range(8):
            v = (v >> 1) ^ (0xd8018001 if v & 1 else 0)
        edc.append(v)
        doubled = (x << 1) ^ (0x11d if x >= 128 else 0)
        forward.append(doubled)
        inverse[doubled ^ x] = x
    return edc, forward, inverse


EDC, DOUBLE, DIV3 = tables()


def parity(data, rows, cols, step, stride):
    require(len(data) == rows * cols, "wrong parity input size")
    result = bytearray(rows * 2)
    for row in range(rows):
        p = (row >> 1) * step + (row & 1)
        a = b = 0
        for _ in range(cols):
            x = data[p]
            a, b = DOUBLE[a ^ x], b ^ x
            p = (p + stride) % len(data)
        a = DIV3[DOUBLE[a] ^ b]
        result[row], result[row + rows] = a, a ^ b
    return result


def sector(data):
    require(len(data) == disc.SECTOR, "partial sector")
    payload = MODE2 + data
    crc = 0
    for x in payload:
        crc = (crc >> 8) ^ EDC[(crc ^ x) & 255]
    # Mode 2 parity uses four zero address bytes. The CDI omits this prefix.
    block = bytes(4) + payload + struct.pack("<I", crc)
    block += parity(block, 86, 24, 2, 86)
    block += parity(block, 52, 43, 86, 88)
    return block[4:]


def encode(data):
    require(len(data) % disc.SECTOR == 0, "unaligned extent")
    return b"".join(sector(data[i:i+disc.SECTOR]) for i in range(0, len(data), disc.SECTOR))


def template():
    with gzip.open(TEMPLATE) as f:
        data = f.read(156085482)
    require(sha(data) == TEMPLATE_SHA, "unrecognized V3 reference disc")
    track = disc.CdiDataTrack(data, START)
    require(len(data) == track.base + (OLD_SECTORS + POSTGAP) * disc.CDI_SECTOR + TRAILER,
            "unexpected track geometry")
    files = track.files()
    original = track.file(*files[disc.COPY_NAMES[0]])
    fads = [files[name][0] + 150 for name in disc.COPY_NAMES]
    program = disc.descramble(track.file(*files["1ST_READ.BIN"]))
    table = disc.build_table(original, fads)
    require(program.count(table) == 1, "V3 table mismatch")
    empty = program.replace(table, disc.MAGIC + bytes(len(table) - len(disc.MAGIC)))
    require(sha(empty) == STAGE_SHA, "V3 first-stage executable changed")
    return track, empty, original


def both(n):
    return struct.pack("<I", n) + struct.pack(">I", n)


def directory(data, old, new, joliet):
    # Both directories also contain '.' and '..' and the primary directory
    # has Rock Ridge records. Keep those and every filename byte untouched.
    result, seen, at = bytearray(data), set(), 0
    while result[at]:
        n = result[at]
        if not result[at+25] & 2:
            name = bytes(result[at+33:at+33+result[at+32]]).decode(
                "utf-16-be" if joliet else "ascii").split(";")[0]
            require(name in old and name not in seen, "unexpected ISO directory entry")
            seen.add(name)
            for offset, before, after in zip((2, 10), old[name], new[name]):
                i = at + offset
                require(result[i:i+8] == both(before), "ISO directory geometry mismatch")
                result[i:i+8] = both(after)
        at += n
    require(seen == set(old), "incomplete ISO directory")
    return bytes(result)


def footer(data, sectors):
    # DiscJuggler v6. Preserve the first audio session and the second
    # session's start LBA. The index includes the two sector postgap,
    # both track length fields include the pregap, and lead-out adds 6900.
    tag = bytearray(data[-TRAILER:])
    for pos, extra in ((385, 0), (415, 150), (444, 150), (662, START + 6900)):
        require(struct.unpack_from("<I", tag, pos)[0] == OLD_SECTORS + POSTGAP + extra,
                "unexpected CDI descriptor")
        struct.pack_into("<I", tag, pos, sectors + POSTGAP + extra)
    return bytes(tag)


def layout(track, stage1, image):
    # Reject packaged runtimes (including .kui), ELF and unrelated flat
    # programs. This template assumes the pinned KOS SH-4 entry at byte zero.
    require(image.startswith(bytes.fromhex("2ad00201122028d00e40224f2ad0f220"))
            and (b" CD bootstrap build " in image or image.count(DISC_ROLE) == 1)
            and len(image) <= disc.MAX_CHUNKS * disc.CHUNK_SECTORS * disc.SECTOR,
            "expected a flat K-UI bootstrap built with the pinned KOS toolchain")
    old = track.files()
    size = -(-len(image) // disc.SECTOR)
    new = {"1ST_READ.BIN": old["1ST_READ.BIN"]}
    cursor = FIRST
    for i, name in enumerate(disc.COPY_NAMES):
        new[name] = (cursor, size * disc.SECTOR)
        cursor += size
        if i < len(disc.SPACER_NAMES):
            new[disc.SPACER_NAMES[i]] = (cursor, PAD_SECTORS * disc.SECTOR)
            cursor += PAD_SECTORS
    count = cursor - START
    fads = [new[n][0] + 150 for n in disc.COPY_NAMES]
    stage = disc.patch_stage1(stage1, disc.build_table(image, fads))
    disc.check_layout(new, len(image), 64)
    prefix = bytearray(track.cdi[:track.base + (FIRST-START) * disc.CDI_SECTOR])

    def put(lba, data):
        pos = track.base + (lba-START) * disc.CDI_SECTOR
        prefix[pos:pos+disc.CDI_SECTOR] = sector(data)

    for i in (16, 17):
        desc = bytearray(track.read(START + i))
        require(desc[80:88] == both(OLD_SECTORS), "unexpected volume size")
        desc[80:88] = both(count)
        put(START+i, bytes(desc))
        root, length = struct.unpack_from("<I4xI", desc, 158)
        require(length == disc.SECTOR, "unexpected root length")
        put(root, directory(track.read(root), old, new, i == 17))

    boot_lba, boot_size = old["1ST_READ.BIN"]
    require(boot_size == len(stage), "first-stage length changed")
    scrambled = disc.scramble(stage)
    for pos in range(0, boot_size, disc.SECTOR):
        put(boot_lba + pos // disc.SECTOR, scrambled[pos:pos+disc.SECTOR].ljust(disc.SECTOR, b"\0"))
    end = track.base + OLD_SECTORS * disc.CDI_SECTOR
    suffix = track.cdi[end:-TRAILER] + footer(track.cdi, count)
    return new, stage, fads, bytes(prefix), suffix


DataTrack = disc.CdiDataTrack


def opened(data):
    """The data track of a built disc. boot_disc.CdiDataTrack finds it by the
    only volume descriptor; boot disc 5's programs and K-UI hold the same
    bytes, so it is shown the disc up to the first copy of the bootstrap."""
    at = data.find(b"\x01CD001\x01")
    require(at >= 0, "no ISO9660 descriptor in the CDI")
    base = at - disc.CDI_USER - 16 * disc.CDI_SECTOR
    track = DataTrack(data[:base + (FIRST - START) * disc.CDI_SECTOR], START)
    track.cdi = data
    return track


def verify(data, *args):
    """boot_disc.verify, with the data track found by opened()."""
    with mock.patch.object(disc, "CdiDataTrack", lambda cdi, _: opened(cdi)):
        return disc.verify(data, START, *args)


def spacer(image, pack):
    """One spacer's sectors: zeros, or the pack and zeros after it."""
    empty = sector(bytes(disc.SECTOR))
    if pack is None:
        return empty * PAD_SECTORS
    files, _ = pack_boot_disc.read(pack)
    require(len(pack) <= PAD_SECTORS * disc.SECTOR, "the pack is larger than a spacer")
    require(image.count(DISC_ROLE) == 1, "only boot disc 5's program can read a pack")
    build = files["tools.kui"][40:52]
    require(build in image, "the pack's tools program is not of the disc program's build")
    return encode(pack) + empty * (PAD_SECTORS - len(pack) // disc.SECTOR)


def build(track, stage1, image, output, pack=None):
    files, stage, fads, prefix, suffix = layout(track, stage1, image)
    copy = encode(image.ljust(files[disc.COPY_NAMES[0]][1], b"\0"))
    pad = spacer(image, pack)
    # Exclusive creation. Always leave an existing disc or template alone.
    with output.open("xb") as dest:
        dest.write(prefix)
        dest.write(copy)
        for _ in disc.SPACER_NAMES:
            dest.write(pad)
            dest.write(copy)
        dest.write(suffix)
    data = output.read_bytes()
    out = opened(data)
    require(out.base == track.base and out.files() == files, "disc layout readback failed")
    require(data[:len(prefix)] == prefix and data[-len(suffix):] == suffix, "disc metadata readback failed")
    pos = len(prefix)
    for n, extent in enumerate((copy, pad, copy, pad, copy)):
        require(memoryview(data)[pos:pos+len(extent)] == extent, f"extent {n} readback failed")
        pos += len(extent)
    require(pos + len(suffix) == len(data), "unexpected disc length")
    report = verify(data, image, stage, fads, BADGE)
    report.update(cdi_bytes=len(data), cdi_sha256=sha(data), bootstrap_bytes=len(image),
                  bootstrap_sha256=sha(image), spacer_mib=64, stage1_sha256=sha(stage),
                  stage1_without_table_sha256=sha(stage1), template_sha256=TEMPLATE_SHA)
    if pack is not None:
        # Every file of both copies, out of the image as the disc will hold it.
        for name in disc.SPACER_NAMES:
            held, facts = pack_boot_disc.read(out.file(files[name][0], len(pack)))
            require(held == pack_boot_disc.read(pack)[0], f"{name}: pack readback failed")
        report.update(pack_bytes=len(pack), pack_sha256=sha(pack), pack_files=facts["files"], pack_kui=facts["kui"])
    return report


def publish(track, stage1, image, output, pack=None):
    # Validate on the same filesystem, then publish atomically without
    # overwriting an existing image even if a second process won the race.
    require(output.suffix.lower() == ".cdi", "output must be a CDI")
    with tempfile.TemporaryDirectory(dir=output.parent) as work:
        tmp = Path(work) / "checked.cdi"
        report = build(track, stage1, image, tmp, pack)
        os.link(tmp, output)
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--bootstrap", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    p.add_argument("--pack", type=Path, help="K-UI folder for both spacers")
    args = p.parse_args()
    track, stage1, _ = template()
    image = disc.flat_input(args.bootstrap, "bootstrap")
    print(json.dumps(publish(track, stage1, image, args.output,
                             args.pack.read_bytes() if args.pack else None), indent=2))


if __name__ == "__main__":
    main()
