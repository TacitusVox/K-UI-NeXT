#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pack-disc hook against the owner's transfer file
(docs/pack-hook-proof-spec.md, 6.4). Run by hand:

    python3 tests/test_pack_hook_original.py /path/to/GINXFER.BIN
    KUI_PACK_HOOK_ORIGINAL=/path/to/GINXFER.BIN python3 tests/test_pack_hook_original.py

The file is the owner's and is never committed: this test holds its hash,
its size and offsets in it, and no byte of it. With no file it runs nothing
and says so, and exits with 77; a pass exits with 0, a failure with 1.

It runs the file's code to offset 7Ch, where the copy and the context search
are done, once as it is and once as K-UI's module prepares its sector, and
compares memory and registers. The program it starts is authored.
"""
import ctypes
import hashlib
import os
import random
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import make_pack_hook_stub as tool
from pack_hook_model import AREA, RAM, Reader, machine, pattern, run

SHA256 = 'fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3'
BYTES, HEADER, CODE = 8436, 0x2000, 244
PARTLY = 0x7C                       # the copy and the search are done here
SECOND = 0x2E                       # the code finds itself again: bsr at 2Ah leaves this in PR
BLOCK = 0x8CFD0000                  # where the launcher stages the file
SECTORS, CONTEXT = 48, 7 * 2048     # the authored program, its context block
STAGED = (BLOCK - SECTORS * 2048) & ~0xFFFF
FAD, FLASH_AT = 300000 + 150, 0x100 + 4 + 20
NOT_RUN = 77


def prepared(sector):
    """The sector as src/core/pack_hook.c makes it."""
    with tempfile.TemporaryDirectory() as folder:
        library = Path(folder) / 'pack_hook.so'
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-shared', '-fPIC', '-O1',
                        '-I', str(ROOT / 'include'), '-o', str(library)] +
                       [str(ROOT / 'src/core' / name) for name in
                        ('pack_hook.c', 'retail_image.c', 'hash.c', 'data.c')], check=True)
        make = ctypes.CDLL(str(library)).kui_pack_hook_sector
        make.restype = ctypes.c_bool
        make.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint32,
                         ctypes.c_bool, ctypes.c_char_p]
        out = ctypes.create_string_buffer(2048)
        stub = tool.committed()
        assert make(sector, stub, len(stub), FAD, False, out), 'the sector is not the known one'
        return out.raw


def program(header):
    """The next program: junk with one context block, which is the header's
    magic, version, id and size before junk of its own."""
    data = bytearray(random.Random(11).randbytes(SECTORS * 2048))
    data[CONTEXT:CONTEXT + 16] = header[:16]
    return bytes(data)


def execute(sector, header, code):
    """Run a staged copy to PARTLY; the machine, its reader and PR at the
    second instruction, where the hook joins the original code."""
    m = machine(BLOCK + HEADER, sector, header)
    m.ram[STAGED - RAM:STAGED - RAM + len(code)] = code
    data = pattern(0x4B504831 + FAD, 0, 32 * 512)
    reader = Reader(m, {FAD + i: data[i * 2048:i * 2048 + 2048] for i in range(32)})
    run(m, reader, BLOCK + HEADER + 4)
    joined = m.pr
    run(m, reader, BLOCK + HEADER + PARTLY)
    return m, reader, joined


def compare(original):
    """The comparison for a transfer file's bytes."""
    header = bytearray(original[:HEADER])
    struct.pack_into('<2I', header, 16, STAGED, SECTORS)    # as a launcher fills it
    header = bytes(header)
    assert struct.unpack_from('<I', header, 12)[0] == HEADER
    code = program(header)
    # What follows the file in its last sector is not the file's.
    sector = original[HEADER:].ljust(2048, b'\0')
    hooked = bytearray(prepared(sector))
    # K-UI's flash of half a second is 33 million steps here.
    struct.pack_into('<I', hooked, FLASH_AT, 2)

    plain, silent, plain_joined = execute(sector, header, code)
    changed, reader, changed_joined = execute(bytes(hooked), header, code)
    assert not silent.calls, 'the original code called the disc entry'
    assert [c[1:4] for c in reader.calls if c[0] == 'REQUEST'] == [(17, FAD, 1), (17, FAD + 1, 31)]
    want = code[:CONTEXT] + header + code[CONTEXT + HEADER:]
    at = AREA - RAM
    assert bytes(plain.ram[at:at + len(want)]) == want, 'the original copy is not the program with the header'
    assert bytes(changed.ram[at:at + len(want)]) == want, 'the hooked copy differs'
    assert plain.r[1:10] == changed.r[1:10], (plain.r, changed.r)
    assert plain_joined == changed_joined == BLOCK + HEADER + 4
    assert plain.pr == changed.pr == BLOCK + HEADER + SECOND
    assert plain.sr == changed.sr


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('KUI_PACK_HOOK_ORIGINAL')
    if not path:
        print('NOT RUN: file not supplied (the owner\'s GINXFER.BIN); this is not a pass')
        return NOT_RUN
    original = Path(path).read_bytes()
    if len(original) != BYTES or hashlib.sha256(original).hexdigest() != SHA256:
        print('FAIL: that is not the recorded transfer file')
        return 1
    compare(original)
    print('PASS the original transfer code: the same memory, r1 to r9, PR and SR with and without the hook')
    return 0


if __name__ == '__main__':
    sys.exit(main())
