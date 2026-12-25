# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.8: per program, the start-up model with and without the stage's lease calls
(run_models.sh). For the game's own requests after the start-up call (the lease's three calls are left out by their
caller, the call's return address): how many in each run, whether each request of the shorter list gets the same
address in both, any request that got no block, the most bytes the game holds at once (allocations less releases,
by address; block headers not counted) and the free bytes left beside the lease at that peak (pool - 0x47000 lease
- its 32-byte header - that peak; an upper bound, headers aside). Also how many log entries were kept (the model
keeps 65,536) and where each run ends.
usage: leasecmp.py MODEL_DIR NAME...  |  leasecmp.py --table LEASECMP.jsonl"""
import json, sys, os
if sys.argv[1] == '--table':
    print('%-5s %-8s %-6s %-9s %-11s %-7s %-6s %-9s %-10s %-10s %s' % ('prog', 'pool', 'sp', 'inits', 'requests', 'same',
          'failed', 'releases', 'peak live', 'free beside', 'ends (without lease / with)'))
    for l in open(sys.argv[2]):
        r = json.loads(l)
        print('%-5s %-8s %-8s %-7s %-11s %-7s %-6d %-9s %-10d %-10d %s / %s' % (r['program'], r['call']['r4'], r['call']['sp'],
              '%d/%d' % tuple(r['initializer_entries']), '%d/%d' % tuple(r['requests']), r['same_addresses'],
              r['failed_with_lease'], '%d/%d' % tuple(r['releases']), r['peak_live_bytes_with_lease'],
              r['free_at_peak_with_lease'], '%s at %d' % (r['end'][0][0], r['end'][0][2]), '%s at %d' % (r['end'][1][0], r['end'][1][2])))
    sys.exit(0)
d = sys.argv[1]
def load(name):
    o = json.load(open(os.path.join(d, name + '.json')))
    e = [json.loads(l) for l in open(os.path.join(d, name + '.err')) if l.startswith('{')]
    lg = [x for x in e if 'alloc_log' in x]
    return o, (lg[-1] if lg else {'alloc_log': [], 'entries': 0}), e
def game(log, ret):
    return [x for x in log['alloc_log'] if x['caller'] != ret]
def peak(entries):
    live = {}; cur = top = 0
    for x in entries:
        if x['kind'] == 'allocate' and int(x['r0'], 16):
            live[x['r0']] = int(x['r4'], 16); cur += live[x['r0']]; top = max(top, cur)
        elif x['kind'] == 'release' and x['r4'] in live:
            cur -= live.pop(x['r4'])
    return top, cur
for n in sys.argv[2:]:
    o0, l0, e0 = load(n + '-nl'); o1, l1, e1 = load(n + '-l')
    h = o0['hits'][0]; ret = h['pr']; pool = int(h['r5'], 16)
    g0 = game(l0, ret); g1 = game(l1, ret)
    a0 = [x for x in g0 if x['kind'] == 'allocate']; a1 = [x for x in g1 if x['kind'] == 'allocate']
    k = min(len(a0), len(a1))
    same = all(a0[i]['r4'] == a1[i]['r4'] and a0[i]['r0'] == a1[i]['r0'] for i in range(k))
    failed = sum(1 for x in a1 if int(x['r0'], 16) == 0)
    top, cur = peak(g1)
    lease = [x for x in e1 if 'lease_calls' in x]
    print(json.dumps(dict(program=n, call=dict(r4=h['r4'], r5=h['r5'], pr=h['pr'], sp=h['sp'], step=h['steps']),
        initializer_entries=[len(o0['hits']), len(o1['hits'])], lease_calls=lease[0]['lease_calls'] if lease else None,
        requests=[len(a0), len(a1)], compared=k, same_addresses=same, failed_with_lease=failed,
        releases=[sum(1 for x in g0 if x['kind'] == 'release'), sum(1 for x in g1 if x['kind'] == 'release')],
        log_entries_kept=[l0['entries'], l1['entries']], peak_live_bytes_with_lease=top,
        free_at_peak_with_lease=pool - 0x47000 - 32 - top, first_requests=[(x['r4'], x['r0']) for x in a1[:6]],
        end=[[o0['end'], o0['pc'], o0['steps']], [o1['end'], o1['pc'], o1['steps']]])))
