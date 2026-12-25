#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify references through the public media functions and actual release identities."""
import csv
import ctypes as C
import json
from pathlib import Path
import re
import subprocess
import tempfile

from test_avc_boot_ids import Identity

ROOT = Path(__file__).resolve().parents[1]
# Cover lookup is stubbed only for the exhaustive edition matrix. Exercise
# real IP title/product recognition in the separate guide test below.
PROBE = """
#include "internet_cover.c"
static const char *selected;
#define kui_internet_cover_name current_release
static const char *current_release(const struct kui_games_disc_identity *id) {
    (void)id;
    return selected;
}
#include "internet_extra.c"
#undef kui_internet_cover_name
void select_release(const char *name) { selected=name; }
int all_serials(void) {
    char key[12]={0};
    if(sizeof(struct cover_serial)!=12 || first_serial("61071640200")!=COUNT(cover_serials))
        return 0;
    for(size_t i=0; i<COUNT(cover_serials); ++i) {
        memcpy(key,cover_serials[i].key,10);
        size_t j=first_serial(key);
        if(j>i || serial_compare(j,key) || (j && !serial_compare(j-1,key))) return 0;
        if(i && serial_compare(i-1,key)>0) return 0;
        if(!*key || cover_serials[i].release>=COUNT(cover_releases)) return 0;
    }
    return 1;
}
uint32_t real_key(const struct kui_games_disc_identity *id) {
    return kui_media_release_key(kui_internet_cover_name(id));
}
"""


def run(lib):
    lib.kui_internet_manual_item.restype = C.c_char_p
    lib.kui_internet_preview_sample.restype = C.c_char_p
    lib.kui_internet_cover_name.restype = C.c_char_p
    lib.real_key.restype = C.c_uint32
    for name in ("manual_page_url", "manual_is_us_fallback", "extra_url", "preview_fallback_url"):
        getattr(lib, "kui_internet_" + name).restype = C.c_bool
    assert lib.all_serials()
    identity = C.byref(Identity())

    def lookup(name):
        raw = name.encode()
        lib.select_release(raw)
        item = lib.kui_internet_manual_item(identity)
        n = lib.kui_internet_manual_pages(identity)
        url = C.create_string_buffer(768)
        for page in range(n):
            assert lib.kui_internet_manual_page_url(identity, page, url, len(url))
            assert url.value == b"https://archive.org/download/%s/page/n%d_w512.jpg" % (item, page)
        assert not lib.kui_internet_manual_page_url(identity, n, url, len(url))
        preview = []
        if lib.kui_internet_extra_url(identity, 2, url, len(url)):
            preview.append(url.value)
        attempt, start = C.c_uint(), C.c_uint()
        while lib.kui_internet_preview_fallback_url(identity, C.byref(attempt), url, len(url), C.byref(start)):
            preview.append((url.value, start.value))
        idx = lib.kui_internet_avc_index(identity)
        if idx:
            preview.append(idx)
        return (item, n), preview, lib.kui_internet_preview_sample(raw), lib.kui_internet_manual_is_us_fallback(identity)

    with (ROOT / "resources/game-media/equivalents.tsv").open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    for row in rows:
        book, preview, label, us = lookup(row["release"])
        original, clip, _, _ = lookup(row["source"])
        if row["kind"] == "manual":
            assert us and book == original and book[0] == row["item"].encode(), row
        else:
            assert preview and preview == clip, row
            assert (b"full game" if row["kind"] == "trial" else b"region") in label, row

    books = json.loads((ROOT / "config/quick-guides.json").read_text(encoding="utf-8"))
    keys = re.findall("0x([0-9a-f]{8})u", (ROOT / "src/apps/quick_guides.inc").read_text())
    assert keys == sorted(set(keys)) == [b["key"] for b in books]
    for b in books:
        disc = Identity(b["title"].encode(), b["product"].encode(),
                        b.get("version", "").encode(), b["region"].encode())
        assert lib.kui_internet_cover_name(C.byref(disc)) == b["release"].encode()
        assert lib.real_key(C.byref(disc)) == int(b["key"], 16)
        if "version" in b:
            disc.version = b""
            assert not lib.kui_internet_cover_name(C.byref(disc))
        assert b["pages"] and all(len(p) == 3 for p in b["pages"])
    print("PASS", len(rows), "book and preview references,", len(keys), "guide identities")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Checks require Python assertions")
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "resolve.so"
        subprocess.run(["cc", "-O2", "-std=c11", "-shared", "-fPIC", "-Isrc/apps", "-Iinclude",
                        "-I.deps/fatfs/source", "-x", "c", "-", "-o", path], cwd=ROOT,
                       input=PROBE, text=True, check=True)
        run(C.CDLL(str(path)))
