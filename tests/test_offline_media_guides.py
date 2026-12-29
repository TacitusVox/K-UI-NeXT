#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild and run a network-free host replay against disposable, read-only cards."""
import argparse
import concurrent.futures
from hashlib import sha256
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--repo", type=Path, default=HERE.parent)
parser.add_argument("--guides", type=Path, default=None)
parser.add_argument("--temp", type=Path, default=Path(tempfile.gettempdir()))
# Under unittest discovery its arguments are not this script's: use the
# defaults, and run the replay in its own process (OfflineMediaGuides below).
args = parser.parse_args(None if __name__ == "__main__" else [])
ROOT = args.repo.resolve()
GUIDES = args.guides.resolve() if args.guides else ROOT / "resources/distribution/assets/guides"
args.temp.mkdir(parents=True, exist_ok=True)
if __name__ == "__main__":
    os.environ.update(TMPDIR=str(args.temp.resolve()), ASAN_OPTIONS="detect_leaks=0:abort_on_error=1", UBSAN_OPTIONS="halt_on_error=1")
sys.path.insert(0, str(ROOT / "tests"))
from games_fixture import make_fixture
from test_games_library_images import private_formatter


def run(argv, **kwargs):
    subprocess.run(argv, check=True, timeout=150, **kwargs)


def build(folder):
    # Read the host recipe without executing it. Compile only cc commands, replace
    # every output and object path, and resolve inputs from a private build cwd.
    recipe = subprocess.check_output(["make", "-nB", "build/bba-media-integration"],
                                     cwd=ROOT, text=True).replace("\\\n", " ")
    commands = []
    for line in recipe.splitlines():
        v = shlex.split(line)
        if not v or "-o" not in v or v[0] not in ("cc", "gcc", "clang"):
            continue
        output = v[v.index("-o")+1]
        assert output.startswith("build/")
        (folder / output).parent.mkdir(parents=True, exist_ok=True)
        for n, arg in enumerate(v):
            if arg.startswith("-I"):
                v[n] = "-I" + str(ROOT / arg[2:])
            elif arg == "tests/bba_media_integration.c":
                v[n] = str(HERE / "offline_media_guides.c")
            elif arg.startswith("build/"):
                v[n] = str(folder / arg)
            elif arg.endswith((".c", ".h")):
                v[n] = str(ROOT / arg)
        if output.endswith(".o"):
            commands.append(v + ["-fno-pie"])
        else:
            assert output == "build/bba-media-integration"
            link = v + ["-I" + str(ROOT / "tests"), "-I" + str(folder), "-fno-pie", "-no-pie",
                        "-fno-sanitize-recover=all", "-Wl,--wrap=kui_media_report_begin,--wrap=kui_media_report_add,"
                        "--wrap=kui_media_marks_append,--wrap=fwrite"]
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as p:
        list(p.map(lambda v: run(v, cwd=folder), commands))
    run(link, cwd=folder)
    return folder / "build/bba-media-integration"


def digest(file):
    h = sha256()
    with file.open("rb") as f:
        while buf := f.read(1024*1024):
            h.update(buf)
    return h.digest()


def fixture(folder):
    books = json.loads((ROOT / "config/quick-guides.json").read_text())
    assert len(books) == len({x["key"] for x in books}) >= 24
    # Product codes from the 17 December scan. Keep this regression check
    # independent of the fixture generated from the distribution catalogue.
    assert {("T42401M", "2ff264e1"), ("T2204M", "8d87b6e8"), ("HDR-0050", "d753fffa")} <= {
        (b["product"], b["key"]) for b in books if b["region"] == "J"
    }
    assert any(b["product"] == "T-45003D50" and b["key"] == "757125ab" and
               b["region"] == "E" and b.get("version") == "V1.002" for b in books)
    data = folder / "seed"
    data.mkdir()
    out = []
    for i, b in enumerate(books):
        title, product, region = (b[x].encode("ascii") for x in ("title", "product", "region"))
        assert len(title) <= 128 and len(product) <= 10 and len(region) <= 8
        key = b["key"]
        assert len(key) == 8 and all(c in "0123456789abcdef" for c in key)
        game = data / ("fixture%02d" % i)
        make_fixture(game, title)
        with (game / "track03.bin").open("r+b") as f:
            f.seek(16 + 48)
            f.write(region.ljust(8) + b"0000000 " + product.ljust(10))
            if "version" in b:
                version = b["version"].encode("ascii")
                assert len(version) == 6
                f.write(version)
        guide = key + ".kdm"
        shutil.copyfile(GUIDES / guide, data / guide)
        out.append('{"%s","%s","%s",%d},\n' % (key, game.name, b["product"], len(b["pages"])))
    (folder / "expected.inc").write_text("".join(out))
    (data / "sentinel").write_bytes(b"Synthetic unrelated fixture, no personal data.\n")
    (data / "short.kdm").write_bytes((data / (books[1]["key"] + ".kdm")).read_bytes()[:-1])
    (data / "stored.pdf").write_bytes(b"%PDF-1.4\n" + bytes(128) + b"\n%%EOF\n")
    return data


def main():
    with tempfile.TemporaryDirectory(dir=args.temp.resolve(), prefix="run-") as tmp:
        folder = Path(tmp)
        fixture_dir = fixture(folder)
        fmt = private_formatter(folder)
        binary = build(folder)
        for fs in ("fat32", "exfat"):
            image = folder / (fs + ".img")
            run([fmt, fs, image], cwd=folder)
            run([binary, image, fixture_dir, "seed"], cwd=folder)
            original = digest(image)
            image.chmod(0o400)
            run([binary, image, fixture_dir, "read"], cwd=folder)
            assert digest(image) == original
            print(f"PASS {fs} full image identical after replay (including media, saves and reports)", flush=True)
            image.unlink()
            run([fmt, fs, image], cwd=folder)
            run([binary, image, fixture_dir, "seed-edge"], cwd=folder)
            original = digest(image)
            image.chmod(0o400)
            run([binary, image, fixture_dir, "read-edge"], cwd=folder)
            assert digest(image) == original
            print(f"PASS {fs} second read-only image identical after edge cases", flush=True)
            image.unlink()


if __name__ == "__main__":
    main()
else:
    import unittest

    class OfflineMediaGuides(unittest.TestCase):
        def test_replay(self):
            subprocess.run([sys.executable, "-B", str(Path(__file__).resolve())], check=True)
