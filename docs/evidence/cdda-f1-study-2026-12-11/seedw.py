#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: the eight candidates (the round-1 rows and the Suzuki Alstare pair) under each seed for the
model's unknown inputs (hardware reads, firmware state, floating-point results): at the first entry to the
initializer, the pool, the caller and the stack, and the write ranges so far in the reader's stage window
[0CE00000, 0CFF0000) and low area [0C004000, 0C008000), and the model's counts of what it cannot work out
(branches on a marked T, stores through a marked address, store-queue flushes into RAM, bytes the flash
calls marked). A control (a program K-UI proves and the console plays) is run the same way against the base
run's call, which section 1 shows equal to K-UI's proof.
usage: seedw.py GAMES EMU ROWS_JSON MAXSTEPS SEED,SEED,... [BASE_JSONL control-number...]"""
import json, os, subprocess, sys
G, emu, rowsf, maxsteps = sys.argv[1:5]
seeds = [int(x) for x in sys.argv[5].split(',')]
todo = [r for r in json.load(open(rowsf)) if r['kind'] in ('round-1', 'needs-late-route-bind')]
if len(sys.argv) > 7:
    want = sys.argv[7:]; base = {}
    for l in open(sys.argv[6]):
        b = json.loads(l)
        if b['id'].split('-')[0] in want: base[b['id'].split('-')[0]] = b
    for n in want:
        b = base[n]; h = b['hits'][0]
        todo.append({'id': b['id'], 'control': True, 'initializer': b['inits'][0][0], 'begin': h['r4'],
                     'pool_bytes': h['r5'], 'return_pr': h['pr'], 'sp': h['sp']})
for r in todo:
    d = os.path.join(G, r['id']); ip = open(os.path.join(d, 'IP.BIN'), 'rb').read(0x70)
    name = ip[0x60:0x70].decode('ascii').strip(); out = {'id': r['id'], 'seeds': {}}
    if r.get('control'): out['control'] = True
    for s in seeds:
        env = dict(os.environ, EMU_SEED=str(s))
        o = subprocess.run([emu, os.path.join(d, 'IP.BIN'), os.path.join(d, name), maxsteps, r['initializer'], '1'],
                           capture_output=True, text=True, env=env, timeout=1800)
        j = json.loads(o.stdout)
        if not j['hits']:
            out['seeds'][s] = {'reached': False, 'end': j['end']}; continue
        h = j['hits'][0]
        out['seeds'][s] = {'reached': True, 'steps': h['steps'],
                           'equals_row': [h['r4'], h['r5'], h['pr'], h['sp']] == [r['begin'], r['pool_bytes'], r['return_pr'], r['sp']],
                           'stage_writes': h['stage_writes'], 'reader_low_writes': h['reader_low_writes'], 'minsp': h['minsp'],
                           'marked_branches': h['marked_branches'], 'marked_address_stores': h['marked_address_stores'],
                           'marked_address_stores_to_ram': h['marked_address_stores_to_ram'],
                           'first_marked_address_store': h['first_marked_address_store'],
                           'sq_ram_flushes': h['sq_ram_flushes'], 'fw_marked_bytes': h['fw_marked_bytes']}
    print(json.dumps(out), flush=True)
