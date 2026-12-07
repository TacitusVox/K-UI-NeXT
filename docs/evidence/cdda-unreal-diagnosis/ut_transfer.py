#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unreal Tournament (U, T15125N): where the launcher's hand-over writes.

Usage: python3 -I ut_transfer.py <1ST_READ.BIN> <startup-info.json> <sweep.json>

Reads the owner's launcher privately and prints only digests, addresses and
sizes. The staging rule (top 8CFE0000, minus the file's size, down to 64 KiB;
reads in whole 2048-byte sectors; the program then copied to 8C010000) is the
one the Quake III audit read in the same transfer code
(docs/evidence/quake3-runtime-audit-2026-10-15.md).
"""
import hashlib
import json
import struct
import sys
import zlib

BASE = 0x8C010000
TOP = 0x8CFE0000
LEASE = 0x47000 + 64


def literal(data, value):
    return [BASE + i for i in range(0, len(data) - 3, 4)
            if struct.unpack_from('<I', data, i)[0] == value]


def staged(size):
    begin = (TOP - size) & ~0xFFFF
    return begin, begin + -(-size // 2048) * 2048


def main():
    boot = open(sys.argv[1], 'rb').read()
    info = json.load(open(sys.argv[2]))
    sweep = json.load(open(sys.argv[3]))
    print(f'1ST_READ.BIN {len(boot)} bytes crc32 {zlib.crc32(boot):08x} '
          f'sha256 {hashlib.sha256(boot).hexdigest()}')
    for value in (TOP, 0x8C00F400):
        print(f'literal {value:08X} at', ' '.join(f'{a:08X}' for a in literal(boot, value)))
    files = {e['path']: e for e in info['inventory']}
    for name in ('GINSU.INI', 'GINXFER.BIN', 'UTDC.BIN'):
        e = files[name]
        line = f'{name} lba {e["lba"]} bytes {e["bytes"]}'
        if name.endswith('.BIN'):
            b, end = staged(e['bytes'])
            line += f' staged {b:08X}..{end:08X}'
        print(line)
    size = files['UTDC.BIN']['bytes']
    print(f'UTDC.BIN copied to {BASE:08X}..{BASE + size:08X}')
    cdda = sweep['1389-T15125N-UNREAL-TOURNAMENT']['cdda']
    pool = cdda['pool']
    print(f'launcher pool {pool:08X}..{pool + cdda["pool_bytes"]:08X} '
          f'(exit family {cdda["exit_family"]}, heap family {cdda["heap_family"]})')
    print(f'lease {pool:08X}..{pool + LEASE:08X}: inside the copy: '
          f'{BASE <= pool and pool + LEASE <= BASE + size}')


if __name__ == '__main__':
    main()
