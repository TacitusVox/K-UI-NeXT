# SPDX-License-Identifier: GPL-3.0-only
"""replay.py: the card reader alone, over one emulator run's times of sound reads and picture copies.
Finds loss chances that give the console's own loss and half-speed shares per movie. No feedback into the game."""
import csv,sys,random
CL=[('Mattel',354192,3284),('Krome',319729,2349),('Intro',322078,27135)]
def load(d):
    polls=[];yuv=[];reads=[];cur=None
    for r in csv.reader(open(d+'/ksim.csv')):
        if not r or r[0]=='us': continue
        e=r[1]
        if e=='poll': polls.append((float(r[0]),int(r[3])))
        elif e=='yuv': yuv.append(float(r[0]))
        elif e=='start':
            f=int(r[3]); c=[i for i,(n,a,l) in enumerate(CL) if a<=f<a+l]
            if c: cur=[float(r[0]),None,f,int(r[4]),c[0]]; reads.append(cur)
        elif e=='done' and cur: cur[1]=float(r[0])
    return polls,yuv,[x for x in reads if x[1]]
def blk(fad,b): return ((fad-150)*2352+16+b)//512
def replay(data,pf,ps,yf,ys,seed=1,good=330.,gap=22.,loss=1050.,slowus=330.,xf=0.,xs=0.,span=900.):
    polls,yuv,reads=data; rnd=random.Random(seed).random
    hits=sorted([(t,'p',n) for t,n in polls]+[(t+k*span/3,'y',1) for t in yuv for k in range(3)])
    out={}; hi=0; slow=level=0; since=15; off=0.
    import bisect; T=[h[0] for h in hits]
    last=None
    for s,e,f,n,c in reads:
        if c!=last: slow=level=0; since=15; last=c
        o=out.setdefault(c,[0,0,0,0,0.,0.])   # blocks, slow blocks, losses, slow losses, busy us, gap us
        t=s; total=blk(f+n-1,2047)-blk(f,0)+1; i=0; i0=bisect.bisect_left(T,t)
        while i<total:
            isslow=slow>0; a=t+gap; b=a+good+(slowus if isslow else 0); lost=None
            while i0<len(T) and T[i0]<a: i0+=1
            j=i0
            while j<len(T) and T[j]<b:
                k=hits[j]; p=(ps if isslow else pf) if k[1]=='p' else (ys if isslow else yf)
                if any(rnd()<p for _ in range(k[2])): lost=T[j]; break
                j+=1
            if lost is None and (xs if isslow else xf) and rnd()<(xs if isslow else xf)*(b-a)/1e6: lost=a+(b-a)*rnd()
            if lost is not None:
                o[2]+=1
                if isslow: o[3]+=1; slow=0
                else:
                    if since<8: level=min(2,level+1)
                    elif level: level-=1
                    since=0; slow=16<<level
                t=max(lost,a+loss-gap); i0=j+1; continue
            o[0]+=1; i+=1
            if isslow: o[1]+=1; slow-=1
            elif since<15: since+=1
            t=b; i0=j
        o[4]+=t-s
    return {CL[c][0]:dict(per1000=round(1000*o[2]/o[0],1),slow=round(100*o[1]/o[0],1),slowshare=round(o[3]/max(1,o[2]),2),perfast=round(o[1]/max(1,o[2]-o[3]),1),ms=round(o[4]/o[0]/1000,3)) for c,o in out.items()}
if __name__=='__main__':
    d=load(sys.argv[1])
    for a in sys.argv[2:]:
        v=[float(x) for x in a.split(',')]
        r=replay(d,*v)
        print(a,' '.join('%s %s'%(k,tuple(x.values())) for k,x in r.items()))
