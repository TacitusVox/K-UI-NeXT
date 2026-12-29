#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Encode one backdrop of boot disc 4 or 5 using the normal RGB565 boot codec."""
import argparse
import hashlib
from pathlib import Path

from build_splash import ROOT, RGB565_FRAME, art_file, decode_png

ART = {
    "LastTrain": ("kui_last_train", "256fe639d9dd1c2ece7a0e5b0c0743f9e4e7d42fc6214a8b5a7001aebf79e024"),
    "Afterglow": ("kui_afterglow", "adc40f4f0c88276d0737c2f3ef3c0c5ea06acaeb06fd1514f22be93af568361c"),
    "NightShift": ("kui_night_shift", "aba7e612e36e030c091e48a96e48404da021fa6c69b79907525204020b3aface"),
}
# The owner's pictures of 26 December 2026, scaled to 640x480; the originals
# are resources/incoming/2026-12-26/boot-pictures (docs/boot-disc-plan.md 2.19).
ART_V5 = {
    "CoastRoad": ("kui_coast_road", "10ddb0c547232f625abc1f1f71f96b869a77568e28d36ba9ad7f8aaad190c679"),
    "RedUmbrella": ("kui_red_umbrella", "a72cdc51a05678bd70fc6a16f1cf3b4cfa469a4bbc948625e0097e6a5e742579"),
    "Lighthouse": ("kui_lighthouse", "320f737eed0edb403761a494db935b9ac81a582d608f9a9db08a204b8148bdf9"),
    "NightDesk": ("kui_night_desk", "41a2e85fc32274b026c9b010208d48089ce6b564556de68b0375e9c236473a7f"),
}


def frame(name):
    folder = "boot-v5" if name in ART_V5 else "boot-v4"
    data = (ROOT / "resources/branding" / folder / (name + ".png")).read_bytes()
    if hashlib.sha256(data).hexdigest() != (ART | ART_V5)[name][1]:
        raise ValueError(f"Unexpected artwork: {name}")
    pixels = decode_png(data)
    if len(set(pixels)) <= 256:
        raise ValueError(f"Too few RGB565 colors in {name}")
    return RGB565_FRAME.pack(*pixels)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=ART | ART_V5)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    art_file(args.output, (ART | ART_V5)[args.name][0], frame(args.name))
