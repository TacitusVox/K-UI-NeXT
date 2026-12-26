from multiprocessing import Pool
from fp_fit import d,run,fmt
G=[dict(model='poisson',rate=float(r),single=s,mean_n=m,cmd_us=c,mask_us=15.,read_us=3.)
   for r in (300,400,500,650,800) for s in (0.,.3,.5,.7) for m in (2.,4.,8.,14.) for c in (120.,200.,300.,450.,700.)]
G+=[dict(model='frame2',fixed_n=n,cmd_us=c,mask_us=15.,read_us=3.,phase_us=p,jitter_us=j,extra_p=x,extra_n=n if x else 0)
   for n in (16,24,32,40) for c in (200.,300.,400.) for p in (500.,4000.,9000.) for j in (1000.,6000.) for x in (0.,.5)]
O=[('as delivered',{}),('wait 512',dict(wait_us=512*1.28)),('wait 1024',dict(wait_us=1024*1.28)),('wait 4096',dict(wait_us=4096*1.28)),
   ('wait 8192',dict(wait_us=8192*1.28)),('keep blocks',dict(keep=True)),('keep + wait 4096',dict(keep=True,wait_us=4096*1.28)),('ring 270 ms',dict(ring='m1'))]
def f(k):
  try: r=run(seconds=60.,seeds=(1,2),**k); return d(r),k,fmt(r)
  except Exception as e: return 99,k,repr(e)
def g(a):
  n,o,k=a; return n,fmt(run(seconds=300.,seeds=(1,2,3),**dict(k,**o)))
if __name__=='__main__':
  with Pool(4) as p:
    R=sorted(p.map(f,G,chunksize=4),key=lambda x:x[0]); print(len(G),'loads')
    for a,k,s in R[:5]:
      print('\nd=%.2f'%a,s,'\n    ',{x:y for x,y in k.items() if x not in('mask_us','read_us')})
      for n,s2 in p.map(g,[(n,o,k) for n,o in O]): print('   %-18s'%n,s2)
