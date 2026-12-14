# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): for the programs named, the
# driver's lock cell, the lock pointer the worker expects for the driver's family (drivers426's lock_expected,
# kui_vmu_native_lock_pointer) and the lock cell's word in the file as loaded, with normscan.py's normalizer
# stores. Reads the programs in place; prints ids, addresses and words of the lock cell only.
# usage: python3 -I lockwords.py DRIVERS426.jsonl NORMALIZERS.jsonl ID-PREFIX...
import sys, json, struct
LOAD_PHYSICAL = 0x0C010000
norm = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
wanted = sys.argv[3:]
for line in open(sys.argv[1]):
    r = json.loads(line)
    pid = r['path'].split('/')[-2]
    if not any(pid.startswith(w + '-') for w in wanted):
        continue
    if r.get('family') is None:
        print(json.dumps({'id': pid, 'family': None}))
        continue
    data = open(r['path'], 'rb').read()
    off = (int(r['lock_cell'], 16) & 0x1FFFFFFF) - LOAD_PHYSICAL
    word = struct.unpack_from('<I', data, off)[0] if 0 <= off <= len(data) - 4 else None
    print(json.dumps({'id': pid, 'family': r['family'], 'lock_cell': r['lock_cell'],
                      'lock_expected': r['lock_expected'],
                      'lock_in_file': None if word is None else '%08x' % word,
                      'normalizer_stores': norm[pid].get('normalizer_stores')}))
