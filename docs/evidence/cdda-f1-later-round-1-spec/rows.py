# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.4: the four zero-tail rows' values from the owner's programs, read in place:
the prefix (the row's pool begin less the load address 8C010000), its SHA-256, the whole file's size and SHA-256,
the tail, and each row as C (the prototype's text in src/core/vmu_native_heap.c). The load, call, begin and pool
bytes are the start-up model's (models.txt; the F-1 study's call step). Hashes and addresses only.
usage: B2_CORPUS=... rows.py OUT.json"""
import hashlib, json, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
ROWS = [  # id prefix, title, load, call, begin, pool bytes
    ('1399', 'Vigilante 8: Second Offense (PAL, T13002D)', 0x8c05bac8, 0x8c05baca, 0x8c34e1c0, 0x00cade40),
    ('1400', 'Vigilante 8: Second Offense (US, T13002N)', 0x8c05bac8, 0x8c05baca, 0x8c34dea0, 0x00cae160),
    ('1232', 'Star Wars Demolition (PAL, T13010D-05)', 0x8c0c088a, 0x8c0c088c, 0x8c392bc0, 0x00c69440),
    ('1233', 'Star Wars Demolition (US, T23003N)', 0x8c0c0c2a, 0x8c0c0c2c, 0x8c392f80, 0x00c69080),
]
c = corpus.load(); out = []
for k, title, load, call, begin, pool in ROWS:
    gid = [i for i in sorted(c) if i.split('-')[0] == k][0]
    d = open(c[gid]['path'], 'rb').read()
    prefix = begin - 0x8c010000
    h = hashlib.sha256(d[:prefix]).digest()
    out.append(dict(id=gid, prefix=prefix, prefix_sha256=h.hex(), whole=len(d), whole_sha256=hashlib.sha256(d).hexdigest(),
                    tail=len(d) - prefix, load='%08x' % load, call='%08x' % call, begin='%08x' % begin,
                    pool_bytes='%08x' % pool, pool_end='%08x' % (begin + pool)))
    hx = ','.join('0x%02x' % b for b in h)
    print('    /* %s */\n    {%uu,{%s,\n               %s},\n     UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),UINT32_C(0x%08x),%uu},'
          % (title, prefix, hx[:16 * 5 - 1], hx[16 * 5:], load, call, begin, pool, len(d)))
json.dump(out, open(sys.argv[1], 'w'), indent=1)
