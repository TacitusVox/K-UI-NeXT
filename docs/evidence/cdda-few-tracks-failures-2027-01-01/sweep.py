#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each program's own start on the PC model, with and without the CD music reader's 0x47000 lease.

usage: GAMES=unpacked_programs RECORDS=launch_records MAKE_DISC=../cdda-roadsters-drawing-buffer/make_disc.py \\
       sweep.py INSTRUCTIONS "id id ..."      (beside ./emu_rd, built with rd_hw-whole-disc.patch)
RECORDS holds the .nvr records of K-UI's launch check; their words 177, 178, 188, 189 and 190 are the pool's
allocate and release, the address after its initializer call, and the pool's address and size.
Prints failed requests, disc reads outside main memory, and who writes into the lease's range."""
import glob,os,struct,subprocess,sys,json
from concurrent.futures import ThreadPoolExecutor
STEPS=sys.argv[1];out=[]
def rec(i):
    f=glob.glob(os.environ['RECORDS']+'/%s-*/*'%i);b=open(f[0],'rb').read();return struct.unpack('<%dI'%(len(b)//4),b[:len(b)//4*4])
def go(a):
    i,lease=a;d=glob.glob(os.environ['GAMES']+'/%s-*'%i)[0]
    w=rec(i)
    if not os.path.exists(i+'.disc'):
        open(i+'.disc','w').write(subprocess.run([sys.executable,'-I',os.environ['MAKE_DISC'],d],capture_output=True,text=True).stdout)
    al,rl,ret,pool,size=w[177],w[178],w[188],w[189],w[190];n='s%s%s'%(i,'L' if lease else 'N')
    e=dict(os.environ,EMU_DISC=i+'.disc',EMU_GDLOG=n+'.gd',EMU_ALLOCLOG='%x,%x'%(al,rl),EMU_TRACE='1')
    if lease:e['EMU_LEASE']='%x,%x,%x,%x,47000'%(ret,al,rl,size-0x47040)
    else:e['EMU_RANGE']='%x,%x'%(pool+32,pool+0x47020)
    try:subprocess.run(['./emu_rd',d+'/IP.BIN',d+'/1ST_READ.BIN',STEPS,'8c000000',STEPS],env=e,stdout=open(n+'.out','w'),stderr=open(n+'.err','w'),timeout=560)
    except subprocess.TimeoutExpired:pass
    L=None;wr=[];bad=0;ls=''
    for l in open(n+'.err'):
        if l.startswith('{"alloc_log"'):L=json.loads(l)
        if l.startswith('{"lease'):ls=json.loads(l)['lease_calls'][1]
        if l.startswith('{"writer'):wr.append(json.loads(l))
    for l in open(n+'.gd'):
        try:x=json.loads(l)
        except:continue
        if x.get('command') in(16,17) and 'p' in x and int(x['p'][2],16)>>24 not in(0xc,0x8c,0xac):bad+=1
    zero=[(a['r4'],a['caller']) for a in (L or {'alloc_log':[]})['alloc_log'] if a['kind']=='allocate' and int(a['r0'],16)==0]
    w2=[(x['writer'],x['low'],x['high'],x['writes']) for x in wr]
    last='';
    for l in open(n+'.gd'):
        try:last=json.loads(l).get('file') or last
        except:pass
    sc=[l for l in open(n+'.err') if l.startswith('{"screens')];sc=json.loads(sc[0]) if sc else {}
    last='%s scr %s renders %s'%(last,sc.get('screens'),sc.get('renders'))
    return last+' | '+'%s %s pool %x+%x lease %s allocs %s zero %s badreads %d end %s | writers-in-lease %d %s'%(d.split('/')[-1][:32],'LEASE' if lease else 'plain',pool,size,ls,L and L['entries'],zero[:4],bad,L and (L['end'],L['pc']),len(w2),w2[:4])
ids=sys.argv[2].split() if len(sys.argv)>2 else '010 011 012 027 028 029 030 031 032 038 039 057 058 062 094 1024 1097 1209 1302 1303 1315 1453 1473 159 240 529 627 699 733 918 927 984'.split()
with ThreadPoolExecutor(4) as p:
    for r in p.map(go,[(i,l) for i in ids for l in(1,0)]):print(r,flush=True)
