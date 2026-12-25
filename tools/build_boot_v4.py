#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Encode one approved V4 disc backdrop using the normal RGB565 boot codec."""
import argparse
import hashlib
from pathlib import Path

from build_splash import ROOT, RGB565_FRAME, art_file, decode_png

ART = {
    "LastTrain": ("kui_last_train", "256fe639d9dd1c2ece7a0e5b0c0743f9e4e7d42fc6214a8b5a7001aebf79e024"),
    "Afterglow": ("kui_afterglow", "adc40f4f0c88276d0737c2f3ef3c0c5ea06acaeb06fd1514f22be93af568361c"),
    "NightShift": ("kui_night_shift", "aba7e612e36e030c091e48a96e48404da021fa6c69b79907525204020b3aface"),
}


def frame(name):
    data = (ROOT / "resources/branding/boot-v4" / (name + ".png")).read_bytes()
    if hashlib.sha256(data).hexdigest() != ART[name][1]:
        raise ValueError(f"Unexpected V4 artwork: {name}")
    pixels = decode_png(data)
    if len(set(pixels)) <= 256:
        raise ValueError(f"Too few RGB565 colors in {name}")
    return RGB565_FRAME.pack(*pixels)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=ART)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    art_file(args.output, ART[args.name][0], frame(args.name))
