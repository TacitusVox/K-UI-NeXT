#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the distributed stand-alone New reader: SCI3, runs and the call rule.

docs/bgcall-delivered.md. Since 22 December 2026 resources/distribution/apps/
games/retail-native-standalone.kui is the module the console ran in the call
rule's tests (docs/bgcall-result.md, docs/bgcall-games-result.md): build
8ba142e721b5 of Makefile.native-standalone-bgtime-test with KUI_BG_RUN=1. This
tool checks out --revision in a temporary worktree, builds that recipe there
with its gates, requires the VGA stage and requires the distributed bytes.
The output directory must be new.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from runtime_package import verify

ROOT = Path(__file__).resolve().parents[1]
RECIPE = "Makefile.native-standalone-bgtime-test"
BUILD_ID = "8ba142e721b5"
BUILD_DIR = "build/native-standalone-bgtime-test/run-1"
SHA256 = "0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0"
# The parent: the stand-alone reader every line shipped until 22 December
# 2026 (tools/build_vga_sd.py's output, build 5032d31d211d).
PARENT_SHA256 = "0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb"
NAME = "retail-native-standalone.kui"


def git(*args, cwd=ROOT):
    return subprocess.check_output(["git", *args], cwd=cwd)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--revision", default="HEAD")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    dest = args.output.resolve()
    if dest.exists() or args.jobs <= 0 or not shutil.which("sh-elf-gcc"):
        parser.error("use a new output directory, a positive jobs count and the SH toolchain on PATH")
    revision = git("rev-parse", "--verify", "--end-of-options", args.revision + "^{commit}").decode().strip()
    with tempfile.TemporaryDirectory(prefix="sd-runs-") as folder:
        tree = Path(folder) / "source"
        git("worktree", "add", "-q", "--detach", str(tree), revision)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            log = subprocess.run(["make", "-j", str(args.jobs), "-f", RECIPE, "KUI_BG_RUN=1",
                                  "BUILD_ID=" + BUILD_ID, "bgtime-gates"], cwd=tree,
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if log.returncode:
                raise SystemExit(log.stdout.decode(errors="replace")[-4000:] + "\nbuild or gates failed")
            symbols = subprocess.check_output(["sh-elf-nm", str(tree / BUILD_DIR / "stage.elf")])
            if b" T _kui_native_vga_handoff" not in symbols or b" b _native_vga_profile" not in symbols:
                raise SystemExit("missing VGA stage implementation")
            blob = (tree / BUILD_DIR / NAME).read_bytes()
            digest = hashlib.sha256(blob).hexdigest()
            if digest != SHA256:
                raise SystemExit(f"{NAME} {digest} is not the distributed {SHA256}")
            dest.mkdir(parents=True)
            (dest / NAME).write_bytes(blob)
            (dest / "build.log").write_bytes(log.stdout)
            (dest / "qualification.json").write_text(json.dumps(dict(
                revision=revision, recipe=RECIPE, build=BUILD_ID, sha256=digest, parent_sha256=PARENT_SHA256,
                runtime=verify(blob)), indent=2, sort_keys=True) + "\n")
        finally:
            git("worktree", "remove", "--force", str(tree))
    print("identical to resources/distribution:", NAME, digest)


if __name__ == "__main__":
    main()
