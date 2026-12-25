#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare two capture-image builds and resume a job started by the older one."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import test_capture_compressed_images as capture
import verify_dump


def run_job(work, seed, start_binary, *, resume, fmt, hash_mode, sector_mode):
    image = work / "capture.img"
    shutil.copyfile(seed, image)
    layout = "single-data" if fmt in ("cso", "zso") else "six-track"
    disc = dict(layout=layout, mode=sector_mode)
    current = capture.BINARY
    try:
        capture.BINARY = str(start_binary)
        stops = ["stop-middle"] if resume else []
        capture.run(image, "new", *stops, opts=f"{fmt},{hash_mode},dma",
                    expected=3 if resume else 0, **disc)
    finally:
        capture.BINARY = current
    if resume:
        capture.run(image, "resume", opts="dma", **disc)
    output = capture.run(image, "verify", **disc)
    assert "WRITES 0" in output and "verified=1" in output, output
    with tempfile.TemporaryDirectory(dir=work) as destination:
        job = capture.export(image, Path(destination) / "jobs", **disc)
        assert verify_dump.verify(job)
        # A Stop can legitimately issue another checkpoint. All other files
        # must be byte-identical, including the manifest and descriptors.
        return {p.name: capture.digest(p) for p in job.iterdir()
                if not resume or not p.name.startswith("checkpoint-")}


def compare(work, seed, baseline, fmt, hash_mode, sector_mode):
    config = dict(fmt=fmt, hash_mode=hash_mode, sector_mode=sector_mode)
    previous = run_job(work, seed, baseline, resume=False, **config)
    fresh = run_job(work, seed, capture.BINARY, resume=False, **config)
    assert previous == fresh, (config, "changed output", previous, fresh)
    resumed = run_job(work, seed, baseline, resume=True, **config)
    published = {k: v for k, v in previous.items() if not k.startswith("checkpoint-")}
    assert published == resumed, (config, "changed after resume", published, resumed)
    print("PASS", fmt, hash_mode, "mode", sector_mode, len(previous),
          "files, including checkpoints. Original Verify and cross-version Resume exact.",
          "Manifest SHA256", previous["manifest.json"], flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path, help="Earlier build/capture-image binary")
    args = parser.parse_args()
    if not __debug__:
        parser.error("Run with Python assertions enabled")
    for name in ("KUI_TEST_SELECTED_JOB", "KUI_TEST_FOLDER_LABEL", "KUI_TEST_DISC_FILE",
                 "KUI_TEST_DISC_INFO", "KUI_TEST_DISC_VARIANT", "KUI_TEST_TITLE"):
        os.environ.pop(name, None)
    with tempfile.TemporaryDirectory(prefix="kui-compat-") as folder:
        work = Path(folder)
        seed = work / "master.img"
        with seed.open("wb") as volume:
            volume.truncate(256 * 1024**2)
        subprocess.run(["mkfs.fat", "-F", "32", str(seed)], check=True)
        capture.run(seed, "seed")
        for fmt in ("gdi", "cue", "cso", "zso", "chd", "cooked", "direct2048"):
            for hashes, mode in (("both", 1), ("crc32", 2)):
                compare(work, seed, args.baseline.resolve(), fmt, hashes, mode)


if __name__ == "__main__":
    main()
