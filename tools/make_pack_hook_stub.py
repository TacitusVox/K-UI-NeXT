#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble src/apps/pack_hook_stub.S into src/apps/pack_hook_stub.inc.

The pack-disc hand-over stub (docs/pack-quake3-background-spec.md, 3.4) is
committed as a C array, so K-UI's build needs no assembly rule for it and the
host tests run the same bytes. Any SH assembler of GNU binutils gives them:
the pinned sh-elf one is taken first, then one on PATH.

    python3 tools/make_pack_hook_stub.py            write the array
    python3 tools/make_pack_hook_stub.py --check    compare it with the source

Fails when the object needs a relocation, holds data outside .text, or does
not end by offset 700h of the sector (1,536 bytes from its place at 100h).
Exit status: 0 done or the same, 1 different or refused, 77 no SH assembler.
"""
import argparse
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'src/apps/pack_hook_stub.S'
OUTPUT = ROOT / 'src/apps/pack_hook_stub.inc'
LIMIT = 0x700 - 0x100
NO_ASSEMBLER = 77


class Refused(Exception):
    pass


def assembler():
    pinned = ROOT / '.deps/sh-elf/bin/sh-elf-as'
    if pinned.exists():
        return str(pinned)
    return shutil.which('sh-elf-as') or shutil.which('sh4-linux-gnu-as')


def text_of(elf):
    """The object's code, or Refused if anything but .text is needed to run it."""
    if elf[:6] != b'\x7fELF\x01\x01':
        raise Refused('not a 32-bit little-endian object')
    at, = struct.unpack_from('<I', elf, 32)
    size, count, names = struct.unpack_from('<HHH', elf, 46)
    rows = [struct.unpack_from('<10I', elf, at + i * size) for i in range(count)]
    strings = rows[names]
    code = None
    for name, kind, flags, _, offset, length, *_ in rows:
        start = strings[4] + name
        label = elf[start:elf.index(b'\0', start)].decode()
        if kind in (4, 9) and length:  # SHT_RELA, SHT_REL
            raise Refused('the object has relocations (%s)' % label)
        if label == '.text':
            code = elf[offset:offset + length]
        elif flags & 2 and length:  # SHF_ALLOC
            raise Refused('%s holds %d bytes; only .text is copied' % (label, length))
    if not code:
        raise Refused('no code')
    if len(code) > LIMIT:
        raise Refused('%d bytes; at most %d fit before offset 700h' % (len(code), LIMIT))
    if len(code) % 4:
        raise Refused('%d bytes: not whole words' % len(code))
    return code


def assemble(tool, source=SOURCE):
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder) / 'stub.o'
        subprocess.run([tool, '-little', '--isa=sh4', '-o', str(out), str(source)], check=True)
        return text_of(out.read_bytes())


def array(code):
    lines = ['/* SPDX-License-Identifier: GPL-3.0-only */',
             '/* Generated from pack_hook_stub.S by tools/make_pack_hook_stub.py. Do not edit. */',
             'static const uint8_t kui_pack_hook_stub[%d] = {' % len(code)]
    lines += ['    ' + ' '.join('0x%02x,' % b for b in code[i:i + 16]) for i in range(0, len(code), 16)]
    return '\n'.join(lines + ['};', ''])


def committed(path=OUTPUT):
    """The bytes of the array in the repository."""
    body = Path(path).read_text().split('{', 1)[1].split('}', 1)[0]
    return bytes(int(item, 16) for item in body.replace(',', ' ').split())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    tool = assembler()
    if not tool:
        print('no SH assembler here (sh-elf-as or sh4-linux-gnu-as)', file=sys.stderr)
        return NO_ASSEMBLER
    try:
        text = array(assemble(tool))
    except Refused as why:
        print('%s: %s' % (SOURCE.name, why), file=sys.stderr)
        return 1
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text() != text:
            print('%s is not what %s gives; run tools/make_pack_hook_stub.py' % (OUTPUT.name, SOURCE.name),
                  file=sys.stderr)
            return 1
        print('PASS %s matches %s (%s)' % (OUTPUT.name, SOURCE.name, Path(tool).name))
        return 0
    OUTPUT.write_text(text)
    print('%s: %d bytes of %d' % (OUTPUT.name, len(committed()), LIMIT))
    return 0


if __name__ == '__main__':
    sys.exit(main())
