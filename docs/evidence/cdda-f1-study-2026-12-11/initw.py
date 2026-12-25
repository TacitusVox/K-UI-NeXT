#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: what the heap initializer writes into the reader's stage
window [0CE00000, 0CFF0000). Runs the model with two breaks, the
initializer's entry and its return address, and prints the window's write
range at each. usage: initw.py GAMES EMU ROWS_JSON number..."""
import json,sys,os,subprocess
G,emu,rowsf=sys.argv[1:4]
rows={r['id'].split('-')[0]:r for r in json.load(open(rowsf))}
for p in sys.argv[4:]:
    r=rows[p]; d=os.path.join(G,r['id'])
    ip=open(os.path.join(d,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
    o=subprocess.run([emu,os.path.join(d,'IP.BIN'),os.path.join(d,name),'400000000',
        r['initializer']+','+r['return_pr'],'400000'],capture_output=True,text=True,timeout=1800)
    j=json.loads(o.stdout)
    out=[]
    for h in j['hits'][:3]:
        out.append((h['at'],h['steps'],h['stage_writes'],h['sp']))
    print(r['id'][:30],'pool',r['begin'],r['pool_end'],out,flush=True)
