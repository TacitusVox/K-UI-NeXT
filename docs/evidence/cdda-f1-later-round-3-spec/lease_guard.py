#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 3 (the late route bind): the lease across the game's late table set-up, in the
start-up model. For each named line of round 1's models.txt: the model (make_emu_late.py's) with the stage's three
lease calls at the start-up call's return (EMU_LEASE, as round 1's run_models.sh gives them: the rest of the pool,
the 0x47000-byte lease, the release) and a guard on the lease's payload [pool+0x20, pool+0x20+0x47000): how many
writes land in it after the heap call (no reader code runs in the model, so every one would be the game's), when
the game sets its interrupt table up, and the game's own requests before and after that (count, failures).
One JSON line per program. usage: lease_guard.py GAMES EMU_LATE MODELS_TXT STEPS NAME ..."""
import sys, os, json, subprocess
G, EMU, MODELS, STEPS = sys.argv[1:5]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
rows = {}
for l in open(MODELS):
    if l.startswith('#') or not l.strip(): continue
    name, d, init, a, r, ret, r5 = l.split(); rows[name] = (d, init, a, r, ret, r5)
for name in sys.argv[5:]:
    d, init, a, r, ret, r5 = rows[name]
    env = dict(os.environ, EMU_HW=HW, EMU_ALLOC='%s,%s' % (a, r), EMU_ALLOCLOG='%s,%s' % (a, r), EMU_LATE='1',
               EMU_LEASE='%s,%s,%s,%x,47000' % (ret, a, r, int(r5, 16) - 0x47000 - 0x40))
    ip = os.path.join(G, d, 'IP.BIN'); prog = os.path.join(G, d, open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip())
    first = subprocess.run([EMU, ip, prog, STEPS, init], capture_output=True, text=True, env=env)
    hit = json.loads(first.stdout)['hits'][0]; pool = int(hit['r4'], 16)
    lo, hi = (pool + 0x20) & 0x1fffffff, (pool + 0x20 + 0x47000) & 0x1fffffff
    run = subprocess.run([EMU, ip, prog, STEPS, init], capture_output=True, text=True, env=dict(env, EMU_GUARD='%08x,%08x' % (lo, hi)))
    o = json.loads(run.stdout); e = {}
    for l in run.stderr.splitlines():
        if l.startswith('{'):
            try: e.update(json.loads(l))
            except ValueError: pass
    eps = [x for x in e.get('table_log', []) if x['after']]
    setup = eps[0]['first'] if eps else None
    gd = [x['step'] for x in e.get('fw_log', []) if x['vector'] == 'bc']
    log = [x for x in e.get('alloc_log', []) if x['caller'] != ret]
    al = [x for x in log if x['kind'] == 'allocate']
    def part(lo_step, hi_step):
        q = [x for x in al if lo_step <= x['step'] < hi_step]
        return {'requests': len(q), 'failed': sum(1 for x in q if int(x['r0'], 16) == 0),
                'inside_lease': sum(1 for x in q if lo <= (int(x['r0'], 16) & 0x1fffffff) < hi)}
    big = 1 << 62
    print(json.dumps({'program': name, 'pool': hit['r4'], 'pool_bytes': hit['r5'], 'call_step': hit['steps'],
        'lease_calls': e.get('lease_calls'), 'lease_payload': ['%08x' % (lo | 0x80000000), '%08x' % (hi | 0x80000000)],
        'guard_writes': e.get('guard_writes'), 'guard_first_pc': e.get('guard_first_pc'), 'guard_first_step': e.get('guard_first_step'),
        'table_set_up_first_step': setup, 'first_gd_step': gd[0] if gd else None,
        'requests_before_table': part(0, setup or big), 'requests_table_to_first_gd': part(setup or big, gd[0] if gd else big),
        'requests_after_first_gd': part(gd[0] if gd else big, big), 'log_entries_kept': e.get('entries'),
        'releases': sum(1 for x in log if x['kind'] == 'release'),
        'end': [o.get('end'), o.get('steps')]}, sort_keys=True), flush=True)
