#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build offline KDM1 pages from original short K-UI guides. Requires Pillow and Noto Sans CJK JP."""
import argparse
import io
import json
from pathlib import Path
import struct

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]


def key(name):
    value = 2166136261
    for byte in name.encode():
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return f"{value:08x}"


def page(book, rows, fonts):
    # Match the viewer at 1:1. The reader uses nearest-neighbour sampling.
    bg, text, accent = "#0C172B", "#F7FAFF", "#71E8EE"
    im = Image.new("RGB", (576, 390), bg)
    draw = ImageDraw.Draw(im)

    def font(size, bold=True):
        return ImageFont.truetype(str(fonts / ("NotoSansCJK-" + ("Bold" if bold else "Regular") + ".ttc")), size)

    def line(x, y, label, face, ink, right=False):
        box = draw.textbbox((x, y), label, font=face, anchor="rs" if right else "ls")
        if box[0] < 10 or box[2] > 566 or box[1] < 0 or box[3] >= 390:
            raise ValueError(f"Guide text outside the display: {label}")
        draw.text((x, y), label, font=face, fill=ink, anchor="rs" if right else "ls")

    draw.rectangle((0, 0, 575, 84), fill="#173864")
    draw.rectangle((0, 0, 5, 84), fill=accent)
    line(21, 28, "K-UI    /    QUICK GUIDE", font(16), accent)
    region = dict(E="Europe", J="Japan", U="USA")[book["region"]]
    line(554, 28, region + "    /    " + book["product"], font(16), "#D5E6FE", True)
    title = book["display"]
    size = next(i for i in range(31, 22, -1) if font(i).getlength(title) <= 535)
    line(20, 68, title, font(size), text)
    body = font(19, False)
    for i, (heading, paragraph) in enumerate(rows):
        top = 85 + i * 101
        if i:
            draw.line((21, top, 555, top), fill="#314867")
        line(21, top + 26, heading, font(19), accent)
        lines = [""]
        for word in paragraph.split():
            trial = (lines[-1] + " " + word).strip()
            if body.getlength(trial) > 534:
                lines.append(word)
            else:
                lines[-1] = trial
        if len(lines) > 3:
            raise ValueError(f"Too much text for {title}: {paragraph}")
        for j, part in enumerate(lines):
            line(21, top + 50 + j * 22, part, body, text)
    out = io.BytesIO()
    im.save(out, format="JPEG", quality=92, subsampling=0, optimize=True)
    return out.getvalue()


def build(dst, fonts):
    books = json.loads((ROOT / "config/quick-guides.json").read_text(encoding="utf-8"))
    dst.mkdir(parents=True, exist_ok=True)
    last = ""
    for book in books:
        name = key(book["release"])
        if name != book["key"] or name <= last:
            raise ValueError(f"Invalid or duplicate release {name}")
        last = name
        pages = [page(book, rows, fonts) for rows in book["pages"]]
        offsets = [8 + 4 * (len(pages) + 1)]
        for data in pages:
            offsets.append(offsets[-1] + len(data))
        table = struct.pack("<4sI" + "I" * len(offsets), b"KDM1", len(pages), *offsets)
        (dst / (name + ".kdm")).write_bytes(table + b"".join(pages))
        print(name, len(pages), offsets[-1], book["display"])


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("output", type=Path)
    ap.add_argument("--fonts", type=Path, default=Path("/usr/share/fonts/opentype/noto"))
    args = ap.parse_args()
    build(args.output, args.fonts)
