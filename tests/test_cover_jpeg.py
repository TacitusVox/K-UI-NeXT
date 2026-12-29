#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Full-size baseline JPEG through the native block reader and K-UI scaling."""
import os
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]


def manual_pages(folder, env):
    """A page that does not fit as a whole image is read the way a wide spread is."""
    runner, source = folder / "read-page", folder / "page.jpg"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-Iinclude", "-I.deps/fatfs/source",
                    "tests/manual_jpeg_host.c", "src/apps/cover_jpeg.c", "src/apps/cover_image.c",
                    "third_party/tjpgd/tjpgd.c", "src/core/game_cover.c", "src/core/data.c",
                    "src/core/destination.c", "-Wl,--wrap=malloc,--wrap=free,--wrap=realloc",
                    "-lm", "-o", runner], cwd=ROOT, check=True)
    ok, large, corrupt, memory = 0, 2, 3, 4
    whole, small = folder / "whole.rgb565", folder / "small.rgb565"

    def run(heap, status, channels, pixels=None):
        words = [runner, source, str(heap), str(status), str(channels)]
        return int(subprocess.run(words + ([pixels] if pixels else []), check=True, env=env,
                                  stdout=subprocess.PIPE).stdout)

    def page(width, height, mode="RGB"):
        ramp = Image.linear_gradient("L")
        bands = (ramp, ramp.rotate(90), ramp.rotate(180))
        picture = Image.merge("RGB", bands).resize((width, height), Image.BICUBIC)
        draw = ImageDraw.Draw(picture)
        for i in range(12):
            draw.text((width//10, (i+1)*height//14), f"Press the A Button to jump {i}", fill="black")
        return picture.convert(mode)

    for size, mode, options in (((1024, 1024), "RGB", {}), ((745, 1024), "RGB", {"subsampling": 0}),
                                ((641, 903), "RGB", {}), ((800, 1000), "L", {})):
        page(*size, mode).save(source, quality=88, **options)
        peak = run(0, ok, 3, whole)
        assert run(peak, ok, 3) == peak      # Enough memory: the decoder and its output stay as they are.
        need = size[0]*size[1]*2+16384
        assert run(peak-1, ok, 2, small) <= peak-1
        assert run(need, ok, 2) == need
        run(need-1, memory, 0)
        a, b = (struct.unpack(f"<{size[0]*size[1]}H", p.read_bytes()) for p in (whole, small))
        for shift, mask in ((11, 31), (5, 63), (0, 31)):
            error = [abs((x >> shift & mask)-(y >> shift & mask)) for x, y in zip(a, b)]
            assert sum(error)/len(error) < 1, (size, mode, shift, sum(error)/len(error))
    # What only the whole-image decoder can read, or the reader would refuse, stays a memory error.
    page(1000, 1000).save(source, quality=88, progressive=True)
    run(0, ok, 3)
    run(3000000, memory, 0)
    page(900, 1200).save(source, quality=88)
    run(3000000, memory, 0)
    # A damaged page is still a damaged page, and a wide spread is read as before.
    page(1024, 1024).save(source, quality=88)
    data = source.read_bytes()
    # The scan's last header byte. TJpgDec would not notice it.
    scan = data.index(b"\xff\xda")+13
    source.write_bytes(data[:scan]+b"\x10"+data[scan+1:])
    run(0, corrupt, 0)
    run(3000000, corrupt, 0)
    page(1344, 720).save(source, quality=88)
    run(0, ok, 2)
    run(1344*720*2+16384, ok, 2)
    page(1400, 700).save(source, quality=88)
    run(0, large, 0)
    print("PASS manual pages: whole image, RGB565 when memory is short, progressive, damaged and oversized pages")


def main():
    with tempfile.TemporaryDirectory(prefix="kui-cover-jpeg-") as temp:
        folder = Path(temp)
        runner = folder / "read-jpeg"
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                        "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", "-Iinclude", "-I.deps/fatfs/source",
                        "tests/cover_jpeg_host.c", "src/apps/cover_jpeg.c", "src/apps/cover_image.c",
                        "third_party/tjpgd/tjpgd.c", "src/core/game_cover.c",
                        "src/core/data.c", "src/core/destination.c", "-lm", "-o", runner],
                       cwd=ROOT, check=True)
        source, pixels = folder / "source.jpg", folder / "pixels.rgb565"
        env = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0"}

        def run(mode):
            subprocess.run([runner, source, pixels, mode], check=True, env=env)

        def tiled(width, height):
            pic = Image.new("RGB", (width, height), "red")
            draw = ImageDraw.Draw(pic)
            for bounds, color in [((width//2, 0, width, height//2), "lime"),
                                  ((0, height//2, width//2, height), "blue"),
                                  ((width//2, height//2, width, height), "white")]:
                draw.rectangle(bounds, fill=color)
            return pic

        for w, h in ((4096, 2160), (2160, 3840), (4096, 4096)):
            picture = tiled(w, h)
            picture.save(source, quality=91)
            run("ok")
            samples = struct.unpack("<39552H", pixels.read_bytes())
            offset = 0
            for edge in (160, 104, 56):
                plane = samples[offset:offset+edge**2]
                offset += edge**2
                dw = max(1, round(edge*min(1, w/h)))
                dh = max(1, round(edge*min(1, h/w)))
                left, top = (edge-dw)//2, (edge-dh)//2
                for x, y, target in ((1, 1, 0xf800), (3, 1, 0x07e0),
                                     (1, 3, 0x001f), (3, 3, 0xffff)):
                    actual = plane[(top+dh*y//4)*edge+left+dw*x//4]
                    for shift, mask in ((0, 31), (5, 63), (11, 31)):
                        assert abs(((actual >> shift) & mask)-((target >> shift) & mask)) <= 1
                if w != h:
                    assert plane[0] == 0x0864

        run("cancel")
        run("io")
        valid = source.read_bytes()
        source.write_bytes(valid[:len(valid)//2]+b"\xff\xd9")
        run("invalid")
        source.write_bytes(valid[:-2])
        run("invalid")
        frame = valid.index(b"\xff\xc0")
        source.write_bytes(valid[:frame+7] + b"\x10\x01" + valid[frame+9:])
        run("invalid")
        picture.save(source, progressive=True)
        run("invalid")
        picture.thumbnail((192, 192))
        picture.save(source, progressive=True)
        run("small")
        manual_pages(folder, env)
    print("PASS streamed 4K JPEG portrait, landscape, square, bounds, incomplete, cancellation and SD errors")


if __name__ == "__main__":
    main()
