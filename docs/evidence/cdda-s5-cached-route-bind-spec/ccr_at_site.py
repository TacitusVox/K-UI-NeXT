#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec: the CCR at the heap call for programs the base model has no hit for. Breaks the start-up model
(EMU_CCR, make_emu_ccr.py) at the call instruction the K-UI record names (the stage check's "call"[1]) and
prints the modelled CCR there. Programs are read in place; nothing of a program's bytes is printed.
usage: python3 -I ccr_at_site.py GAMES EMU_CCR STAGE_JSONL STEPS ID ..."""
import sys, os, json, subprocess
G, EMU, STAGE, STEPS = sys.argv[1:5]
HW = 'a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
st = {json.loads(l)['id']: json.loads(l) for l in open(STAGE)}
for want in sys.argv[5:]:
    gid = [k for k in st if k.split('-')[0] == want][0]
    site = st[gid]['proto']['call'][1]
    ip = os.path.join(G, gid, 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, gid, name)
    one = subprocess.run([EMU, ip, prog, STEPS, site], capture_output=True, text=True,
                         env=dict(os.environ, EMU_LATE='1', EMU_CCR='1', EMU_HW=HW))
    d = {}
    for l in one.stderr.splitlines():
        if l.startswith('{'):
            try: d.update(json.loads(l))
            except ValueError: pass
    w = [x for x in (d.get('cache') or {}).get('ccr_writes', []) if not x['after']]
    end = None
    for l in one.stdout.splitlines():
        try: j = json.loads(l); end = (j.get('end'), j.get('steps'))
        except ValueError: pass
    print(json.dumps({'id': gid, 'site': site, 'ccr_at_call': d.get('ccr_at_call'), 'sr_at_ccr': d.get('sr_at_ccr'),
                      'ccr_writes_before': [[x['pc'], x['step'], x['v']] for x in w], 'end': end}, sort_keys=True), flush=True)
