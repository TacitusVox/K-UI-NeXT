#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independently reread a resolved K-UI salvage job and its immutable evidence.

This checks complete journal, full raw files, original zero baseline and every
published patch. It does not establish a TOSEC/Redump match or certify that two
matching audio rereads were the original disc's correct bytes.
"""
import argparse
from contextlib import nullcontext
import hashlib
import json
from pathlib import Path
import struct
import sys
import zlib

RAW = 2352
ZERO_SECTOR = bytes(RAW)
PACKED_PATCH_BYTES = 5120


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_file(path, limit, exact=None):
    require(path.is_file() and not path.is_symlink(), f"Missing/unsafe {path.name}")
    size = path.stat().st_size
    require(size <= limit and (exact is None or size == exact), f"Invalid {path.name} length")
    return path.read_bytes()


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def checked(data, magic):
    require(data[:8] == magic and u32(data, len(data) - 4) == zlib.crc32(data[:-4]),
            f"Invalid {magic.decode()} record or checksum")


def verify(directory):
    root = Path(directory)
    header = read_file(root / "header.bin", 4096, 4096)
    version=u32(header,8)
    cd=version==3
    packed=version in (2,3)
    checked(header,b"KUISALV3" if cd else b"KUISALV2" if packed else b"KUISALV1")
    count = u32(header, 16)
    require(version in (1,2,3) and u32(header, 12) == 4096 and 1 <= count <= 99
            and u32(header, 20) in (0, 1), "Invalid salvage header fields")
    require((not cd or u32(header,4064)==1) and not any(header[96+count*24:4064] + header[4068:-4] if cd else header[96+count*24:-4]), "Unknown salvage header/profile fields")
    identity = hashlib.sha256(header).digest()
    plan = [struct.unpack_from("<6I", header, 96 + i * 24) for i in range(count)]
    for i, (number, control, session, start, end, toc_end) in enumerate(plan):
        require(number == i + 1 and control in (0, 4) and session in (0, 1)
                and 150 <= start < end <= toc_end <= 720000,
                f"Invalid track {i + 1} bounds")
        require(not i or start >= plan[i - 1][4], "Overlapping tracks")
        require(not cd or (session==0 and toc_end==end and (not i or start==plan[i-1][4])),"Invalid single-session CD layout")
    anchors = [u32(header, 24), u32(header, 28)]
    require(not cd or header[32:64]!=header[64:96],"CD identity content anchors are not distinct")
    require(anchors[0] != anchors[1], "Duplicate identity anchors")
    total_sectors = sum(end - start for _, _, _, start, end, _ in plan)
    journal = root / "journal.bin"
    require(journal.is_file() and not journal.is_symlink(), "Missing/unsafe journal.bin")
    journal_length = journal.stat().st_size
    require(0 < journal_length <= (total_sectors * 4 + count + 4) * 512 and journal_length % 512 == 0,
            "Incomplete or oversized salvage journal")
    def journal_records():
        with journal.open("rb") as stream:
            for _ in range(journal_length // 512):
                data = stream.read(512)
                require(len(data) == 512, "Truncated salvage journal")
                yield data
    packed_count = 0
    sectors, crc, baseline = [0] * count, [0] * count, [None] * count
    # A legacy job can commit short chunks. Retain only the eight bytes
    # needed to reconstruct each exact prefix, even for singleton commits.
    checkpoints = [bytearray() for _ in plan]
    targets, pending = [], []
    ready = complete = False
    for sequence, event in enumerate(journal_records(), 1):
        checked(event, b"KUISJNL1")
        require(struct.unpack_from("<Q", event, 8)[0] == sequence
                and event[40:72] == identity and not any(event[36:40])
                and not any(event[72:508]) and not complete,
                "Invalid journal sequence, identity or reserved fields")
        kind, track, sector, length, value = struct.unpack_from("<5I", event, 16)
        active = next((i for i, item in enumerate(baseline) if item is None), count)
        if kind == 1:
            require(not ready and track == active < count
                    and length == value == 0 and len(pending) < 32
                    and len(targets) + len(pending) < total_sectors
                    and sectors[track] <= sector < min(sectors[track] + 32, plan[track][4] - plan[track][3])
                    and (not pending or sector > pending[-1]), "Invalid unresolved-target record")
            pending.append(sector)
        elif kind == 2:
            require(not ready and track == active < count and sector == sectors[track]
                    and 1 <= length <= 32 and sector + length <= plan[track][4] - plan[track][3]
                    and all(item < sector + length for item in pending), "Invalid first-pass commit")
            targets.extend({"track": track, "sector": item, "crc": None, "slot": None, "candidate_crc": None} for item in pending)
            pending = []
            checkpoints[track].extend(struct.pack("<II", length, value))
            sectors[track] += length
            crc[track] = value
        elif kind == 3:
            require(not ready and not pending and track == active < count and sector == length == 0
                    and sectors[track] == plan[track][4] - plan[track][3] and value == crc[track],
                    "Invalid immutable baseline")
            baseline[track] = value
        elif kind == 4:
            require(not ready and not pending and active == count and track == sector == value == 0
                    and length == len(targets), "Invalid first-pass completion")
            ready = True
        elif kind == 7:
            require(packed and ready and track < len(targets) and sector == packed_count and length == 0
                    and targets[track]["crc"] is None and targets[track]["slot"] is None,
                    "Invalid packed-candidate publication")
            targets[track]["slot"], targets[track]["candidate_crc"] = sector, value
            packed_count += 1
        elif kind == 5:
            require(ready and track < len(targets) and sector == length == 0
                    and targets[track]["crc"] is None
                    and (not packed or targets[track]["slot"] is not None
                         and targets[track]["candidate_crc"] == value), "Invalid repaired-target commit")
            targets[track]["crc"] = value
        elif kind == 6:
            require(ready and track == sector == value == 0 and length == len(targets)
                    and all(item["crc"] is not None for item in targets),
                    "Salvage completion still contains unresolved sectors")
            complete = True
        else:
            raise ValueError("Unknown salvage journal event")
    require(complete and ready and not pending, "Salvage is incomplete; no verified result")
    packed_path = root / "patches.bin"
    if packed and (packed_count or packed_path.exists() or packed_path.is_symlink()):
        require(packed_path.is_file() and not packed_path.is_symlink()
                and packed_path.stat().st_size == packed_count * PACKED_PATCH_BYTES,
                "Missing/unsafe/incomplete packed candidates")

    def open_patches():
        return packed_path.open("rb") if packed_count else nullcontext(None)

    def load_patch(stream, index):
        target = targets[index]
        if packed:
            stream.seek(target["slot"] * PACKED_PATCH_BYTES)
            patch = stream.read(PACKED_PATCH_BYTES)
            require(len(patch) == PACKED_PATCH_BYTES, "Truncated packed candidate")
        else:
            patch = read_file(root / f"patch-{index:04}.bin", 8192, 8192)
        checked(patch, b"KUISPAT2" if packed else b"KUISPAT1")
        track, sector = target["track"], target["sector"]
        before, after = patch[64:64 + RAW], patch[64 + RAW:64 + 2 * RAW]
        require(u32(patch, 8) == index and u32(patch, 12) == track and u32(patch, 16) == sector
                and u32(patch, 20) == (1 if plan[track][1] == 4 else 2)
                and patch[32:64] == identity and before == ZERO_SECTOR
                and not any(patch[64 + 2 * RAW:-4])
                and u32(patch, 24) == zlib.crc32(before)
                and u32(patch, 28) == zlib.crc32(after) == target["crc"],
                f"Invalid immutable patch {index}")
        return after

    # Reopen once between evidence validation and saved-track comparison.
    # Keep the original two passes without reopening a packed file per sector.
    with open_patches() as patches:
        for index in range(len(targets)):
            load_patch(patches, index)
    manifest = json.loads(read_file(root / "salvage.json", 32768))
    require(isinstance(manifest, dict), "Invalid salvage manifest")
    require(manifest.get("salvage_schema") == version and manifest.get("identity") == identity.hex()
            and manifest.get("requires_complete_journal") is True
            and manifest.get("full_saved_readback") is False
            and manifest.get("original_targets") == len(targets) and manifest.get("unresolved") == 0
            and isinstance(manifest.get("tracks"), list) and len(manifest["tracks"]) == count,
            "Final manifest disagrees with salvage journal")
    expected_gdi, results = (["REM CAPTURE_PROFILE cd-toc-index01-raw2352-v1", "REM TOC INDEX01 ONLY; INDEX00 AND SUBCHANNELS NOT CAPTURED"] if cd else [str(count)]), []
    target_index = 0
    with open_patches() as patches:
        for i, (_, control, _, start, end, _) in enumerate(plan):
            name = f"track{i + 1:02}.{'bin' if control == 4 else 'raw'}"
            path, wanted = root / name, (end - start) * RAW
            require(path.is_file() and not path.is_symlink() and path.stat().st_size == wanted,
                    f"Missing/unsafe/truncated {name}")
            full_crc = original_crc = position = 0
            sha = hashlib.sha256()
            mode = None
            with path.open("rb") as source:
                for length, expected_crc in struct.iter_unpack("<II", checkpoints[i]):
                    chunk = bytearray(source.read(length * RAW))
                    require(len(chunk) == length * RAW, f"{name}: short read at sector {position}")
                    full_crc = zlib.crc32(chunk, full_crc)
                    sha.update(chunk)
                    if cd and control == 4:
                        if mode is None:
                            mode = chunk[15]
                            require(mode in (1, 2), "Unsupported completed CD data mode")
                        require(chunk[15::RAW] == bytes([mode]) * length, f"{name}: mixed CD sector modes")
                    for anchor_index, fad in enumerate(anchors):
                        offset = (fad - start - position) * RAW
                        if 0 <= offset < len(chunk):
                            digest = hashlib.sha256(chunk[offset:offset + RAW]).digest()
                            require(digest == header[32 + anchor_index * 32:64 + anchor_index * 32],
                                    "Saved identity anchor does not match original disc binding")

                    # TARGET records were admitted in ascending track/sector
                    # order. Zero only those sectors after checking saved bytes.
                    while target_index < len(targets):
                        target = targets[target_index]
                        sector = target["sector"]
                        if target["track"] != i or sector >= position + length:
                            break
                        offset = (sector - position) * RAW
                        require(chunk[offset:offset + RAW] == load_patch(patches, target_index),
                                f"{name}: repaired bytes differ from immutable patch at sector {sector}")
                        chunk[offset:offset + RAW] = ZERO_SECTOR
                        target_index += 1
                    position += length
                    original_crc = zlib.crc32(chunk, original_crc)
                    require(original_crc == expected_crc,
                            f"{name}: original prefix CRC mismatch through sector {position - 1}")
                require(position * RAW == wanted and not source.read(1), f"{name}: length changed during verification")
            require(original_crc == baseline[i], f"{name}: bytes outside repaired targets differ from immutable baseline")
            expected = manifest["tracks"][i]
            require(expected == {"number": i + 1, "bytes": wanted, "crc32": f"{full_crc:08x}"},
                    f"{name}: complete saved-file CRC mismatch")
            results.append({"file": name, "bytes": wanted, "crc32": f"{full_crc:08x}", "sha256": sha.hexdigest()})
            if cd:
                expected_gdi.extend((f'FILE "{name}" BINARY',
                                     f'  TRACK {i+1:02d} MODE{mode}/2352' if control == 4 else f'  TRACK {i+1:02d} AUDIO'))
                if i == 0 and start > 150:
                    gap = start - 150
                    expected_gdi.append(f'    PREGAP {gap//4500:02d}:{gap//75%60:02d}:{gap%75:02d}')
                expected_gdi.append('    INDEX 01 00:00:00')
            else:
                expected_gdi.append(f"{i + 1} {start - 150} {control} 2352 {name} 0")
    require(target_index == len(targets), "Saved tracks did not cover all original targets")
    for fad in anchors:
        require(any((cd or (control == 4 and session == 1)) and start <= fad < end for _, control, session, start, end, _ in plan),
                "Identity anchor outside all data tracks")
    descriptor = read_file(root / ("salvage.cue" if cd else "salvage.gdi"), 32768)
    require(descriptor == ("\n".join(expected_gdi) + "\n").encode("ascii"), "Final GDI differs from original track plan")
    return {"complete": True, "saved_files_verified": True, "catalogue_match": False,
            "original_targets": len(targets), "unresolved": 0, "tracks": results}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    try:
        result = verify(args.directory)
    except (ValueError, OSError, KeyError, TypeError, struct.error) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    print("PASS: saved files, original baseline and every recovered target match.")
    print("No independent TOSEC/Redump comparison was performed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
