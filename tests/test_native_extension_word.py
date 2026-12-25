#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sg2-plasma-study.md 7.1, the word check: the optional extension
word KUIXRL02 (include/kui/native_extension_capability.h) in built reader
modules, read as K-UI reads it (kui_native_extensions_published: the payload
after the 64-byte module header, offset 0x0F0, magic, version 1, then the
bits).

usage: test_native_extension_word.py --m M.kui --j J.kui [--j-delivered J0.kui]
                                     [--rows MODULE...] [--none MODULE...]
- M (trial reader M): the word, version 1, bits 0x00000004 (bit 2 alone);
- every --rows module (a reader with Stunt GP's rows,
  docs/cdda-stunt-gp-study.md 6.2): the same word as M;
- J (kit J): the word, version 1, bits 0x00000001 (the Airforce bit); with
  --j-delivered, J's sixteen bytes there equal the delivered file's;
- every --none module (the standard reader and every kit but J): no word."""
import argparse
import struct
import sys
from pathlib import Path

HEADER = 64
OFFSET = 0x0F0
MAGIC = b'KUIXRL02'


def word(path):
    data = Path(path).read_bytes()
    at = HEADER + OFFSET
    if len(data) < at + 16 or data[at:at + 8] != MAGIC:
        return None, data[at:at + 16]
    version, bits = struct.unpack_from('<II', data, at + 8)
    return (version, bits), data[at:at + 16]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--m', required=True)
    parser.add_argument('--j', required=True)
    parser.add_argument('--j-delivered')
    parser.add_argument('--rows', nargs='*', default=[])
    parser.add_argument('--none', nargs='*', default=[])
    args = parser.parse_args()
    failures = []
    m, _ = word(args.m)
    print(f'M {args.m}: {m}')
    if m != (1, 0x4):
        failures.append('M: want version 1, bits 0x4')
    for path in args.rows:
        w, _ = word(path)
        print(f'rows {path}: {w}')
        if w != (1, 0x4):
            failures.append(f'{path}: want version 1, bits 0x4')
    j, j_bytes = word(args.j)
    print(f'J {args.j}: {j}')
    if j != (1, 0x1):
        failures.append('J: want version 1, bits 0x1')
    if args.j_delivered:
        _, delivered = word(args.j_delivered)
        same = delivered == j_bytes
        print(f'J word bytes equal the delivered file\'s: {same}')
        if not same:
            failures.append('J: word bytes differ from the delivered file')
    for path in args.none:
        w, raw = word(path)
        print(f'none {path}: {w} ({raw[:8]!r})')
        if w is not None or raw[:8] == MAGIC:
            failures.append(f'{path}: carries a word')
    if failures:
        sys.exit('FAIL ' + '; '.join(failures))
    print(f'PASS extension word: M bits 0x4, J bits 0x1, {len(args.rows)} more with bits 0x4, '
          f'{len(args.none)} modules without a word')


if __name__ == '__main__':
    main()
