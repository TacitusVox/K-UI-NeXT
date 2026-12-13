# SPDX-License-Identifier: GPL-3.0-only
"""inputs.py: full SHA-256, CRC-32 and size of each input this check read.

usage: python3 -I inputs.py <game folder> [<game folder> ...]
Prints one line per file: folder name, file, bytes, CRC-32, SHA-256.
It reads only 1ST_READ.BIN, IP.BIN and startup-info.json.
"""
import hashlib, os, sys, zlib

for folder in sys.argv[1:]:
    for name in ("1ST_READ.BIN", "IP.BIN", "startup-info.json"):
        path = os.path.join(folder, name)
        if not os.path.isfile(path):
            continue
        h, crc, size = hashlib.sha256(), 0, 0
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
                crc = zlib.crc32(chunk, crc)
                size += len(chunk)
        print(f"{os.path.basename(folder.rstrip('/'))} {name} {size} crc32={crc:08X} {h.hexdigest()}")
