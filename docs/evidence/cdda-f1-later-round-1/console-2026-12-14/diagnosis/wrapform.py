# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): for each program the driver
# census gives a Maple wrapper (drivers426's JSON lines), whether the wrapper has the early (pd 1.46) wrapper form
# that the reader's SDK coherence stage accepts for driver family 3 (vmu_native_sdk_coherence_stage.inc,
# early_uniform: its 18 fixed words, a MOV.W in word 3 and the FF0F mask word it names), counted by driver family
# and by whether normscan.py found a lock normalizer; and the per-program answer for the ids given.
# Reads the programs in place; prints ids, addresses and counts only.
# usage: python3 -I wrapform.py DRIVERS426.jsonl NORMALIZERS.jsonl [ID-PREFIX...]
import sys, json, struct, collections
LOAD_PHYSICAL = 0x0C010000
FORM = [0x4f22, 0x7ff4, 0x0002, 0, 0x2f42, 0x4009, 0x1f51, 0x4009, 0xc90f, 0x1f02, 0x0002, 0x2039, 0xcbf0, 0x400e,
        0, 0x0009, 0, 0, 0x66f2, 0x6573, 0x430b, 0x54f1]
FIXED = [i for i, w in enumerate(FORM) if w]
def early_form(data, wrapper):
    off = (wrapper & 0x1FFFFFFF) - LOAD_PHYSICAL
    if off < 0 or off + 44 > len(data):
        return False
    ops = struct.unpack_from('<22H', data, off)
    if any(ops[i] != FORM[i] for i in FIXED) or (ops[3] >> 8) != 0x93:
        return False
    mask_at = off + 10 + 2 * (ops[3] & 0xFF)
    return mask_at + 2 <= len(data) and struct.unpack_from('<H', data, mask_at)[0] == 0xFF0F
norm = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
wanted = sys.argv[3:]
counts = collections.Counter()
for line in open(sys.argv[1]):
    r = json.loads(line)
    if r.get('family') not in (2, 3) or not r.get('layout'):
        continue
    pid = r['path'].split('/')[-2]
    data = open(r['path'], 'rb').read()
    ok = early_form(data, int(r['wrapper'], 16))
    has = bool(norm[pid].get('normalizer_stores'))
    counts[(r['family'], has, ok)] += 1
    if any(pid.startswith(w + '-') for w in wanted):
        print(json.dumps({'id': pid, 'family': r['family'], 'wrapper': r['wrapper'], 'early_wrapper_form': ok,
                          'normalizer': has}))
for (family, has, ok), n in sorted(counts.items()):
    print(json.dumps({'family': family, 'normalizer': has, 'early_wrapper_form': ok, 'programs': n}))
