#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter GD STOP study: the owner's launch records 59-65.

usage: python3 -I launch_records.py <repo>

Reads the committed launch-timing.txt of 19 December 2026 (late-2) and
prints, for records 59 to 65, which reader and module each launch used.
"""
import hashlib
import os
import sys

REPO = sys.argv[1]
PATH = "docs/evidence/cdda-all-tests-19dec/console-2026-12-19/late-2/launch-timing.txt"
SHA = "5ba395fcf614839d26c40b41e9a66959532ce0cbf89201a8182d3d6d73015d11"
FIELDS = ("build", "image", "state", "product", "reader", "virtual_vmu",
          "source_module_path", "source_module_build", "metric.module_crc32",
          "metric.module_bytes", "metric.program_bytes")

data = open(os.path.join(REPO, PATH), "rb").read()
if hashlib.sha256(data).hexdigest() != SHA:
    sys.exit("launch-timing.txt differs from the hash this study read")
records = []
for line in data.decode("utf-8").splitlines():
    if line.startswith("KUI native UI launch timing v1"):
        records.append({})
        continue
    if records and ":" in line:
        key, value = line.split(":", 1)
        if key in FIELDS and key not in records[-1]:
            records[-1][key] = value.strip()

print("# %s" % PATH)
print("# SHA-256 %s; %d records" % (SHA, len(records)))
print("# record | image folder | product | state | reader | module path | module build | "
      "module CRC-32 | module bytes | program bytes")
for number in range(59, 66):
    r = records[number - 1]
    image = r.get("image", "-")
    folder = image.rsplit("/", 2)[-2] if image.count("/") >= 2 else image
    print("%d | %s | %s | %s | %s | %s | %s | %s | %s | %s" % (
        number, folder, r.get("product", "-"), r.get("state", "-"), r.get("reader", "-"),
        r.get("source_module_path", "-"), r.get("source_module_build", "-"),
        r.get("metric.module_crc32", "-"), r.get("metric.module_bytes", "-"),
        r.get("metric.program_bytes", "-")))
    if r.get("build") != "8132389774cc":
        sys.exit("record %d names K-UI %s" % (number, r.get("build")))
