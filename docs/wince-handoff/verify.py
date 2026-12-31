#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the WinCE handoff and optionally replay reader patches in a private index."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent


def require(value, reason):
    if not value:
        raise SystemExit("Invalid handoff: " + reason)


def verify_files():
    seen = set()
    archives = 0
    for line in (HERE / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split("  ", 1)
        path = HERE / name
        require(name not in seen and path.is_file() and HERE in path.resolve().parents, name)
        seen.add(name)
        require(hashlib.sha256(path.read_bytes()).hexdigest() == digest, name)
        if name.endswith(".zip"):
            with zipfile.ZipFile(path) as z:
                require(len(z.namelist()) == len(set(z.namelist())), name)
                require(z.testzip() is None, name)
            archives += 1
        if name.endswith(".tar.xz"):
            with tarfile.open(path, "r:xz") as t:
                require(t.getmembers(), name)
            archives += 1
    print(f"Verified {len(seen)} file hashes and {archives} archives.")


def verify_history():
    data = json.loads((HERE / "snapshots.json").read_bytes())
    base = data["base"]
    with tempfile.TemporaryDirectory() as work:
        env = dict(os.environ, GIT_INDEX_FILE=str(Path(work) / "index"))

        def git(*args, patch=None):
            cmd = ["git", "-c", "core.sparseCheckout=false", *args]
            return subprocess.check_output(cmd, cwd=HERE.parents[1], env=env,
                                           input=patch).decode().strip()

        prev = base
        for entry in data["snapshots"]:
            stage = entry["stage"]
            sha = entry["sha"]
            require(git("rev-parse", sha + "^") == prev, stage + " parent")
            require(git("rev-parse", sha + "^{tree}") == entry["tree"], stage + " tree")
            with zipfile.ZipFile(HERE / "source" / entry["kit"]) as z:
                patch = z.read(entry["patch"])
            require(hashlib.sha256(patch).hexdigest() == entry["patch_sha256"], stage + " diff")
            git("read-tree", base)
            git("apply", "--cached", "--whitespace=nowarn", "-", patch=patch)
            require(git("write-tree") == entry["tree"], stage + " replay")
            prev = sha
        print(f"Replayed {len(data['snapshots'])} source snapshots.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--history", action="store_true", help="Requires the handoff Git history")
    args = parser.parse_args()
    verify_files()
    if args.history:
        verify_history()
