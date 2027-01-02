# SPDX-License-Identifier: GPL-3.0-only
"""disc.py DISC.chd [OUT NAME ...]   lists a GD-ROM image's files, or copies the named ones to OUT (keep that private).
Needs chd_reader.py of the archived test kits (qvu1/) on PYTHONPATH."""
import hashlib
import struct
import sys
from pathlib import Path


def read(disc, lba, size):
    out = bytearray()
    while size > 0:
        n = min(size, 8 << 20)
        out += disc.read(lba, n)
        lba, size = lba + (n + 2047) // 2048, size - n
    return bytes(out)


def files(disc, where=None, prefix=''):
    """name, first sector, size of every file in the high-density area"""
    if where is None:
        volume = read(disc, 45016, 2048)
        assert volume[1:6] == b'CD001'
        where = struct.unpack_from('<I', volume, 158)[0], struct.unpack_from('<I', volume, 166)[0]
    table, at = read(disc, *where), 0
    while at < len(table):
        n = table[at]
        if not n:
            at = (at // 2048 + 1) * 2048
            continue
        entry, at = table[at:at + n], at + n
        name = entry[33:33 + entry[32]]
        if name in (b'\0', b'\1'):
            continue
        name = prefix + name.decode('latin1').split(';')[0]
        lba, size = struct.unpack_from('<I', entry, 2)[0], struct.unpack_from('<I', entry, 10)[0]
        if entry[25] & 2:
            yield from files(disc, (lba, size), name + '/')
        else:
            yield name, lba, size


if __name__ == '__main__':
    from chd_reader import Disc
    with Disc(Path(sys.argv[1])) as disc:
        for name, lba, size in files(disc):
            if len(sys.argv) == 2:
                print('%7d %10d %s' % (lba, size, name))
            elif name.upper() in [n.upper() for n in sys.argv[3:]]:
                data = read(disc, lba, size)
                Path(sys.argv[2]).mkdir(parents=True, exist_ok=True, mode=0o700)
                (Path(sys.argv[2]) / Path(name).name).write_bytes(data)
                print(name, size, hashlib.sha256(data).hexdigest())
