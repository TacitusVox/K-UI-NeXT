# Run beside hm2.py, sim2.py (../../cdda-h1/console-2026-12-08/study/heisei-model) and a model/ folder with
# tables.py, sim.py (../../cdda-dry-rings-study-2026-12-04).
import sys,itertools
from multiprocessing import Pool
from hm2 import run,fmt
T=dict(cuts_s=118.,loose_s=13.8,rebuilt_pct=17.4,fulls_s=7.5,dry_min=53.)
def d(r): return sum(abs(r[k]-v)/v for k,v in T.items())
G=[]
for rate in (60,120,180,250,350):
  for single in (0.0,0.5,0.8):
    for mean_n in (0.01,2.,8.):
      for cmd in (30.,300.):
        G.append(dict(model='poisson',rate=float(rate),single=single,mean_n=mean_n,cmd_us=cmd,mask_us=15.,read_us=3.))
for n,cmd in ((256,6.),(256,10.),(128,20.),(64,60.),(48,100.),(32,200.),(32,300.),(64,200.)):
  for ph in (500.,3000.):
    for xp in (0.,.5,1.):
      G.append(dict(model='frame2',fixed_n=n,cmd_us=cmd,mask_us=min(15.,cmd/2),read_us=1.,phase_us=ph,jitter_us=1000.,extra_p=xp,extra_n=n if xp else 0))
def f(k):
  try: r=run(seconds=60.,seeds=(1,2),**k); return d(r),k,fmt(r)
  except Exception as e: return 99,k,repr(e)
if __name__=='__main__':
  with Pool(4) as p: R=sorted(p.map(f,G,chunksize=2),key=lambda x:x[0])
  print(len(G),'loads; target cut/s 118 full/s 7.5 rr/s 13.8 reb% 17.4 dry/min 53 cut/rr 8.5 vis 3.3')
  for a,k,s in R[:14]: print('d=%.2f'%a,s,'\n    ',{x:y for x,y in k.items() if x not in('mask_us','read_us')})
  print('worst',R[-1][0],R[-1][2][:200])
