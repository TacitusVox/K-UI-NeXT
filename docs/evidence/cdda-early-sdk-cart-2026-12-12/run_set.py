#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: the early-SDK programs (the 41 the early-SDK study's inputs.txt lists: 31 pd 1.09, 10 pd 1.07) on
the F-1 study's start-up model, at the start-up call the stage takes. For each program the model reached:
  1. the model run again to that call with its RAM dumped (scratch only; the dump holds the program);
  2. route_steps on the dump: the words that differ from the file, early_family() on the file and on the live
     image, each live comparison of the stage's early route, and the route's answer on the live image;
  3. nesting_roles on the file and on the dump: the nesting mode's parts.
  4. with more ROUTE_STEPS builds after JOBS (the prototype, the switch off): each one's early_family() on the
     live image and route answer, under "alt", in the order given.
INPUTS_TXT "all" takes every program of BASE_JSONL instead of the early-SDK list.
One JSON line per program, sorted by id. Prints ids, addresses, counts and hashes; the changed words themselves only
for CART (455) and Super Speed Racing (1280), and, for every program, those inside the route's parts.
usage: run_set.py GAMES EMU ROUTE_STEPS NESTING_ROLES BASE_JSONL INPUTS_TXT SCRATCH JOBS [ROUTE_STEPS ...]"""
import sys, os, json, subprocess
from concurrent.futures import ThreadPoolExecutor
G, EMU, RS, NR, basefile, inputs, scratch, jobs = sys.argv[1:9]
jobs = int(jobs); alts = sys.argv[9:]
base = {json.loads(l)['id']: json.loads(l) for l in open(basefile)}
want = []
if inputs == 'all':
    want = [(k, '-') for k in sorted(base)]
else:
    for l in open(inputs):
        f = l.split()
        if len(f) == 8 and f[0] in base:
            want.append((f[0], f[4]))       # id, pd version


def one(slot, gid, pd):
    b = base[gid]; out = {'id': gid, 'pd': pd, 'reached': bool(b.get('hits'))}
    if not b.get('hits'):
        return out
    h = b['hits'][0]
    ip = os.path.join(G, gid, 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, gid, name); dump = os.path.join(scratch, 'set%d.bin' % slot)
    e = subprocess.run([EMU, ip, prog, str(h['steps'] + 16), h['at'], '1'], capture_output=True, text=True,
                       env=dict(os.environ, EMU_DUMP=dump))
    v = json.loads([l for l in e.stderr.splitlines() if l.startswith('{"vbr"')][-1])
    out['call'] = {'at': h['at'], 'r4': h['r4'], 'r5': h['r5'], 'pr': h['pr'], 'vbr': v['vbr'], 'sr': v['sr']}
    out['route'] = json.loads(subprocess.run([RS, dump, prog, v['vbr'], v['sr']], capture_output=True, text=True).stdout)
    if gid.split('-')[0] not in ('455', '1280'):
        del out['route']['differs']       # other programs' changed data words stay out of the record
    out['alt'] = []
    for a in alts:
        x = json.loads(subprocess.run([a, dump, prog, v['vbr'], v['sr']], capture_output=True, text=True).stdout)
        out['alt'].append([x['early_family_live'], x['discover_live_image']])
    out['nesting_file'] = json.loads(subprocess.run([NR, prog], capture_output=True, text=True).stdout)
    out['nesting_live'] = json.loads(subprocess.run([NR, prog, dump], capture_output=True, text=True).stdout)
    os.remove(dump)
    return out


def lane(k):
    return [one(k, g, pd) for i, (g, pd) in enumerate(want) if i % jobs == k]


res = []
with ThreadPoolExecutor(jobs) as ex:
    for part in ex.map(lane, range(jobs)):
        res += part
for r in sorted(res, key=lambda r: r['id']):
    print(json.dumps(r, sort_keys=True))
