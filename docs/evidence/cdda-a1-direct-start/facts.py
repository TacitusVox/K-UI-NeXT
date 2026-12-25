# SPDX-License-Identifier: GPL-3.0-only
# A1 direct-start spec: short facts from the owner's launcher files, read in place. Prints sizes, CRC-32s and
# SHA-256s; each disc's root entries for the launcher, the transfer files and the game program; whether each
# program holds a few file names; and where each holds the Ginsu staging top (8CFE0000) and restart stack
# (8C00F400). No program bytes or text are printed.
# usage: python3 -I facts.py DIR...   (each DIR holds a disc's startup-info.json and its collected files)
import hashlib, json, os, struct, sys, zlib
NAMES = [b'GINSU.INI', b'GINXFER', b'GINRESET', b'RELEASE.BIN', b'SPACERACE']
for d in sys.argv[1:]:
    info = json.load(open(os.path.join(d, 'startup-info.json')))
    print('== %s %s %s (%s); %d tracks, session LBA %d' % (info['product'], info['version'], info['region'],
          info['title'], len(info['tracks']), info['session_lba']))
    for name in sorted(os.listdir(d)):
        if name == 'startup-info.json': continue
        b = open(os.path.join(d, name), 'rb').read()
        print('%-14s %9d %08X %s' % (name, len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
    for e in info['inventory']:
        if e['path'] in ('1ST_READ.BIN', 'GINSU.INI', 'GINXFER.BIN', 'GINRESET.BIN', 'RELEASE.BIN', 'SPACERACE.BIN'):
            print('root %-14s LBA %6d %9d bytes' % (e['path'], e['lba'], e['bytes']))
    for name in ('1ST_READ.BIN', 'RELEASE.BIN', 'SPACERACE.BIN'):
        p = os.path.join(d, name)
        if not os.path.exists(p): continue
        b = open(p, 'rb').read()
        has = ' '.join('%s=%s' % (n.decode(), 'yes' if b.find(n) >= 0 else 'no') for n in NAMES)
        at = lambda v: ','.join('%08X' % (0x8c010000 + i) for i in range(0, len(b) - 3, 4)
                                if struct.unpack_from('<I', b, i)[0] == v) or '-'
        print('%-13s names: %s; 8CFE0000 at %s; 8C00F400 at %s; syMalloc=%s' % (name, has, at(0x8cfe0000),
              at(0x8c00f400), 'yes' if b.find(b'syMalloc Ver') >= 0 else 'no'))
