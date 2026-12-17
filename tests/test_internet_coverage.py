#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay the checked-in disc identities against the production media resolver.

This checks URL selection without contacting any host. The evidence omits disc
numbers, so never infer one from the order, display title or version. Run with
--report FILE to see individual gaps and inspect changes between revisions.
"""
import argparse
import csv
import ctypes as C
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from test_internet_cover_live import DiscIdentity, ROOT

CORPUS = ROOT / "docs/evidence/cd-audio-corpus-2026-11-20/games.json"
MANUAL, PREVIEW = 1, 2


def resolve(library, games):
    lib = C.CDLL(str(library))
    identity = C.POINTER(DiscIdentity)
    buffer = [C.c_char_p, C.c_size_t]
    counter = C.POINTER(C.c_uint)
    for function, result, arguments in (
        (lib.kui_internet_cover_name, C.c_char_p, [identity]),
        (lib.kui_internet_cover_url, C.c_bool, [identity, *buffer]),
        (lib.kui_internet_extra_url, C.c_bool, [identity, C.c_int, *buffer]),
        (lib.kui_internet_preview_fallback_url, C.c_bool, [identity, counter, *buffer, counter]),
        (lib.kui_internet_manual_pages, C.c_uint, [identity]),
        (lib.kui_internet_manual_page_url, C.c_bool, [identity, C.c_uint, *buffer]),
    ):
        function.restype, function.argtypes = result, arguments
    for game in games:
        key = DiscIdentity(*(game[field].encode() for field in ("title", "product", "version", "region")))
        disc = C.byref(key)
        url = C.create_string_buffer(768)
        release = lib.kui_internet_cover_name(disc)
        art = lib.kui_internet_cover_url(disc, url, len(url))
        video = lib.kui_internet_extra_url(disc, PREVIEW, url, len(url))
        if not video:
            attempt, start = C.c_uint(), C.c_uint()
            video = lib.kui_internet_preview_fallback_url(disc, C.byref(attempt), url, len(url), C.byref(start))
        pages = lib.kui_internet_manual_pages(disc)
        if pages:
            assert lib.kui_internet_manual_page_url(disc, pages - 1, url, len(url)), game["id"]
        manual = pages > 0 or lib.kui_internet_extra_url(disc, MANUAL, url, len(url))
        yield (game["id"], game["region"], game["product"], game["title"],
               release.decode() if release else "-", int(art), int(video), int(manual))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory() as temp:
        library = Path(temp) / "resolver.so"
        subprocess.run(["cc", "-std=c11", "-shared", "-fPIC", "-Iinclude", "-I.deps/fatfs/source",
                        "src/apps/internet_cover.c", "src/apps/internet_extra.c", "-o", library],
                       cwd=ROOT, check=True)
        rows = list(resolve(library, json.loads(CORPUS.read_text())))
    if args.report:
        with args.report.open("w", newline="") as output:
            writer = csv.writer(output, dialect="excel-tab", lineterminator="\n")
            writer.writerow(("ID", "Region", "Product", "Boot title", "Release", "Box", "Preview", "Manual"))
            writer.writerows(rows)
    assert len(rows) == 426
    counts = [sum(row[column] for row in rows) for column in (5, 6, 7)]
    for name, actual, minimum in zip(("box", "preview", "manual"), counts, (385, 297, 169)):
        print(f"{name} sources resolved for {actual}/{len(rows)} disc records")
        assert actual >= minimum, f"Review {name} coverage against the previous resolver"


if __name__ == "__main__":
    main()
