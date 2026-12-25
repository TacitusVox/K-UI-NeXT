# SPDX-License-Identifier: GPL-3.0-only
"""Which known dumps apply to the owner's two Star Gladiator 2 copies?
1. Rebuild the owner's GDI text from the bundle's normalised disc.gdi and the
   image names in the owner's launch records; its CRC-32 must equal the
   console's GDICRC (validated first on Looney Tunes, whose original GDI the
   owner sent: D7766DAC).
2. Print the TOSEC and Redump catalogue rows for both discs and compare every
   track length in the bundle's startup-info.json (the owner's track files)
   with them. Track CRCs of the owner's files are not in the bundle.
usage: python3 -I -B sg2_known_dumps.py BUNDLE REPO"""
import json, os, re, sys, zlib
corpus, repo = sys.argv[1], sys.argv[2]
G = os.path.join(corpus, 'games')

def rebuild(folder, base):
    t = open(os.path.join(G, folder, 'disc.gdi'), 'rb').read().decode()
    out = []
    for line in t.split('\n'):
        m = re.match(r'^(\d+ \d+ \d+ \d+ )disc(\d\d)\.(bin|raw)( \d+)$', line)
        out.append('%s"%s%s.%s"%s' % (m.group(1), base, m.group(2), m.group(3), m.group(4)) if m else line)
    return '\n'.join(out).encode()

print('# 1. GDI text rebuilt with the owner\'s image names (CRC-32 of the text)')
for folder, base, want in (
        ('677-T15108D-LOONEY-TUNES-SPACE-RACE', 'Looney Tunes - Space Race (Europe) (En,Fr,De,Es,It,Nl)', 0xD7766DAC),
        ('1231-T1204M-STAR-GLADIATOR-2', 'Star Gladiator 2 - Nightmare of Bilstein (Japan)', 0x312C7302),
        ('1230-6107181-STAR-GLADIATOR-2', 'Star Gladiator 2 - Nightmare of Bilstein (Japan) (Tentou Taikenban)', 0x5E104122)):
    b = rebuild(folder, base)
    got = zlib.crc32(b) & 0xffffffff
    print('%-38s rebuilt %08X console %08X %s' % (folder, got, want, 'equal' if got == want else 'DIFFERENT'))

def catalogue(path):
    rows = {}; name = None
    for line in open(path, encoding='utf-8', errors='replace'):
        f = line.rstrip('\n').split('\t')
        if f[0] == 'G': name = f[2]; rows[name] = []
        elif f[0] == 'T' and name: rows[name].append((int(f[1]), int(f[2]), f[3]))
    return rows
tosec = catalogue(os.path.join(repo, 'data', 'known-dumps', 'tosec.db'))
redump = catalogue(os.path.join(repo, 'data', 'known-dumps', 'redump.db'))
print()
print('# 2. catalogue rows naming Star Gladiator 2')
for label, cat in (('tosec', tosec), ('redump', redump)):
    for name, trs in cat.items():
        if 'Star Gladiator 2' in name:
            sel = [t for t in trs if t[0] in (1, 2, 3, 66)]
            print('%s: %s: %d tracks listed; %s' % (label, name, len(trs),
                  ', '.join('t%d %d %s' % t for t in sel)))
print()
print('# 3. the owner\'s track lengths (bundle startup-info.json) against the rows')
for folder, tname, rname in (
        ('1231-T1204M-STAR-GLADIATOR-2', 'Star Gladiator 2 - Nightmare of Bilstein v1.002 (1999)(Capcom)(JP)[!]',
         'Star Gladiator 2 - Nightmare of Bilstein (Japan)'),
        ('1230-6107181-STAR-GLADIATOR-2', None,
         'Star Gladiator 2 - Nightmare of Bilstein (Japan) (Tentou Taikenban)')):
    d = json.load(open(os.path.join(G, folder, 'startup-info.json')))
    own = {t['number']: t['file_bytes'] for t in d['tracks']}
    if tname:
        ts = {n: b for (n, b, c) in tosec[tname]}
        same = sum(1 for n in own if ts.get(n) == own[n])
        print('%s: %d tracks; TOSEC lengths equal for %d of %d' % (folder, len(own), same, len(own)))
    else:
        print('%s: %d tracks; no TOSEC row' % (folder, len(own)))
    rs = {n: b for (n, b, c) in redump[rname]}
    for n, b in rs.items():
        print('   Redump t%d %d bytes; owner t%d %d bytes; difference %d bytes = %d sectors of 2352' % (
            n, b, n, own[n], b - own[n], (b - own[n]) // 2352))
