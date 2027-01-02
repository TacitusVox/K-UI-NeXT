# SPDX-License-Identifier: GPL-3.0-only
"""find.py DISC.chd ...   looks for the Sofdec player by its code in every program, library and kernel of a disc.
Prints each file with a hit: how often each signature occurs, and where. Reads the disc and writes nothing.
The signatures are short runs of instructions around the places Surfer's edits touch, the same in all three programs."""
import sys
from pathlib import Path
import disc

SIGNATURES = {
    'clock choice': '0fe501e60b408364107f264f0b00f6680900224ff07f',
    'sound per service': '1144008901742144422c',
    'shortfall': '004af454084a0b40a365070a1a0bbe18983b114b01898c511c3b8f5ab83a114a05898d5b01e33360983b848000ea84840c600188088b',
    'picture copy': 'b2660946094668266b8d00eac63d290998292189a6381f8b00e756620177222404745663322404745661122404745662222404'
                    '7456633224047456611224047456620ce1222404745663763132248304e38d04743fa00900803a0689',
    'read done': '04e9b3668c39a3650b40941f08200a8bf5b009000365',
    'late picture': 'ce5101711e1c',
    'picture decoded': '836468e0fe0518e7'}


def hits(data, signature):
    at, out = data.find(signature), []
    while at >= 0:
        if not at & 1:
            out.append(at)
        at = data.find(signature, at + 1)
    return out


if __name__ == '__main__':
    from chd_reader import Disc
    for path in sys.argv[1:]:
        count = total = 0
        with Disc(Path(path)) as d:
            for name, lba, size in disc.files(d):
                if not name.upper().endswith(('.EXE', '.DLL', '.BIN')) or size > 12 << 20:
                    continue
                data = disc.read(d, lba, size)
                count, total = count + 1, total + size
                found = {k: hits(data, bytes.fromhex(v)) for k, v in SIGNATURES.items()}
                if any(found.values()):
                    print('%s: %s, %d bytes' % (Path(path).name, name, size))
                    for k, v in found.items():
                        print('    %-18s %d  %s' % (k, len(v), ' '.join(map(hex, v))))
        print('%s: %d files looked at, %d bytes' % (Path(path).name, count, total))
