#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay Viva startup on a host. Inputs stay inside a temporary directory."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
HASHES = ("de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c",
           "9bece8e45247c89cebdf23a217b5ba74cb668efd27a9b9d03c8f80a886616c5f",
           "5f99adacb1af9c0648d9b64fdf48a4a6dc17d566bbafa105577da48ce891cb51")
def both(x, n=4):
    return x.to_bytes(n, "little") + x.to_bytes(n, "big")


def entry(lba, size, flags, name):
    d = bytearray(33+len(name)+(len(name) % 2 == 0))
    d[0] = len(d)
    d[2:10], d[10:18] = both(lba), both(size)
    d[18:25] = bytes([100, 1, 1, 0, 0, 0, 0])
    d[25], d[28:32], d[32], d[33:33+len(name)] = flags, both(1, 2), len(name), name
    return d


def sectors(tmp, rows, driver, title):
    """Synthetic ISO header, root and path tables. Only driver contents are needed."""
    dirs = {r["path"]: (r["lba"], r["bytes"]) for r in rows if r["flags"] & 2}
    dirs[""] = (45020, 2048 * (min((x[0] for x in dirs.values()), default=45024)-45020))
    pvd = bytearray(2048)
    pvd[:7] = b"\x01CD001\x01"
    pvd[8:40], pvd[40:72] = b"SEGA SEGAKATANA".ljust(32, b" "), title.encode().ljust(32, b" ")
    pvd[80:88], pvd[120:124], pvd[124:128] = both(549150), both(1, 2), both(1, 2)
    pvd[128:132], pvd[156:190], pvd[881] = both(2048, 2), entry(*dirs[""], 2, b"\0"), 1
    order = sorted(dirs, key=lambda s: (s.count("/"), s))
    with (tmp / "sectors").open("wb") as out:
        def put(lba, data):
            for j in range(0, len(data), 2048):
                out.write(struct.pack("<I", lba+j//2048)+data[j:j+2048].ljust(2048, b"\0"))

        for endian, lba in [("little", 45018), ("big", 45019)]:
            table = bytearray()
            for path in order:
                name = path.rpartition("/")[-1].encode() or b"\0"
                parent = 1+order.index(path.rpartition("/")[0])
                table += bytes([len(name), 0])+dirs[path][0].to_bytes(4, endian)
                table += parent.to_bytes(2, endian)+name+bytes(len(name) % 2)
            assert len(table) <= 2048
            put(lba, table)
        pvd[132:140] = both(len(table))
        pvd[140:144], pvd[148:152] = (45018).to_bytes(4, "little"), (45019).to_bytes(4, "big")
        put(45016, pvd)
        root = entry(*dirs[""], 2, b"\0")+entry(*dirs[""], 2, b"\1")
        for row in rows:
            path, flags = row["path"], row["flags"]
            if "/" in path:
                continue
            if path == "AUDIO64.DRV":
                assert row["bytes"] == len(driver)
                put(row["lba"], driver)
            rec = entry(row["lba"], row["bytes"], flags, path.encode()+(b"" if flags & 2 else b";1"))
            if len(root) % 2048 + len(rec) > 2048:
                root += bytes(-len(root) % 2048)
            root += rec
        assert len(root) <= dirs[""][1]
        put(dirs[""][0], root.ljust(dirs[""][1], b"\0"))


def load(tmp, game, source):
    with ZipFile(source) as outer:
        if "startup-info.json" in outer.namelist():
            z = outer
        else:
            member, = (x for x in outer.namelist() if x.startswith(f"games/{game}-"))
            z = ZipFile(io.BytesIO(outer.read(member)))
        with z:
            image, ip, driver = [z.read(x) for x in ("1ST_READ.BIN", "IP.BIN", "AUDIO64.DRV")]
            for data, digest in zip((image, ip, driver), HASHES):
                assert hashlib.sha256(data).hexdigest() == digest
            (tmp / "disc.gdi").write_bytes(z.read("disc.gdi"))
            (tmp / "ip").write_bytes(ip)
            rows = json.loads(z.read("startup-info.json"))["inventory"]
            sectors(tmp, rows, driver, json.loads(z.read("startup-info.json"))["title"])
            return image



if __name__=="__main__":
    tmp=Path(sys.argv[2])
    tmp.mkdir()
    (tmp/'program').write_bytes(load(tmp,457,Path(sys.argv[1])))
