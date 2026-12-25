# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): for the programs named, where
# each P2 store into the lock cell (normscan.py) stands against the Maple initializer's call that K-UI's layout names
# (drivers426's maple_call): the nearest STS.L PR,@-R15 before the store (the routine's PR save), whether an RTS
# lies between the store and the call (if not, the store runs before the call in the same straight-line code), and
# the JSR sites between them. Reads the programs in place; prints ids and addresses only.
# usage: python3 -I between.py DRIVERS426.jsonl NORMALIZERS.jsonl ID-PREFIX...
import sys, json, struct
LOAD = 0x8C010000
norm = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
wanted = sys.argv[3:]
for line in open(sys.argv[1]):
    r = json.loads(line)
    pid = r['path'].split('/')[-2]
    if not any(pid.startswith(w + '-') for w in wanted) or not r.get('layout'):
        continue
    data = open(r['path'], 'rb').read()
    call = int(r['maple_call'], 16)
    for s in norm[pid].get('normalizer_stores') or []:
        store = int(s, 16)
        out = {'id': pid, 'store': s, 'maple_call': r['maple_call'].upper()}
        o = store - LOAD
        save = None
        for k in range(o, max(o - 0x100, 0), -2):
            if struct.unpack_from('<H', data, k)[0] == 0x4F22:
                save = '%08X' % (LOAD + k)
                break
        out['pr_save_before'] = save
        if store < call and call - store <= 0x400:
            words = [(LOAD + k, struct.unpack_from('<H', data, k)[0]) for k in range(o + 2, call - LOAD, 2)]
            out['rts_between'] = any(w == 0x000B for _, w in words)
            out['jsr_between'] = ['%08X' % a for a, w in words if (w & 0xF0FF) == 0x400B]
        else:
            out['rts_between'] = None
        print(json.dumps(out))
