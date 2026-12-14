# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: the inventory of the owner's files this study read by name (sizes, CRC-32 and
SHA-256 only). Run with python3 -I from outside the corpus folder. usage: inputs.py CORPUS_GAMES FOLDER/FILE..."""
import hashlib, os, sys, zlib
for rel in sys.argv[2:]:
    b = open(os.path.join(sys.argv[1], rel), 'rb').read()
    print('%-52s %9d %08X %s' % (rel, len(b), zlib.crc32(b) & 0xFFFFFFFF, hashlib.sha256(b).hexdigest()))
