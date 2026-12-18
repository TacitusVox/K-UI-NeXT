#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay Rush startup on a host. Inputs stay inside a temporary directory."""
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
HASHES = {
    1026: ("fd713902764734adb6bb3f2234560ef197108bfe7dbc2ff1ad112647e446d263",
           "b8a55231c3743304a0652c24c7d1a626b368e400072dd74729e763e635287bec"),
    1066: ("9850e322e617be64bcb9b0efe75d683a6c75083cf85d698d17176ae2b79d7f86",
           "8d96cd617868adb05140bb096fe3536f1e96c79f7591338a6e0877ac67ed8867"),
}
DRIVER = "9fcdbb82d761157f917a3a0568d2ce5efb185c12a1f5005c11a16c204dc7f947"
COLUMNS = ("mode video armed exit_pc exit_pr ini versions audio_reads missing_lba "
           "vblank callback first_pc first_address early_low_writes low_reads "
           "low_writes relocated_reads relocated_writes worker_writes steps").split()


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
            for data, digest in zip((image, ip, driver), (*HASHES[game], DRIVER)):
                assert hashlib.sha256(data).hexdigest() == digest
            (tmp / "disc.gdi").write_bytes(z.read("disc.gdi"))
            (tmp / "ip").write_bytes(ip)
            rows = json.loads(z.read("startup-info.json"))["inventory"]
            assert next(r["lba"] for r in rows if r["path"]=="TEXTF.LZS") == (546875 if game==1026 else 536195)
            sectors(tmp, rows, driver, json.loads(z.read("startup-info.json"))["title"])
            return image


def edit(program, region, cable, variant):
    """Mirror the reviewed volatile edits. The source ZIP is read-only."""
    patches = []
    if region != "EU":
        if variant in ("timing", "video", "full") and cable in (2, 3):
            patches += [(0x295f6, 0x8801, 0x8800), (0x2961c, 0xed31, 0xed38)]
        if variant in ("video", "full"):
            patches += [(0x294a6, 0x8832, 0x8831 if region == "US" else 0x8830),
                        (0x294ac, 0x8831, 0x8830)]
    for off, expected, new in patches:
        assert struct.unpack_from("<H", program, off)[0] == expected
        struct.pack_into("<H", program, off, new)
    if variant == "full":
        found, mark = [], 2166136261
        for off in range(0x294, 0x88e08, 4):
            value, = struct.unpack_from("<I", program, off)
            if 0x8c004000 <= value < 0x8c008000:
                for word in (0x8c010000+off, value):
                    mark = (mark ^ word)*16777619 & 0xffffffff
                found.append((off, value))
        assert (len(found), mark) == (307, 0x204c0ef6)
        for off, value in found:
            struct.pack_into("<I", program, off, 0x8c210000+value-0x8c004000)
        assert struct.unpack_from("<I", program, 0x107050)[0] == 0x8c20cea0
        struct.pack_into("<I", program, 0x107050, 0x8c214000)


def run(tmp, game, image, region, cable, variant):
    program = bytearray(image)
    if game==1026:
        edit(program, region, cable, variant)
    else:
        assert variant=="stock"
    (tmp / "program").write_bytes(program)
    base = "20ad20" if game==1066 else "214020" if variant=="full" else "20cec0"
    country, video = {"US": "10", "JP": "00", "EU": "21"}[region]
    result = subprocess.check_output([tmp/"host", str(game), str(cable), country, video, base],
                                     text=True, cwd=tmp, timeout=20).strip()
    data = dict(zip(COLUMNS, result.split("\t"), strict=True))
    expected_exit = region!="EU" and variant in ("stock", "timing")
    expected_mode = 1 if cable == 0 else 2 if region == "EU" else 0
    assert int(data["mode"]) == expected_mode
    if expected_exit:
        direct = variant == "stock" and cable != 0
        expected_pr = (("8c039692" if direct else "8c0a3adc") if game == 1026
                       else ("8c0395a2" if direct else "8c039470"))
        assert data["exit_pr"] == expected_pr
        assert data["exit_pc"]==("8c0da338" if game==1026 else "8c0d8298")
        assert data["armed"]==str(int(variant=="timing" or cable==0))
    else:
        assert int(data["video"]) == (49 if cable == 0 else 122 if region == "EU" else 56)
        assert data["missing_lba"]==("546875" if game==1026 else "536195")
        assert data["audio_reads"]=="2" and data["ini"]==data["versions"]=="1"
        assert data["worker_writes"]=="0"
        if variant=="full":
            assert data["low_writes"]==data["low_reads"]==data["early_low_writes"]=="0"
            assert data["first_address"]=="8c212001"
            assert data["relocated_reads"]=="4" and data["relocated_writes"]=="36"
        else:
            assert data["first_address"]=="8c006001"
            assert data["low_reads"]=="4" and data["low_writes"]=="36"
    print(game, region, cable, variant, result, sep="\t", flush=True)


def main():
    assert sys.byteorder=="little" and __debug__
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Reader B source root")
    parser.add_argument("beta", type=Path, help="1026 startup archive or PAL-startup-21.zip")
    parser.add_argument("control", type=Path, help="1066 startup archive or PAL-startup-22.zip")
    args = parser.parse_args()
    with TemporaryDirectory() as directory:
        tmp = Path(directory)
        subprocess.run(["cc", "-std=c11", "-O2", "-fwrapv", "-DKUI_RETAIL_GD_ASYNC=1",
                        "-DKUI_RETAIL_NATIVE_DRIVE_STATE=1", "-DKUI_RETAIL_MANIFEST_SLOTS=160",
                        "-I", args.source/"include", HERE/"replay.c", args.source/"src/core/retail_gd.c",
                        "-o", tmp/"host"], check=True)
        print("game", "region", "cable", "variant", *COLUMNS, sep="\t")
        image = load(tmp, 1026, args.beta)
        for region, cable, variants in (("US", 3, "stock timing video full"), ("US", 0, "stock video full"),
                                         ("EU", 3, "stock full"), ("JP", 2, "stock full"), ("JP", 0, "full"), ("US", 2, "full"), ("JP", 3, "full")):
            for variant in variants.split():
                run(tmp, 1026, image, region, cable, variant)
        control = load(tmp, 1066, args.control)
        for region, cable in (("US", 3), ("US", 0), ("EU", 3)):
            run(tmp, 1066, control, region, cable, "stock")


if __name__=="__main__":
    main()
