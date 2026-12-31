from pathlib import Path as P
import csv,numpy as np,sys
for d in map(P,sys.argv[1:]):
 t={int(r['iteration']):int(r['stereo_pairs']) for r in csv.DictReader((d/'telemetry.csv').open()) if all(r.values())}
 groups=[]
 for r in csv.DictReader((d/'survey.csv').open()):
    if not r.get('update') or r.get('state')!='4' or not all(r.values()):continue
    r={k:int(v)for k,v in r.items()}
    if r['step']not in t:continue
    if not groups or r['step']>groups[-1][-1]['step']+1:groups.append([])
    groups[-1].append(r)
 for g in groups[:3]:
    rate=g[0]['rate'];a=np.array([t[r['step']]for r in g],np.int64)*rate//44100
    q=np.array([r['read_bytes']//2 for r in g],np.int64);w=np.array([r['write_bytes']//2 for r in g],np.int64)
    rr=np.cumsum(np.diff(q,prepend=0)%3072);cached=(w-q-1)%3072+1
    lag=a-rr;lag-=lag.min()
    predicted=cached-lag
    fmt=lambda x:np.round(np.percentile(x,[0,50,100])/rate*1000,1)
    print(d.name,len(g),g[0]['step'],rate,'lag ms',fmt(lag),'cached',fmt(cached),'model',fmt(predicted),'min at',g[np.argmin(predicted)]['step'])
