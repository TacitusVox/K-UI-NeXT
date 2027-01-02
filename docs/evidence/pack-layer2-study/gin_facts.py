#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Layer 2 study: facts read from the owner's GINXFER.BIN and launchers.

Usage: python3 -I gin_facts.py <GINXFER.BIN> <label=1ST_READ.BIN> ...

Reads the private files and prints only digests, sizes, offsets and
constants. Nothing from the files is copied out.
"""
import hashlib
import struct
import sys

BASE = 0x8C010000
TOP = 0x8CFE0000


def words(data, at, n):
    return struct.unpack_from('<%dI' % n, data, at)


def main():
    gin = open(sys.argv[1], 'rb').read()
    print(f'GINXFER.BIN {len(gin)} bytes sha256 {hashlib.sha256(gin).hexdigest()}')
    magic, version, ident, entry = words(gin, 0, 4)
    print(f'  header: magic {magic:08X} version {version} id {ident:08X} entry offset {entry:#x}')
    print(f'  header bytes 0x20..{entry:#x} that are not zero: {sum(1 for b in gin[0x20:entry] if b)}')
    print(f'  code: {len(gin) - entry} bytes at file offset {entry:#x}')
    sectors = -(-len(gin) // 2048)
    print(f'  read as {sectors} sectors; unused tail of the last sector: {sectors * 2048 - len(gin)} bytes')
    block = (TOP - len(gin)) & ~0xFFFF
    print(f'  staged at {block:08X}; code {block + entry:08X}..{block + len(gin):08X}; '
          f'tail {block + len(gin):08X}..{block + sectors * 2048:08X}')
    lit = {name: words(gin, entry + at, 1)[0] for name, at in
           (('copy destination', 0xC8), ('vbr and stack', 0xDC), ('start', 0xE4), ('status', 0xE8))}
    print('  constants: ' + ', '.join(f'{k} {v:08X}' for k, v in lit.items()))
    for arg in sys.argv[2:]:
        label, path = arg.split('=', 1)
        data = open(path, 'rb').read()
        print(f'{label} 1ST_READ.BIN {len(data)} bytes sha256 {hashlib.sha256(data).hexdigest()}')
        tops = [BASE + i for i in range(0, len(data) - 3, 4) if words(data, i, 1)[0] == TOP]
        print('  staging top 8CFE0000 held at ' + ' '.join(f'{a:08X}' for a in tops))
        for i in range(0, len(data) - 15, 4):
            w = words(data, i, 4)
            if w[0] == magic and w[2] == ident and w[3] >= entry and w[1] <= version:
                print(f'  context block at {BASE + i:08X}, {w[3]:#x} bytes')
        for name in (b'GINXFER.BIN', b'MANIFEST.BIN', b'GINSU.INI'):
            print(f'  names {name.decode()}: {name in data.upper()}')


main()
