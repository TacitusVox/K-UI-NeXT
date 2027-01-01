# SPDX-License-Identifier: GPL-3.0-only
exec(open(__import__('os').environ['KUI_ANALYSIS']+'/cmp.py').read().split("if __name__")[0])
W=1.57
for tag,g in(('29a',load('meas-in')),('29b',load('meas2'))):
    for t,r,p in g:
        R=[q for q in r['requests'] if q['ended']]
        tot=sum(q['sectors'] for q in R); wait=sum(q['ms'] for q in R)/1000
        out=[]
        for mb in (1,2,3,4):
            cap=mb*512; lru={}; clock=0; hit=0; hw=0
            for q in R:
                s=range(q['lba'],q['lba']+q['sectors']); h=sum(x in lru for x in s)
                hit+=h
                if h==q['sectors']: hw+=q['ms']/1000
                for x in s: clock+=1; lru.pop(x,None); lru[x]=clock
                while len(lru)>cap: lru.pop(next(iter(lru)))
            out.append('%dMB: %d%% of sectors, %.1fs of waiting'%(mb,100*hit/tot,hw))
        seq=sum(q['ms'] for a,q in zip(R,R[1:]) if q['lba']==a['lba']+a['sectors'])/1000
        gap=sum(max(0,(a['before']-q['before'])-a['ms']/1000) for a,q in zip(R,R[1:]) if q['lba']==a['lba']+a['sectors'])
        idle_open=W*sum(s['open'] and s['pc'] in US for s in r['samples'])/len(r['samples'])
        print(tag,t,'%.0fs'%r['head']['seconds'],'%.1f MB read, reads open %.1fs, idle while open %.1fs; follow-on reads %.1fs open, %.1fs between them'%(tot/512,wait,idle_open*r['head']['seconds'],seq,gap)); print('    repeats:',out)
