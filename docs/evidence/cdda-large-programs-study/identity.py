# SPDX-License-Identifier: GPL-3.0-only
"""Identities of the named programs: size, CRC-32, SHA-256, sectors, tracks. Never program bytes.
usage: B2_CORPUS=... python3 -I identity.py ID..."""
import hashlib, json, os, sys, zlib
root = os.environ['B2_CORPUS']
lib = json.load(open(root + '/library.json'))
def walk(o):
    if isinstance(o, dict):
        yield o
        for v in o.values(): yield from walk(v)
    elif isinstance(o, list):
        for v in o: yield from walk(v)
games = root + '/games'
for i in sys.argv[1:]:
    d = [x for x in os.listdir(games) if x.split('-')[0] == i]
    assert len(d) == 1, i
    p = os.path.join(games, d[0])
    ip = open(p + '/IP.BIN', 'rb').read()
    boot = ip[0x60:0x70].decode('latin1').strip()
    b = open(os.path.join(p, boot), 'rb').read()
    gdi = [l.split() for l in open(p + '/disc.gdi').read().splitlines()[1:] if l.strip()]
    print(d[0])
    print('  product %s version %s region %s boot %s date %s' % (ip[0x40:0x4a].decode('latin1').strip(),
        ip[0x4a:0x50].decode('latin1').strip(), ip[0x30:0x38].decode('latin1').strip(), boot, ip[0x50:0x58].decode('latin1')))
    print('  %d bytes, %d sectors, ends %08X, CRC-32 %08X' % (len(b), (len(b) + 2047) // 2048, 0x8c010000 + len(b), zlib.crc32(b)))
    print('  SHA-256 %s' % hashlib.sha256(b).hexdigest())
    print('  tracks %d (audio %d, data %d)' % (len(gdi), sum(t[2] == '0' for t in gdi), sum(t[2] != '0' for t in gdi)))
    print('  sectors per type:', sorted({(t[2], t[3]) for t in gdi}))
