# SPDX-License-Identifier: GPL-3.0-only
"""Shared loading for the Star Gladiator 2 Capcom-logo diagnosis.
Reads the owner's files in place; prints nothing itself. Uses the plasma
study's decoder (docs/evidence/cdda-sg2-plasma-study/sh4.py) by repo path."""
import hashlib, os, struct, sys, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'docs', 'evidence', 'cdda-sg2-plasma-study'))
import sh4  # noqa: E402

ROWS = {
    'J': ('1231-T1204M-STAR-GLADIATOR-2',
          '7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037'),
    'T': ('1230-6107181-STAR-GLADIATOR-2',
          '21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f'),
}

def row_dir(corpus, which):
    return os.path.join(corpus, 'games', ROWS[which][0])

def load(corpus, which):
    p = os.path.join(row_dir(corpus, which), '1ST_READ.BIN')
    d = open(p, 'rb').read()
    h = hashlib.sha256(d).hexdigest()
    if h != ROWS[which][1]:
        raise SystemExit('%s: 1ST_READ.BIN SHA-256 %s is not the expected input' % (which, h))
    img = sh4.Image(d)
    img.crc = zlib.crc32(d) & 0xffffffff
    img.sha = h
    return img

def word(img, a):
    return struct.unpack_from('<I', img.d, a - img.base)[0]

def iface_table(img):
    """gdFs 'Lib Handle' interface table: just after the 'Lib Handle End' marker."""
    a = img.d.find(b'Lib Handle End  ', 0x8c0a0000 - img.base)
    return img.base + a + 20

def excerpt(img, a, b, out):
    pc = a
    while pc < b:
        out.append('    %08X: %04X  %s' % (pc, img.h16(pc), sh4.dis(img, pc)))
        pc += 2
