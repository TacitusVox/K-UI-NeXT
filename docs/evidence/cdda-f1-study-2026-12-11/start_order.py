#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: does each program set up its SDK interrupt table before its start-up heap call?
The reader's stage binds the SDK SCI route at that call (its phase 0xA) and needs the table to be there.
F1 Racing Championship stopped at that bind on the console on 9 December (phase 0xA, detail 7).
For every program the start-up model took to its first start-up heap call:
  1. the stage's route admission (route_at_call.c, production code) on the model's memory at the call;
  2. the model run again with a watch on the table's copy (VBR+0x600) and on the ERI slot (VBR+0x25C):
     the writes before the call, and in AFTER more steps after it.
One JSON line per program. Memory dumps go to SCRATCH only (they hold the program) and are overwritten.
usage: start_order.py GAMES EMU ROUTE_AT_CALL BASE_JSONL SCRATCH JOBS AFTER [number ...]"""
import sys,os,json,subprocess
from concurrent.futures import ThreadPoolExecutor
G,EMU,RT,basefile,scratch,jobs,after=sys.argv[1:8]
jobs=int(jobs); want=set(sys.argv[8:])
base=[json.loads(l) for l in open(basefile)]
def one(slot,b):
    gid=b['id']; out={'id':gid,'reached':bool(b.get('hits'))}
    if not b.get('hits'): return out
    h=b['hits'][0]
    ip=os.path.join(G,gid,'IP.BIN'); name=open(ip,'rb').read(0x70)[0x60:0x70].decode().strip()
    prog=os.path.join(G,gid,name); dump=os.path.join(scratch,'dump%d.bin'%slot)
    args=[EMU,ip,prog,str(h['steps']+16),h['at']]
    e=subprocess.run(args+['1'],capture_output=True,text=True,env=dict(os.environ,EMU_DUMP=dump))
    line=[l for l in e.stderr.splitlines() if l.startswith('{"vbr"')]
    if not line: out['reached']=False; return out
    v=json.loads(line[-1]); vbr=int(v['vbr'],16)
    r=json.loads(subprocess.run([RT,dump,prog,v['vbr'],v['sr']],capture_output=True,text=True).stdout)
    w=subprocess.run(args+[after],capture_output=True,text=True,
        env=dict(os.environ,EMU_WATCH='%08x,%08x'%((vbr+0x600)&0x1fffffff,(vbr+0x25c)&0x1fffffff)))
    wl=json.loads([l for l in w.stderr.splitlines() if l.startswith('{"watch"')][-1])
    t,s=wl['watch']
    out.update({'call_at_step':h['steps'],'vbr':v['vbr'],'route':r['result'],'structural':r['structural'],
        'extent':r['extent'],'extent_ok':r['extent_ok'],
        'live_image_equals_file':r['live_image_equals_file'],
        'table_writes_before_call':t['writes_before_first_break'],'table_first_write_step':t['first_step'],
        'table_writes_after_call':t['writes_after_first_break'],'table_first_write_after_step':t['first_after_step'],
        'eri_writes_before_call':s['writes_before_first_break'],'eri_writes_after_call':s['writes_after_first_break'],
        'eri_first_write_after_step':s['first_after_step'],'steps_after_call':wl['steps']-h['steps'],'end':wl['end']})
    return out
work=[b for b in base if not want or b['id'].split('-')[0] in want]
def lane(k): return [one(k,b) for i,b in enumerate(work) if i%jobs==k]
res=[]
with ThreadPoolExecutor(jobs) as ex:
    for part in ex.map(lane,range(jobs)): res+=part
for r in sorted(res,key=lambda r:r['id']): print(json.dumps(r))
