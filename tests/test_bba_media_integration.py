# SPDX-License-Identifier: GPL-3.0-only
"""Resolve a synthetic disc and install native internet media on FAT32 and exFAT."""
import argparse
from hashlib import sha256, shake_256
from io import BytesIO
import os
from pathlib import Path
from shutil import copyfile
import struct
import subprocess
import tempfile
from zlib import crc32

from PIL import Image, ImageChops, ImageStat
from games_fixture import make_fixture
from test_games_covers_images import pvr, write_manifest
from test_games_library_images import private_formatter

ROOT = Path(__file__).resolve().parents[1]


def run(*args):
    subprocess.run(args, check=True, cwd=ROOT, timeout=100, env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})


# Hashes from pinned provider PNGs and an independent integer-area RGB565 resample.
RELEASES = {
    "crazy": (b"CRAZY TAXI", b"MK-51035  ", "8e07bc902b28445319bd5630e6df4aab0e8ca2c232dae559f6e1379b4c8f5eac",
              "984b5b4f853beff0b24be1dd0258a8854a08ed7e47fc85c03bd7315ade99096b"),
    "skies": (b"SKIES OF ARCADIA", b"MK-51052  ", "52e96096f9acce49d0a29bdfcbd2fe1e2c3e837382f2bffa8ac1f95e1bdb0475",
              "2d68e87b551a150faa7addf2b692bea29a0be73b477c5fb31c47c354793f140f"),
}


def check_scaled_cover(source, dumped, max_mean_error=12):
    # Compare the on-card RGB565 to an independent decoder and area resampler.
    # DCT, integer filtering and RGB565 quantization can introduce small errors.
    data = memoryview(dumped.read_bytes())
    with Image.open(source) as image:
        if image.mode == "RGBA":
            background = Image.new("RGBA", image.size, (8, 12, 33, 255))
            original = Image.alpha_composite(background, image).convert("RGB")
        else:
            original = image.convert("RGB")
    width, height = original.size
    for edge in (160, 104, 56):
        dw = max(1, (width * edge + max(width, height) // 2) // max(width, height))
        dh = max(1, (height * edge + max(width, height) // 2) // max(width, height))
        expected = Image.new("RGB", (edge, edge), (8, 12, 33))
        expected.paste(original.resize((dw, dh), Image.Resampling.BOX),
                       ((edge - dw) // 2, (edge - dh) // 2))
        samples = data[:edge*edge*2]
        data = data[len(samples):]
        rgb = bytearray()
        for lo, hi in zip(samples[::2], samples[1::2]):
            value = lo | hi << 8
            rgb.extend(((value >> 11) * 255 // 31, ((value >> 5) & 63) * 255 // 63, (value & 31) * 255 // 31))
        assert len(samples) == 2*edge*edge
        left, top = (edge-dw)//2, (edge-dh)//2
        for y in range(edge):
            for x in range(edge):
                if left <= x < left+dw and top <= y < top+dh:
                    continue
                at = 2*(y*edge+x)
                assert bytes(samples[at:at+2]) == b"\x64\x08", (edge, x, y)
        error = ImageStat.Stat(ImageChops.difference(Image.frombytes("RGB", (edge, edge), bytes(rgb)), expected)).mean
        assert max(error) < max_mean_error, (edge, error)
    assert not data


def multidisc_fixture(folder):
    source = folder / "multidisc"
    (source / "KUI").mkdir(parents=True)
    for disc in (1, 2):
        game = source / "Games" / f"Skies of Arcadia Disc {disc}"
        make_fixture(game, b"SKIES OF ARCADIA")
        with (game / "track03.bin").open("r+b") as data:
            data.seek(16 + 32)
            data.write(f"0000 GD-ROM{disc}/2  ".encode())
            data.write(b"U       0000000 MK-51052  ")
    make_fixture(source / "Games" / "Standalone", b"Unrelated Test Game")
    write_manifest(source)
    # One legacy frame deliberately recognisable after an interrupted upgrade.
    (folder / "legacy.kpv").write_bytes(struct.pack("<4sHHHHI",b"KPV1",160,120,10,0,1)
                                        + b"\x5a\xa5"*(160*120))
    (folder / "original.pdf").write_bytes(b"%PDF-1.4\n" + b" " * 64 + b"\n%%EOF\n")
    return source


def preview_batch_fixture(folder):
    source = folder / "preview-batch"
    (source / "KUI").mkdir(parents=True)
    for title, product in (("Evolution 2", b"T-17711N"), ("Skies of Arcadia", b"MK-51052")):
        game = source / "Games" / title
        make_fixture(game, title.upper().encode())
        with (game / "track03.bin").open("r+b") as data:
            data.seek(16 + 48)
            data.write(b"U       0000000 " + product.ljust(10))
    write_manifest(source)
    return source


def changed_card_fixture(folder):
    source = folder / "changed-card"
    (source / "KUI").mkdir(parents=True)
    for path in ("Alpha", "Beta", "Middle", "Shelf/One", "Shelf/Two", "Zulu"):
        game = source / "Games" / path
        make_fixture(game, b"SKIES OF ARCADIA")
        with (game / "track03.bin").open("r+b") as data:
            data.seek(16 + 48)
            data.write(b"U       0000000 MK-51052  ")
    write_manifest(source)
    return source


def frogger_fixture(folder):
    source = folder / "frogger"
    # Same title and product. The synthetic non-US disc must never inherit US media.
    for path, region in (("Games/FROGGER 2", b"U"), ("KUI/Same", b"U"), ("KUI/Other", b"E")):
        game = source / path
        make_fixture(game, b"FROGGER 2", gdi_name="FROGGER 2.gdi")
        with (game / "track03.bin").open("r+b") as data:
            data.seek(16 + 48)
            data.write(region.ljust(8) + b"0000000 T-40604N  ")
    write_manifest(source)
    return source


def loose_bin_fixture(folder):
    source = folder / "loose"
    (source / "KUI").mkdir(parents=True)
    game = source / "Games" / "Known Disc"
    title, product = RELEASES["crazy"][:2]
    make_fixture(game, title, gdi_name="disc.GDI")
    with (game / "track03.bin").open("r+b") as data:
        data.seek(16 + 48)
        data.write(b"U       0000000 " + product)
    # Identical unrecognized files. Only one sits beside a disc descriptor.
    extra = shake_256(b"unrelated transfer").digest(32 * 2352)
    (game / "Other Game (Japan)17.bin").write_bytes(extra)
    (source / "Games" / "Standalone17.bin").write_bytes(extra)
    write_manifest(source)
    return source


def revolt_fixture(folder):
    source = folder / "revolt"
    (source / "KUI").mkdir(parents=True)
    for name, region, product, version, title in (
        ("Europe", b"E", b"T8107D  50", b"V1.001", b"REVOLT"),
        ("Japan", b"J", b"T-8101M", b"V1.003", b"RE-VOLT"),
        ("USA", b"U", b"T-8109N", b"V1.010", b"RE-VOLT"),
    ):
        game = source / "Games" / "Group E1" / f"Re-Volt ({name})"
        make_fixture(game, title, gdi_name=game.name + ".gdi")
        with (game / "track03.bin").open("r+b") as data:
            data.seek(16 + 48)
            data.write(region.ljust(8) + b"0000000 " + product.ljust(10) + version)
    write_manifest(source)

    manual_pages(folder, "revolt", [56410] * 12, (512, 384), 20)
    return source


def bmx_fixture(folder):
    source = folder / "bmx"
    (source / "KUI").mkdir(parents=True)
    game = source / "Games" / "Dave Mirra Freestyle BMX (Europe)"
    make_fixture(game, b"DAVE MIRRA FREESTYLE BMX", gdi_name=game.name + ".gdi")
    with (game / "track03.bin").open("r+b") as data:
        data.seek(16 + 48)
        data.write(b"E       0000000 T8120D  50")
    write_manifest(source)
    # Match the measured dimensions and individual lengths, including page 11.
    sizes = [52543, 67672, 53990, 70458, 76953, 47126, 71749, 69594, 49346,
             48007, 65186, 58347, 56447, 57011, 43212, 44105, 69237]
    manual_pages(folder, "bmx", sizes, (709, 349), 5)
    # Compute the exact KPR1 bytes from the first ten complete pages only.
    offsets = [8 + 4 * (len(sizes) + 1)]
    for size in sizes[:10]:
        offsets.append(offsets[-1] + size)
    header = struct.pack("<4sHH11I", b"KPR1", len(sizes), 10, *offsets).ljust(offsets[0], b"\0")
    payload = b"".join((folder / f"bmx-{i}.jpg").read_bytes() for i in range(10))
    item = b"Dave_Mirra_Freestyle_BMX_2000_U".ljust(64, b"\0")
    checksum = struct.pack("<I", crc32(payload + header + item))
    (folder / "bmx-prefix.sha256").write_bytes(sha256(header + payload + item + checksum).digest())
    return source


def manual_pages(folder, name, sizes, dimensions, quality):
    # Independently generate the complete KDM digest, including its seek table.
    offsets = [8 + 4 * (len(sizes) + 1)]
    for size in sizes:
        offsets.append(offsets[-1] + size)
    book = sha256(struct.pack(f"<4sHH{len(offsets)}I", b"KDM1", len(sizes), 0, *offsets))
    for i, size in enumerate(sizes):
        pixels = shake_256(bytes([i])).digest(dimensions[0] * dimensions[1])
        encoded = BytesIO()
        Image.frombytes("L", dimensions, pixels).save(encoded, format="JPEG", quality=quality)
        jpeg = encoded.getvalue()
        padding = size - len(jpeg) - 4
        assert 0 <= padding <= 65533
        comment = b"\xff\xfe" + struct.pack(">H", padding + 2) + b" " * padding
        frame = jpeg[:2] + comment + jpeg[2:]
        with Image.open(BytesIO(frame)) as image:
            image.load()
        (folder / f"{name}-{i}.jpg").write_bytes(frame)
        book.update(frame)
    (folder / f"{name}.sha256").write_bytes(book.digest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--public-cover", type=Path, help="Use the pinned public cover PNG for --release")
    parser.add_argument("--public-small", type=Path, help="Use this downloaded matched JPEG as the first origin")
    parser.add_argument("--release", choices=RELEASES, default="crazy")
    parser.add_argument("--binary", type=Path, default=Path("build/bba-media-integration"),
                        help="Card test executable, relative to the repository or absolute")
    args = parser.parse_args()
    title, product, png_hash, thumbnail_hash = RELEASES[args.release]
    if args.public_small and not args.public_cover:
        parser.error("--public-small also requires the fallback --public-cover")
    with tempfile.TemporaryDirectory(prefix="kui-internet-media-") as tmp:
        folder = Path(tmp)
        source = folder / "card"
        game = source / "Games" / "Local Game"
        disc_art = pvr(1, 9, 64, 32, b"\x1f\x00" * (64 * 32))
        make_fixture(game, title, art=disc_art)
        make_fixture(source / "KUI" / "Regional" / "Local Game", b"OTHER REGION",
                     art=pvr(1, 9, 64, 32, b"\xe0\xff" * (64 * 32)))
        # Only the product/region describe a real release; all sectors and
        # artwork, manual pages and video frames are locally authored fixtures.
        track = game / "track03.bin"
        with track.open("r+b") as data:
            data.seek(16 + 48)
            data.write(b"U       ")
            data.seek(16 + 64)
            data.write(product)
        (source / "KUI" / "covers").mkdir(parents=True)
        Image.new("RGB", (32, 32), "#00ff00").save(folder / "custom.png")
        (source / "KUI" / "owner.png").write_bytes((folder / "custom.png").read_bytes())
        write_manifest(source)
        if args.public_cover:
            if args.public_small:
                (folder / "small.jpg").write_bytes(args.public_small.read_bytes())
            data = args.public_cover.read_bytes()
            assert sha256(data).hexdigest() == png_hash
            (folder / "box.png").write_bytes(data)
        else:
            Image.new("RGB", (64, 64), "#ff0000").save(folder / "box.png")
        Image.new("RGB", (160, 120), "blue").save(folder / "page.jpg")
        run("ffmpeg", "-v", "error", "-f", "lavfi", "-i", "testsrc2=s=160x120:r=10",
            "-f", "lavfi", "-i", "sine=frequency=850:sample_rate=32000", "-t", "24",
            "-threads", "1", "-c:v", "libtheora", "-c:a", "libvorbis", str(folder / "clip.ogv"))
        disc_source = multidisc_fixture(folder)
        preview_source = preview_batch_fixture(folder)
        manual_source = revolt_fixture(folder)
        bmx_source = bmx_fixture(folder)
        loose_source = loose_bin_fixture(folder)
        frogger_source = frogger_fixture(folder)
        changed_source = changed_card_fixture(folder)
        formatter = private_formatter(folder)
        for kind in ("fat32", "exfat"):
            if kind == "exfat":
                # Exercise the JPEG-first path on the ordinary offline suite too.
                if not args.public_cover:
                    Image.new("RGB", (240, 210), "#ff0000").save(folder / "small.jpg")
                # IP.BIN uses the first peripheral bit to identify Windows CE.
                with track.open("r+b") as data:
                    data.seek(16 + 56)
                    data.write(b"0000001 ")
            card = folder / (kind + ".img")
            run(formatter, kind, card)
            run(ROOT / "build/games-covers-image", card, source, "seed", "network-media")
            thumbs = folder / (kind + "-thumbs.rgb565")
            run(ROOT / args.binary, card, folder, thumbs if args.public_cover else "-", args.release)
            if args.public_small:
                check_scaled_cover(args.public_small, thumbs)
                print(f"{kind}: all three regional JPEG cover thumbnails match the independent resample")
            elif args.public_cover:
                # Independently calculated from the public RGBA pixels using integer area
                # resampling, alpha blending and RGB565 quantization at 160/104/56 square.
                digest = sha256(thumbs.read_bytes()).hexdigest()
                assert digest == thumbnail_hash, digest
                print(f"{kind}: all three retrieved public cover thumbnails match {digest}")
            preview_card = folder / (kind + "-preview-batch.img")
            run(formatter, kind, preview_card)
            run(ROOT / "build/games-covers-image", preview_card, preview_source, "seed", "network-media")
            run(ROOT / args.binary, preview_card, folder, "-", "preview-batch")
            failed_card = folder / (kind + "-failed-files.img")
            run(formatter, kind, failed_card)
            run(ROOT / "build/games-covers-image", failed_card, preview_source, "seed", "network-media")
            run(ROOT / args.binary, failed_card, folder, "-", "failed-files")
            failed_card.unlink()
            for case in ("changed-card", "old-list", "retry-gone"):
                changed_card = folder / f"{kind}-{case}.img"
                run(formatter, kind, changed_card)
                run(ROOT / "build/games-covers-image", changed_card, changed_source, "seed", "network-media")
                run(ROOT / args.binary, changed_card, folder, "-", case)
                changed_card.unlink()
            frogger_card = folder / f"{kind}-frogger.img"
            run(formatter, kind, frogger_card)
            run(ROOT / "build/games-covers-image", frogger_card, frogger_source, "seed", "network-media")
            run(ROOT / args.binary, frogger_card, folder, "-", "frogger")
            frogger_card.unlink()
            for case, fixture in (("revolt", manual_source), ("bmx", bmx_source),
                                  ("bmx-stall", bmx_source), ("bmx-exhaust", bmx_source)):
                manual_card = folder / f"{kind}-{case}.img"
                run(formatter, kind, manual_card)
                run(ROOT / "build/games-covers-image", manual_card, fixture, "seed", "network-media")
                run(ROOT / args.binary, manual_card, folder, "-", case)
                if case == "bmx-exhaust":
                    # Both cold runs begin with the same failed report and ten good pages.
                    retry_card = folder / f"{kind}-retry.img"
                    copyfile(manual_card, retry_card)
                    run(ROOT / args.binary, retry_card, folder, "-", "bmx-retry")
                    retry_card.unlink()
                    run(ROOT / args.binary, manual_card, folder, "-", "bmx-resume")
            loose_card = folder / (kind + "-loose.img")
            run(formatter, kind, loose_card)
            run(ROOT / "build/games-covers-image", loose_card, loose_source, "seed", "network-media")
            run(ROOT / args.binary, loose_card, folder, "-", "loose")
            cleanup_card = folder / (kind + "-cleanup.img")
            run(formatter, kind, cleanup_card)
            run(ROOT / args.binary, cleanup_card, folder, "-", "cleanup")
            group_card = folder / (kind + "-discs.img")
            run(formatter, kind, group_card)
            run(ROOT / "build/games-covers-image", group_card, disc_source, "seed", "network-media")
            run(ROOT / args.binary, group_card, folder, "-", "discs")


if __name__ == "__main__":
    main()
