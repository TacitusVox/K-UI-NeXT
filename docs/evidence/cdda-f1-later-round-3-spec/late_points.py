#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1's later kinds, round 3 (the late route bind): for each named program, when it sets its SDK interrupt table
up after its start-up heap call, when it first calls the drive, and what the route admission and the late rule say
at the call and at that first drive call.

For each program:
  1. the start-up model (make_emu_late.py's) from power-on to STEPS with EMU_LATE: the heap call, every table
     episode after it, the firmware calls, the register writes and the cache operations;
  2. the model again with dumps of its RAM at the heap call and at the first GDROM call after it (vector BC);
  3. late_probe (production route code and the late rule) on the two dumps.
One JSON line per program. Dumps go to SCRATCH only (they hold the program as the model has it) and are removed.
usage: late_points.py GAMES EMU_LATE LATE_PROBE MODEL_BASE_JSONL SCRATCH STEPS ID[:EXTENT] ...
       (EXTENT: the bytes the stage's image has; left out, the program extent's answer)"""
import sys, os, json, subprocess
G, EMU, PROBE, BASEFILE, SCRATCH, STEPS = sys.argv[1:7]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
base = {}
for l in open(BASEFILE):
    r = json.loads(l); base[r['id'].split('-')[0]] = r
def lines(err):
    out = {}
    for l in err.splitlines():
        if l.startswith('{'):
            try: out.update(json.loads(l))
            except ValueError: pass
    return out
for want in sys.argv[7:]:
    num, _, extent = want.partition(':')
    b = base[num]; gid = b['id']; h = b['hits'][0]
    ip = os.path.join(G, gid, 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, gid, name)
    env = dict(os.environ, EMU_LATE='1', EMU_HW=HW)
    one = subprocess.run([EMU, ip, prog, STEPS, h['at']], capture_output=True, text=True, env=env)
    d = lines(one.stderr)
    fw = d.get('fw_log', [])
    gd = [x for x in fw if x['vector'] == 'bc']
    eps = [e for e in d.get('table_log', []) if e['after']]
    out = {'id': gid, 'initializer': h['at'], 'call_step': h['steps'], 'sp_at_call': h['sp'], 'sr_at_call': h['sr'],
           'vbr_changes': d.get('vbr_changes'), 'table_writes_before_call': d.get('table_writes_before'),
           'table_episodes_after_call': [{k: e[k] for k in ('first', 'last', 'writes', 'lo', 'hi', 'pc', 'pr', 'sr', 'eri_writes', 'rxi_writes', 'eri', 'rxi')} for e in eps[:8]],
           'firmware_totals': d.get('fw_totals'), 'firmware_before_first_gd': [{k: x[k] for k in ('step', 'vector', 'r7', 'caller', 'sr')} for x in fw if not gd or x['step'] < gd[0]['step']][:12],
           'first_gd_calls': [{k: x[k] for k in ('step', 'r7', 'caller', 'sr')} for x in gd[:4]],
           'cache': d.get('cache'), 'ccr_writes': None, 'reg_writes_after_call': d.get('reg_writes_after'),
           'end': d.get('end'), 'end_step': d.get('steps')}
    # the registers written between the heap call and the first drive call, by block
    stop = gd[0]['step'] if gd else 1 << 62
    blocks = {}
    for x in d.get('reg_log', []):
        if x['step'] >= stop: continue
        a = int(x['a'], 16) if isinstance(x['a'], str) else x['a']
        key = ('INTC' if 0xffd00000 <= a < 0xffd00010 else 'CCN' if 0xff000000 <= a < 0xff000040 else 'TMU' if 0xffd80000 <= a < 0xffd80030
               else 'SCI' if 0xffe00000 <= a < 0xffe00020 else 'SCIF' if 0xffe80000 <= a < 0xffe80028 else 'DMAC' if 0xffa00000 <= a < 0xffa00044
               else 'CPG/WDT' if 0xffc00000 <= a < 0xffc00010 else 'BSC' if 0xff800000 <= a < 0xff800050 else 'RTC' if 0xffc80000 <= a < 0xffc80040
               else 'system chip masks' if 0xa05f6900 <= a < 0xa05f6940 else 'other %08x' % (a & 0xffff0000))
        blocks[key] = blocks.get(key, 0) + 1
    out['registers_written_before_first_gd'] = blocks
    out['reg_log_complete'] = d.get('reg_writes_after', 0) <= 1024
    if gd:
        dump = os.path.join(SCRATCH, 'late-%s' % num)
        two = subprocess.run([EMU, ip, prog, str(gd[0]['step'] + 4), h['at']], capture_output=True, text=True,
                             env=dict(env, EMU_DUMPAT='%s:%d,%d' % (dump, h['steps'], gd[0]['step'])))
        pts = [json.loads(l) for l in two.stderr.splitlines() if l.startswith('{"dump"')]
        if len(pts) == 2:
            args = [PROBE, prog, extent or '0'] + ['%s=%s.%d:%s:%s' % (n, dump, i + 1, p['vbr'], p['sr']) for i, (n, p) in enumerate(zip(('call', 'first_gd'), pts))]
            pr = subprocess.run(args, capture_output=True, text=True)
            out['probe'] = json.loads(pr.stdout) if pr.returncode == 0 and pr.stdout.strip() else {'failed': pr.returncode}
            out['dump_points'] = [{k: p[k] for k in ('step', 'vbr', 'sr', 'pc')} for p in pts]
        for i in (1, 2):
            try: os.remove('%s.%d' % (dump, i))
            except OSError: pass
    print(json.dumps(out, sort_keys=True), flush=True)
