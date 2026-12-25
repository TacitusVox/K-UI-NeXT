#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The test takeover file of boot disc 5 (docs/boot-disc-plan.md 2.10).

    python3 tools/make_bootdisc_test.py build/boot5/disc5/program.kui out/bootdisc-test.kui

The disc program with another build ID in its header and its payload padded
past 4 MiB: one file that shows the takeover and the loader's size limit of
8 MiB on the console, where no K-UI of that size exists. The packing tool
(tools/runtime_package.py) refuses a payload above 4 MiB and stays as it is;
this script is for this one test file.

The padding lies behind the program, where the program's own start clears
its zeroed data; it is not zero, so that the checksum covers bytes that
matter, and it carries no record."""
import argparse
import struct
import sys
import zlib
from pathlib import Path

HEADER = 64
PAYLOAD = 4_404_224           # 4.2 MiB: above version 4's 4 MiB, below this disc's 8 MiB
TRANSPORT = struct.pack("<5I", 0x5349554B, 0x544F4F42, 1, 3, 0xFFFFFFFC)


def origin_record(role):
    words = [0x4249554B, 0x4749524F, 1, role] + [0] * 8
    return struct.pack("<13I", *words, ~sum(words) & 0xFFFFFFFF)


def padding(count):
    """A fixed pattern without long runs, a multiple of four bytes long."""
    out, state = bytearray(), 0x2545F491
    while len(out) < count:
        state ^= (state << 13) & 0xFFFFFFFF
        state ^= state >> 17
        state ^= (state << 5) & 0xFFFFFFFF
        out += struct.pack("<I", state)
    return bytes(out[:count])


def build(program):
    assert program[:8] == b"KUIRUN1\0" and len(program) >= HEADER + 4, "not a K-UI program package"
    version, header_bytes, payload_bytes, load, entry, memory, crc = struct.unpack_from("<7I", program, 8)
    assert version == 1 and header_bytes == HEADER and load == entry == 0x8C010000
    assert len(program) == HEADER + payload_bytes and zlib.crc32(program[HEADER:]) == crc
    assert zlib.crc32(program[:60]) == struct.unpack_from("<I", program, 60)[0]
    assert payload_bytes < PAYLOAD and payload_bytes % 4 == 0
    payload = program[HEADER:] + padding(PAYLOAD - payload_bytes)
    # Still exactly one port record and one blank origin record of the disc program.
    assert payload.count(TRANSPORT) == 1 and payload.index(TRANSPORT) % 4 == 0
    assert payload.count(origin_record(1)) == 1 and not payload.count(origin_record(2))
    build_id = program[40:52].decode("ascii")
    test_id = "7e57" + build_id[:8]       # "test", then the build it was made from
    assert test_id != build_id
    header = bytearray(program[:HEADER])
    struct.pack_into("<I", header, 16, PAYLOAD)
    struct.pack_into("<I", header, 28, max(memory, PAYLOAD))
    struct.pack_into("<I", header, 32, zlib.crc32(payload))
    header[40:52] = test_id.encode("ascii")
    struct.pack_into("<I", header, 60, zlib.crc32(bytes(header[:60])))
    return bytes(header) + payload, build_id, test_id


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("program", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data, build_id, test_id = build(args.program.read_bytes())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(data)
    print(f"{args.output}: {len(data)} bytes, build {test_id} (from {build_id}), payload {PAYLOAD} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
