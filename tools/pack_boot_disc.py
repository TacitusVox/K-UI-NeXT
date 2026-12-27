#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pack a K-UI folder for boot disc version 5 (docs/boot-disc-plan.md 2.9).

    python3 -I tools/pack_boot_disc.py --zip FULL.zip SHA256 [--zip LATER.zip SHA256 ...] \\
        --tools build/boot5/tools5/program.kui --output pack.bin [--only runtime.kui boot.kui ...]

Each --zip is a delivered manual-copy ZIP with its SHA-256; its KUI/ folder
(the one in 1-COPY/ if it has that) is taken as it is. Of the same path in
several ZIPs the last one counts. tools.kui is always the tools program given
with --tools, the pair of the disc program that is burned with the pack.
--only names the files of a small pack for a rehearsal; tools.kui is in
every pack. Next to the pack stands its list: every file, its size and
SHA-256, and the file that was exchanged.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import struct
import sys
import zipfile
import zlib
import zoneinfo

sys.path.insert(0, str(Path(__file__).resolve().parent))
from runtime_package import verify as verify_runtime
from update_package import software_path_v2

MAGIC = b"KUIPACK1"
SECTOR = 2048
HEAD, ENTRY = 128, struct.Struct("<80sIII")
MAX_BYTES, MAX_FILES = 64 * 1024 * 1024, 512
TOOLS_ROLE = struct.pack("<4I", 0x4249554B, 0x4749524F, 2, 2)     # include/kui/boot_origin.h
BY_HAND_ONLY = {"recovery.kui", "bootdisc.kui", "bootdisc-test.kui", "disc-pack.bin"}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def allowed(path):
    require(path not in BY_HAND_ONLY, "only a hand puts this file on a card: " + path)
    require(path == "boot.kui" or software_path_v2(path), "not one of K-UI's software files: " + path)


def tree(path, expected):
    """The KUI/ folder of one delivered ZIP."""
    data = Path(path).read_bytes()
    require(hashlib.sha256(data).hexdigest() == expected.lower(), "another ZIP than the one named: %s" % path)
    files = {}
    with zipfile.ZipFile(path) as archive:
        names = [i for i in archive.infolist() if not i.is_dir()]
        prefix = "1-COPY/KUI/" if any(i.filename.startswith("1-COPY/KUI/") for i in names) else "KUI/"
        for info in names:
            if info.filename.startswith(prefix):
                name = info.filename[len(prefix):]
                allowed(name)
                require(name not in files and info.file_size <= MAX_BYTES, "a file twice or too large: " + name)
                files[name] = archive.read(info)
    require(files, "no KUI folder in %s" % path)
    return files


def build(files, made, source_sha):
    """The pack's bytes from {path: bytes}. source_sha: 64 hex digits."""
    require(0 < len(files) <= MAX_FILES, "too many files")
    require({"tools.kui", "runtime.kui"} <= files.keys(), "a pack needs tools.kui and runtime.kui")
    require(files.get("boot.kui", files["runtime.kui"]) == files["runtime.kui"], "boot.kui and runtime.kui differ")
    for path, data in files.items():
        allowed(path)
        require(data, "an empty file: " + path)
        if path.endswith(".kui"):
            verify_runtime(data)
    kui = verify_runtime(files["runtime.kui"])["build"]
    require(files["tools.kui"].count(TOOLS_ROLE) == 1, "tools.kui is not the tools program of boot disc 5")
    require(not files["runtime.kui"].count(TOOLS_ROLE), "runtime.kui is a boot program")
    order = ["tools.kui", "runtime.kui"] + sorted(set(files) - {"tools.kui", "runtime.kui"})
    head_bytes = HEAD + len(order) * ENTRY.size
    body, places, table = bytearray(-(-head_bytes // SECTOR) * SECTOR), {}, b""
    for path in order:
        data = files[path]
        if data not in places:
            places[data] = len(body)
            body += data + bytes(-len(data) % SECTOR)
        table += ENTRY.pack(path.encode("ascii"), places[data], len(data), zlib.crc32(data))
    require(len(body) <= MAX_BYTES, "the pack is larger than its 64 MiB on the disc")
    stamp = made.encode("ascii")
    require(len(stamp) < 24, "the date is too long")
    head = bytearray(HEAD)
    struct.pack_into("<8s5I12s24s32s", head, 0, MAGIC, 1, head_bytes, len(body), len(order), zlib.crc32(table),
                     kui.encode("ascii"), stamp, bytes.fromhex(source_sha))
    struct.pack_into("<I", head, HEAD - 4, zlib.crc32(head[:HEAD - 4]))
    body[:HEAD] = head
    body[HEAD:head_bytes] = table
    return bytes(body)


def read(pack):
    """({path: bytes}, facts) of a pack, with every check."""
    magic, version, head_bytes, size, count, table_crc, kui, made, source = struct.unpack_from("<8s5I12s24s32s", pack)
    require(magic == MAGIC and version == 1, "not a pack")
    require(zlib.crc32(pack[:HEAD - 4]) == struct.unpack_from("<I", pack, HEAD - 4)[0], "the head is damaged")
    require(head_bytes == HEAD + count * ENTRY.size and size <= len(pack), "the head does not fit the pack")
    require(zlib.crc32(pack[HEAD:head_bytes]) == table_crc, "the list is damaged")
    files = {}
    for i in range(count):
        path, offset, length, crc = ENTRY.unpack_from(pack, HEAD + i * ENTRY.size)
        path, data = path.rstrip(b"\0").decode("ascii"), pack[offset:offset + length]
        require(offset % SECTOR == 0 and head_bytes <= offset and offset + length <= size, "a place outside: " + path)
        require(len(data) == length and zlib.crc32(data) == crc and path not in files, "damaged: " + path)
        allowed(path)
        files[path] = data
    return files, {"kui": kui.decode("ascii"), "made": made.rstrip(b"\0").decode("ascii"), "source": source.hex(),
                   "bytes": size, "files": count}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--zip", nargs=2, action="append", required=True, metavar=("ZIP", "SHA256"))
    parser.add_argument("--tools", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--only", nargs="+", metavar="PATH")
    args = parser.parse_args()
    files, origin = {}, {}
    for path, digest in args.zip:
        for name, data in tree(path, digest).items():
            files[name], origin[name] = data, Path(path).name
    if args.only:
        missing = set(args.only) - files.keys()
        require(not missing, "not in the ZIPs: " + ", ".join(sorted(missing)))
        files = {name: files[name] for name in args.only}
    exchanged = files.get("tools.kui")
    files["tools.kui"], origin["tools.kui"] = args.tools.read_bytes(), "the tools program built with the disc program"
    now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
    digests = [digest.lower() for _, digest in args.zip]
    source = digests[0] if len(digests) == 1 else hashlib.sha256("\n".join(digests).encode()).hexdigest()
    pack = build(files, now.strftime("%d %b %Y %H:%M ") + now.tzname(), source)
    back, facts = read(pack)
    require(back == files, "the pack does not read back")
    with args.output.open("xb") as out:
        out.write(pack)
    listing = {"schema": "kui.boot-disc-pack.v1", **facts, "sha256": hashlib.sha256(pack).hexdigest(),
               "zips": [{"name": Path(p).name, "sha256": d.lower()} for p, d in args.zip],
               "exchanged": [{"path": "tools.kui", "was": hashlib.sha256(exchanged).hexdigest() if exchanged else None}],
               "contents": [{"path": name, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
                             "from": origin[name]} for name, data in sorted(files.items())]}
    args.output.with_suffix(".json").write_text(json.dumps(listing, indent=2) + "\n")
    print(json.dumps({**facts, "sha256": listing["sha256"]}))


if __name__ == "__main__":
    main()
