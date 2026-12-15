#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec: the CCR each program has at the heap call the stage hooks, by the start-up model with EMU_CCR
(make_emu_ccr.py). One JSON line per program: id, the call step, the modelled CCR at the call, and the CCR
writes before the call (pc, step, modelled value). Programs are read in place (IP.BIN and the executable,
paths passed to the compiled model); nothing of a program's bytes is printed.
usage: python3 -I ccr_at_call.py GAMES EMU_CCR MODEL_BASE_JSONL ROUTE_JSONL [ID ...]
       (no ID: every READY row of ROUTE_JSONL)"""
import sys, os, json, subprocess
G, EMU, BASEFILE, ROUTE = sys.argv[1:5]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
base = {json.loads(l)['id']: json.loads(l) for l in open(BASEFILE)}
route = [json.loads(l) for l in open(ROUTE)]
want = sys.argv[5:] or [r['id'] for r in route if r.get('result') == 'READY']
for gid in want:
    if gid not in base:
        gid = [k for k in base if k.split('-')[0] == gid][0]
    b = base[gid]
    if not b.get('hits'):
        print(json.dumps({'id': gid, 'no_call': True})); continue
    h = b['hits'][0]
    ip = os.path.join(G, gid, 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, gid, name)
    env = dict(os.environ, EMU_LATE='1', EMU_CCR='1', EMU_HW=HW)
    one = subprocess.run([EMU, ip, prog, str(h['steps'] + 4), h['at']], capture_output=True, text=True, env=env)
    d = {}
    for l in one.stderr.splitlines():
        if l.startswith('{'):
            try: d.update(json.loads(l))
            except ValueError: pass
    w = [x for x in (d.get('cache') or {}).get('ccr_writes', []) if not x['after']]
    print(json.dumps({'id': gid, 'at': h['at'], 'call_step': h['steps'], 'sr_model_base': h['sr'],
                      'ccr_at_call': d.get('ccr_at_call'), 'sr_at_ccr': d.get('sr_at_ccr'),
                      'ccr_writes_before': [[x['pc'], x['step'], x['v']] for x in w]}, sort_keys=True), flush=True)
