#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec 3.5: for each named program, the start-up model (EMU_CCR) dumps its RAM at the heap call the stage
hooks; live_reads then runs the stage's discovery and finder on that dump. One JSON line per program. The dump
holds the program as the model has it: it stays in SCRATCH and is removed.
usage: python3 -I live_points.py GAMES EMU_CCR LIVE_READS MODEL_BASE_JSONL SCRATCH ID:EXTENT ..."""
import sys, os, json, subprocess
G, EMU, PROBE, BASEFILE, SCRATCH = sys.argv[1:6]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
base = {json.loads(l)['id'].split('-')[0]: json.loads(l) for l in open(BASEFILE)}
for want in sys.argv[6:]:
    num, extent = want.split(':')
    b = base[num]; gid = b['id']; h = b['hits'][0]
    ip = os.path.join(G, gid, 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    dump = os.path.join(SCRATCH, 'live-%s' % num)
    one = subprocess.run([EMU, ip, os.path.join(G, gid, name), str(h['steps'] + 4), h['at']], capture_output=True, text=True,
                         env=dict(os.environ, EMU_LATE='1', EMU_CCR='1', EMU_HW=HW, EMU_DUMPAT='%s:%d' % (dump, h['steps'])))
    d = {}
    for l in one.stderr.splitlines():
        if l.startswith('{'):
            try: d.update(json.loads(l))
            except ValueError: pass
    out = {'id': gid, 'call_step': h['steps'], 'ccr_at_call': d.get('ccr_at_call'), 'dump_step': d.get('step'),
           'vbr': d.get('vbr'), 'sr': d.get('sr')}
    if d.get('vbr'):
        pr = subprocess.run([PROBE, dump + '.1', extent, d['vbr'], d['sr']], capture_output=True, text=True)
        out['probe'] = json.loads(pr.stdout) if pr.returncode == 0 else {'failed': pr.returncode}
    try: os.remove(dump + '.1')
    except OSError: pass
    print(json.dumps(out, sort_keys=True), flush=True)
