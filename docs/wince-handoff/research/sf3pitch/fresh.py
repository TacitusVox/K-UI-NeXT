from pathlib import Path as P
from collections import Counter
import csv,numpy as np,sys
for d in map(P,sys.argv[1:]):
 keys={int(idx):int(pc)for idx,pc,*rest in csv.reader((d/'keys.csv').open()) if idx and pc}
 tab=np.zeros(max(keys.keys())+1,dtype=np.uint32)
 for i,k in keys.items():
   if k==0x1c22d48:tab[i]=1
   if k==0x1c24974:tab[i]=2
   if k==0x1c23d20:tab[i]=3
   if k==0x1c23d2a:tab[i]=4
 x=np.memmap(d/'visits.dat',np.uint32,mode='r')
 x=x[:(len(x)//2)*2].reshape(-1,2)
 p=0;cnt={}
 while p<len(x):
    step,n=map(int,x[p])
    if p+n+1>len(x):break
    v=x[p+1:p+n+1]
    a=tab[v[:,0].clip(max=len(tab)-1)];cnt[step]=np.bincount(a,weights=v[:,1],minlength=5)[1:]
    p+=1+n
 groups=[]
 with (d/'survey.csv').open()as f:
    for r in csv.DictReader(f):
        if not r.get('update') or r.get('state')!='4' or not all(r.values()):continue
        r={k:int(v)for k,v in r.items()}
        if not groups or r['step']>groups[-1][-1]['step']+1:groups.append([])
        groups[-1].append(r)
 for g in groups[:3]:
    v=np.array([cnt[r['step']] for r in g if r['step']in cnt])
    if not len(v):continue
    print(d.name, g[0]['step'],len(v),'(poll,service,fill,tried)',*map(int,v.sum(axis=0)),end=' ')
    for k,a in {'poll':v[:,0], 'service':v[:,1],'either':v[:,:2].sum(axis=1)}.items():
      ix=np.where(a)[0];print(k,dict(Counter(np.diff(ix).tolist())),end=' ')
    print()
