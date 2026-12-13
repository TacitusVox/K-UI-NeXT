"""inputs.py: full SHA-256 and size of each input this study read.

Usage: python3 -I inputs.py <game folder> [<game folder> ...]
Prints one line per file: folder name, file, bytes, sectors, CRC-32, SHA-256.
It reads only 1ST_READ.BIN, IP.BIN and SOUND.BIN (when present).
"""
import hashlib, os, sys, zlib

for folder in sys.argv[1:]:
    for name in ("1ST_READ.BIN", "IP.BIN", "SOUND.BIN"):
        path = os.path.join(folder, name)
        if not os.path.isfile(path):
            continue
        h = hashlib.sha256()
        crc = 0
        size = 0
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
                crc = zlib.crc32(chunk, crc)
                size += len(chunk)
        sectors = (size + 0x7FF) >> 11
        print(f"{os.path.basename(folder.rstrip('/'))} {name} {size} "
              f"sectors=0x{sectors:X} crc32={crc:08X} {h.hexdigest()}")
