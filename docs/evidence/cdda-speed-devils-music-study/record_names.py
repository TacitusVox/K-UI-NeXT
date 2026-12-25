# SPDX-License-Identifier: GPL-3.0-only
"""How far the changed halfwords are from every place in the program that K-UI's launch record names. The reader looks at
those places again while the game runs, so a row must stay away from them.
usage: ../cdda-f1-later-round-1-spec/dump_records.sh TREE ../cdda-run-fix/retail-native-cdda-1897440c59f4.kui DUMPS 1218 1219 1220
       B2_CORPUS=DIR python3 -I -B record_names.py DUMPS > record_names.txt
DUMPS holds K-UI's records (1,024 bytes each, no program bytes) and the list of the programs they are for."""
import hashlib, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows as R

for n, line in enumerate(open(os.path.join(sys.argv[1], 'paths.tsv')), 1):
    k = {'1218': 'pal', '1219': 'jp', '1220': 'us'}[line.split('-')[0]]
    d = open(os.path.join(sys.argv[1], 'rec.%d' % n), 'rb').read()[:1024]
    words = [struct.unpack_from('<I', d, o)[0] for o in range(0, 1024, 4)]
    size = R.ID[k][3]
    named = sorted({(w & 0x1FFFFFFF) | 0x80000000 for w in words if w >> 29 in (0, 4, 5) and R.BASE <= ((w & 0x1FFFFFFF) | 0x80000000) < R.BASE + size})
    print('%s: record %s, whole program named (%d bytes): %s; places in the program: %d' % (k, hashlib.sha256(d).hexdigest(), size, size in words, len(named)))
    for grp, sites in (('the two size words', [a for _, a, _, _, _ in R.rows(k) if abs(a - R.P[k]['ch']) < 8]),
                       ('every other changed halfword', [a for _, a, _, _, _ in R.rows(k) + R.tv_rows(k) if abs(a - R.P[k]['ch']) >= 8])):
        far, a, x = min((abs(a - x), a, x) for a in sites for x in named)
        print('   %-30s nearest: %08x to %08x, %d bytes' % (grp, a, x, far))
