#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run from the root of the K-UI checkout with boot-ids.tsv beside this file.

The title and product pairs come from library-compat-world.md. Markets
come from the matched releases. Only two two-disc releases need a disc
number. Test both disc assignments explicitly. Other numbers stay unknown.
The expected one-based source IDs and file digests come from the 16 Dec
preview audit, before adding the sources to the K-UI manifest.
"""
import csv
import ctypes as C
import json
from pathlib import Path
import subprocess
import tempfile


class Identity(C.Structure):
    _fields_ = [
        ("title", C.c_char * 129), ("product", C.c_char * 11),
        ("version", C.c_char * 7), ("region", C.c_char * 9),
        ("number", C.c_uint), ("total", C.c_uint),
        ("format", C.c_uint), ("media", C.c_uint),
    ]


def check(lib):
    name, index = lib.kui_internet_cover_name, lib.kui_internet_avc_index
    name.argtypes = index.argtypes = [C.POINTER(Identity)]
    name.restype, index.restype = C.c_char_p, C.c_uint
    evidence = Path("docs/library-compat-world.md").read_text(encoding="utf-8")
    manifest = json.loads(Path("config/media-avc/catalog.json").read_text(encoding="utf-8"))
    with Path(__file__).with_name("boot-ids.tsv").open(encoding="utf-8") as file:
        rows = list(csv.DictReader(file, delimiter="\t"))
    releases, indices, exclusions = set(), set(), set()
    for row in rows:
        title, product = row["title"], row["product"]
        assert f"| {title} | {product} |" in evidence, row
        disc = Identity(title.encode(), product.encode(), b"", row["region"].encode(),
                        int(row["number"]), int(row["total"]))
        release, source = row["expected"], int(row["index"])
        got = (name(C.byref(disc)) or b"").decode(), index(C.byref(disc))
        assert got == (release, source), (product, title, got, release, source)
        if not source:
            exclusions.add(title)
            continue
        entry = manifest[source - 1]
        assert entry["sha256"] == row["sha256"] and release in entry["releases"], row
        releases.add(release)
        indices.add(source)
        if disc.total:
            disc.number = 0
            assert not name(C.byref(disc)) and not index(C.byref(disc)), row
    assert len(rows) == 97 and len(releases) == 92 and len(exclusions) == 5
    assert indices == set(range(79, 168))
    assert len({manifest[i - 1]["sha256"] for i in indices}) == 89
    print("PASS 92 releases, 89 indexed sources, 5 related discs excluded, 2 disc pairs reject unknown numbers.")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Checks require Python assertions")
    with tempfile.TemporaryDirectory() as temp:
        so = Path(temp) / "cover.so"
        subprocess.run(["cc", "-std=c11", "-O2", "-fPIC", "-shared", "-Iinclude",
                        "-I.deps/fatfs/source", "src/apps/internet_cover.c",
                        "src/apps/internet_extra.c", "-o", so], check=True)
        check(C.CDLL(str(so)))
