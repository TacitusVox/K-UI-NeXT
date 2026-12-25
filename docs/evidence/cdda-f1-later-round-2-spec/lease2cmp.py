# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec 3.9: per program, the start-up model without the lease (nl) and with the lease at
the start-up call and again at every second call (l2), from run_models_r2.sh. Gives every entry to the initializer
(its return, pool, stack and step), the lease's three calls at the first start and at each second start, and, for
the game's own requests (entries whose caller is neither call's return: the lease's calls and the initializer's own
release of the pool are left out): how many in each run, whether each request of the shorter list gets the same
address in both, any request with no block, the most bytes the game holds at once and the bytes left beside the
lease at that peak (pool - 0x47000 - its 32-byte header - the peak; headers aside), and where each run ends.
Addresses and counts only. usage: lease2cmp.py MODEL_DIR models_r2.txt"""
import json, os, sys
d = sys.argv[1]
def load(name):
    o = json.load(open(os.path.join(d, name + '.json')))
    e = [json.loads(l) for l in open(os.path.join(d, name + '.err')) if l.startswith('{')]
    lg = [x for x in e if 'alloc_log' in x]
    return o, (lg[-1] if lg else {'alloc_log': [], 'entries': 0}), e
def peak(entries):
    live = {}; cur = top = 0
    for x in entries:
        if x['kind'] == 'allocate' and int(x['r0'], 16):
            live[x['r0']] = int(x['r4'], 16); cur += live[x['r0']]; top = max(top, cur)
        elif x['kind'] == 'release' and x['r4'] in live:
            cur -= live.pop(x['r4'])
    return top
for line in open(sys.argv[2]):
    if line.startswith('#') or not line.strip(): continue
    name, folder, init, a, r, ret, r5, ret2, skip = line.split()
    o0, l0, e0 = load(name + '-nl'); o1, l1, e1 = load(name + '-l2')
    rets = {ret, ret2}
    g0 = [x for x in l0['alloc_log'] if x['caller'] not in rets]; g1 = [x for x in l1['alloc_log'] if x['caller'] not in rets]
    a0 = [x for x in g0 if x['kind'] == 'allocate']; a1 = [x for x in g1 if x['kind'] == 'allocate']
    k = min(len(a0), len(a1))
    pool = int(r5, 16)
    top = peak(g1)
    print(json.dumps(dict(program=name,
        initializer_entries=[[dict(pr=h['pr'], r4=h['r4'], r5=h['r5'], sp=h['sp'], step=h['steps']) for h in o['hits']] for o in (o0, o1)],
        lease_first=[x['lease_calls'] for x in e1 if 'lease_calls' in x],
        lease_second=[dict(calls=x['lease2_calls'], step=x['at_step'], start=x['start']) for x in e1 if 'lease2_calls' in x],
        requests=[len(a0), len(a1)], compared=k,
        same_addresses=all(a0[i]['r4'] == a1[i]['r4'] and a0[i]['r0'] == a1[i]['r0'] for i in range(k)),
        failed_with_lease=sum(1 for x in a1 if int(x['r0'], 16) == 0),
        releases=[sum(1 for x in g0 if x['kind'] == 'release'), sum(1 for x in g1 if x['kind'] == 'release')],
        log_entries_kept=[l0['entries'], l1['entries']], skips=[l0.get('skips'), l1.get('skips')],
        peak_live_bytes_with_lease=top, free_at_peak_with_lease=pool - 0x47000 - 32 - top,
        first_requests=[(x['r4'], x['r0'], x['caller']) for x in a1[:3]],
        end=[[o0['end'], o0['pc'], o0['steps']], [o1['end'], o1['pc'], o1['steps']]]), sort_keys=True))
