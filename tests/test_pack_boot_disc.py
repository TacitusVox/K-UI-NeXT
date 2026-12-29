#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/pack_boot_disc.py: what goes into a pack and what is refused.
With an output folder: also writes two versions of a small tree as packs for
tests/run_boot5_folder.sh.   test_pack_boot_disc.py [FOLDER]"""
import hashlib
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import pack_boot_disc as packer
from runtime_package import envelope


def program(build, size, seed, role=None):
    payload = bytearray(random.Random(seed).randbytes(size))
    if role:
        words = [0x4249554B, 0x4749524F, 2, role] + [0] * 8
        payload[64:116] = struct.pack("<13I", *words, ~sum(words) & 0xFFFFFFFF)
    return envelope(bytes(payload), size, build)


def tree(build, seed):
    noise = random.Random(seed)
    kui = program(build, 9000, seed)
    files = {"runtime.kui": kui, "boot.kui": kui, "tools.kui": program("cccccccccccc", 5000, 7, role=2),
             "apps/games/one.kui": program(build, 3000, seed + 1), "apps/games/two.kui": program("dddddddddddd", 2052, seed + 2),
             "apps/music/song.ogg": noise.randbytes(2049), "apps/games/x-helper.bin": noise.randbytes(1),
             "assets/theme.bin": b"the same in both versions" * 100}
    # Enough names that the list is longer than one sector.
    files.update({"assets/covers/set-%02d.bin" % i: noise.randbytes(40 + i) for i in range(30)})
    return files


def refused(call, words):
    try:
        call()
    except ValueError as error:
        assert words in str(error), (words, str(error))
        return
    raise AssertionError("not refused: " + words)


def main(folder):
    made, sha = "27 Dec 2026 01:02 CST", "ab" * 32
    a = tree("aaaaaaaaaaaa", 1)
    pack = packer.build(a, made, sha)
    files, facts = packer.read(pack)
    assert files == a and facts == {"kui": "aaaaaaaaaaaa", "made": made, "source": sha, "bytes": len(pack), "files": len(a)}
    assert len(pack) % 2048 == 0 and pack.count(a["runtime.kui"]) == 1      # boot.kui shares its place
    for name in ("recovery.kui", "bootdisc.kui", "bootdisc-test.kui", "disc-pack.bin"):
        refused(lambda: packer.build({**a, name: a["runtime.kui"]}, made, sha), "only a hand")
    for name in ("../x.kui", "apps/games/settings.bin", "banks/a.kui", "apps/games/a-session.bin", "Games/x.gdi", "firmware/x"):
        refused(lambda: packer.build({**a, name: b"x"}, made, sha), "not one of")
    refused(lambda: packer.build({**a, "boot.kui": program("eeeeeeeeeeee", 9000, 5)}, made, sha), "differ")
    refused(lambda: packer.build({**a, "tools.kui": program("cccccccccccc", 5000, 7)}, made, sha), "not the tools program")
    refused(lambda: packer.build({**a, "tools.kui": program("cccccccccccc", 5000, 7, role=1)}, made, sha), "not the tools program")
    refused(lambda: packer.build({**a, "apps/games/one.kui": a["apps/games/one.kui"][:-1]}, made, sha), "")
    refused(lambda: packer.build({**a, "assets/none.bin": b""}, made, sha), "empty")
    refused(lambda: packer.build({k: v for k, v in a.items() if k != "runtime.kui"}, made, sha), "needs")
    refused(lambda: packer.build({**a, **{"assets/n%d.bin" % i: b"x" for i in range(512)}}, made, sha), "too many")
    refused(lambda: packer.build({**a, "assets/big.bin": bytes(64 * 1024 * 1024)}, made, sha), "64 MiB")

    # The command line: two ZIPs, the later one counts; the exchanged file is named.
    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        (work / "tools.kui").write_bytes(a["tools.kui"])
        b = tree("bbbbbbbbbbbb", 2)
        old = program("ffffffffffff", 700, 3)
        for name, prefix, members in (("full.zip", "KUI/", {**a, "tools.kui": old}),
                                      ("later.zip", "1-COPY/KUI/", {k: b[k] for k in ("runtime.kui", "boot.kui")})):
            with zipfile.ZipFile(work / name, "w") as z:
                z.writestr("README.txt", "x")
                z.writestr("2-BACK/KUI/runtime.kui", old)
                for path, data in members.items():
                    z.writestr(prefix + path, data)
        digest = {n: hashlib.sha256((work / n).read_bytes()).hexdigest() for n in ("full.zip", "later.zip")}
        base = [sys.executable, "-B", str(ROOT / "tools/pack_boot_disc.py"), "--tools", str(work / "tools.kui"),
                "--zip", str(work / "full.zip"), digest["full.zip"]]
        subprocess.run(base + ["--zip", str(work / "later.zip"), digest["later.zip"], "--output", str(work / "p.bin")],
                       check=True, capture_output=True)
        files, facts = packer.read((work / "p.bin").read_bytes())
        assert files == {**a, "runtime.kui": b["runtime.kui"], "boot.kui": b["runtime.kui"]} and facts["kui"] == "bbbbbbbbbbbb"
        listing = (work / "p.json").read_text()
        assert hashlib.sha256(old).hexdigest() in listing and listing.count('"path"') == len(a) + 1
        subprocess.run(base + ["--only", "runtime.kui", "boot.kui", "--output", str(work / "small.bin")], check=True, capture_output=True)
        assert set(packer.read((work / "small.bin").read_bytes())[0]) == {"runtime.kui", "boot.kui", "tools.kui"}
        wrong = subprocess.run(base[:-1] + ["0" * 64, "--output", str(work / "no.bin")], capture_output=True, text=True)
        assert wrong.returncode and "another ZIP" in wrong.stderr and not (work / "no.bin").exists()
    if folder:
        Path(folder, "a.bin").write_bytes(pack)
        Path(folder, "b.bin").write_bytes(packer.build(tree("bbbbbbbbbbbb", 2), made, sha))
    print("PASS pack tool: the tree byte for byte, one place for boot.kui and runtime.kui, every refusal, later ZIPs over earlier ones")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else None)
