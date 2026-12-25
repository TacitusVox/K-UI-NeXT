# SPDX-License-Identifier: GPL-3.0-only
"""The discs whose sound driver files are the same, byte for byte, as the ones on the discs named.
Reads each .DRV file on hand in place and prints sizes and hashes only.
usage: B2_CORPUS=... python3 -I driver_hashes.py ID [ID...]"""
import hashlib, os, sys
root = os.environ['B2_CORPUS'] + '/games'
want = set(sys.argv[1:])
files = {}
for d in sorted(os.listdir(root), key=lambda s: int(s.split('-')[0]) if s.split('-')[0].isdigit() else 0):
    for base, _, names in os.walk('%s/%s' % (root, d)):
        for n in names:
            if n.upper().endswith('.DRV'):
                b = open('%s/%s' % (base, n), 'rb').read()
                rel = os.path.relpath('%s/%s' % (base, n), '%s/%s' % (root, d))
                files.setdefault((len(b), hashlib.sha256(b).hexdigest()), []).append((d, rel))
for (size, sha), who in sorted(files.items()):
    if any(d.split('-')[0] in want for d, _ in who):
        print('== %d bytes sha256 %s: %d files' % (size, sha[:16], len(who)))
        for d, rel in who: print('   %-50s %s' % (d[:50], rel))
