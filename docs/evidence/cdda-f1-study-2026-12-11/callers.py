#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: for a two-call program, find the function holding the second
call site (walk back to STS.L PR,@-R15), then count the words that name it
and the BSR/BRA instructions that reach it. Addresses and counts only.
usage: callers.py REPO GAMES number..."""
import sys,os,struct,json
G=sys.argv[2]
E4=json.load(open(os.path.join(sys.argv[1],'docs/evidence/cdda-ef-sizing-2026-12-09/e4-calls.json')))
for p in sys.argv[3:]:
    gid=[g for g in E4 if g.startswith(p+'-')][0]
    ip=open(os.path.join(G,gid,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
    d=open(os.path.join(G,gid,name),'rb').read();n=len(d)
    out=[]
    for c in E4[gid]['calls']:
        at=c['load']-0x8c010000
        # walk back to the nearest 4f22 (sts.l pr,@-r15) at most 0x200 bytes
        f=None
        for b in range(at,max(at-0x200,0),-2):
            if struct.unpack_from('<H',d,b)[0]==0x4f22: f=b;break
        if f is None: out.append({'load':'%08x'%c['load'],'function':None});continue
        fa=0x8c010000+f
        words=[0x8c010000+o for o in range(0,n-3,4) if (struct.unpack_from('<I',d,o)[0]&0x1fffffff)==(fa&0x1fffffff)]
        bsr=[]
        for o in range(0,n-1,2):
            op=struct.unpack_from('<H',d,o)[0]
            if (op&0xe000)==0xa000:  # bra/bsr
                disp=op&0xfff
                if disp&0x800: disp-=0x1000
                if 0x8c010000+o+4+2*disp==fa: bsr.append(0x8c010000+o)
        out.append({'load':'%08x'%c['load'],'call':'%08x'%c['call'],'function':'%08x'%fa,'back':at-f,
                    'words':['%08x'%w for w in words],'branches':['%08x'%b for b in bsr]})
    print(gid[:40],json.dumps(out))
