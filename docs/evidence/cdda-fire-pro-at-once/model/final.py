"""The rule as built (TOY_CDDA_AT_ONCE): the search waits up to 896 ticks (1,147 us) for the block, and the stream starts
again in the same heartbeat if at most 808 of its 2,344 ticks are used (1,034 us). Five nearest fits of fp_fit.py."""
from multiprocessing import Pool
from opt3 import P,run
O=[('as delivered',{}),('long search only',dict(fast=1147.)),('long search, same heartbeat',dict(fast=1147.,same=1034.))]
def g(a): return a[0],run(seconds=300.,seeds=(1,2,3),**dict(a[2],**a[1]))
if __name__=='__main__':
  with Pool(4) as p: R=p.map(g,[(n,o,k) for n,o in O for k in P])
  for n,o in O:
    r=[x for m,x in R if m==n]
    print('%-28s gaps a minute %s | blocks read again a second %s'%(n,' '.join('%5.1f'%x['dry_min'] for x in r),' '.join('%5.1f'%x['loose_s'] for x in r)))
