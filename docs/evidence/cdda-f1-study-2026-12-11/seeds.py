#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: run the start-up model under several seeds for its unknown
inputs (hardware reads, firmware state, floating-point results) and print, per program, every distinct (r4,r5,pr,sp)
seen at the first entry to the initializer.
usage: seeds.py GAMES EMU MAXSTEPS SEED,SEED,... BASE_JSONL folder-id..."""
import json,glob,sys,os,subprocess
games,emu,maxsteps=sys.argv[1],sys.argv[2],sys.argv[3]
seeds=[int(x) for x in sys.argv[4].split(',')]
base={}
for l in open(sys.argv[5]):
    r=json.loads(l); base[r['id']]=r
for gid in sys.argv[6:]:
    r=base[gid]
    if len(r.get('inits',[]))!=1:
        print(json.dumps({'id':gid,'skip':'inits %d'%len(r.get('inits',[]))}),flush=True);continue
    d=os.path.join(games,gid)
    ip=open(os.path.join(d,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode('ascii','replace').strip()
    seen={};miss=[]
    for sd in seeds:
        env=dict(os.environ,EMU_SEED=str(sd))
        o=subprocess.run([emu,os.path.join(d,'IP.BIN'),os.path.join(d,name),maxsteps,r['inits'][0][0],'1'],capture_output=True,text=True,env=env,timeout=1800)
        try: j=json.loads(o.stdout)
        except Exception: miss.append((sd,'error'));continue
        if not j['hits']: miss.append((sd,j['end'],j['pc']));continue
        h=j['hits'][0];k=(h['r4'],h['r5'],h['pr'],h['sp'],h['m4'],h['m5'])
        seen.setdefault('|'.join(map(str,k)),[]).append(sd)
    b=(r.get('hits') or [None])[0]
    print(json.dumps({'id':gid,'base':b and '|'.join(map(str,(b['r4'],b['r5'],b['pr'],b['sp'],b['m4'],b['m5']))),'seen':seen,'miss':miss}),flush=True)
