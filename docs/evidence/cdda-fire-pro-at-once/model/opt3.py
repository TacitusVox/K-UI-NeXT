from multiprocessing import Pool
from hm4 import run,fmt
P=[dict(model='poisson',rate=float(r),single=s,mean_n=m,cmd_us=c,mask_us=15.,read_us=3.) for r,s,m,c in ((650,.5,4.,120.),(500,.3,2.,700.),(650,0.,2.,120.),(650,.5,2.,300.),(650,.3,2.,200.))]
O=[('as delivered',{}),('fast 600',dict(fast=600.)),('fast 1300',dict(fast=1300.)),('fast 600 same<1ms',dict(fast=600.,same=1000.)),('fast 600 same<2ms',dict(fast=600.,same=2000.)),('fast 600 same any',dict(fast=600.,same=9000.)),('fast 1300 same<2',dict(fast=1300.,same=2000.)),('fast 600 pio 800 same<2',dict(fast=600.,same=2000.,pio_us=800.))]
def g(a):
  n,o,k=a; return n,run(seconds=200.,seeds=(1,2),**dict(k,**o))
if __name__=='__main__':
  jobs=[(n,o,k) for n,o in O if o is not None for k in P]
  with Pool(4) as p: R=p.map(g,jobs)
  for n,o in O:
    if o is None: continue
    rs=[r for m,r in R if m==n]
    print('%-22s dry/min %s | rr/s %s cut/s %.0f reb%% %.1f'%(n,' '.join('%6.1f'%r['dry_min'] for r in rs),' '.join('%5.2f'%r['loose_s'] for r in rs),rs[0]['cuts_s'],rs[0]['rebuilt_pct']))
