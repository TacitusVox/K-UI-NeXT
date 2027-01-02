import sys;sys.path.insert(0,'/tmp/eu')
from summ2 import *
def last(c,g):
    p='/tmp/eu/r/%s/%s/t.txt.gz'%(c,g)
    if not os.path.exists(p): return None
    B=boots(p)
    if not B: return None
    b=B[0];s=[x for x in states(b) if x[1][1]]  # with a picture size
    u=[]
    for t,st in s:
        l=st[0][:2] if st[0][0]!='V' else 'VG'
        if not u or u[-1][1]!=l: u.append((t,l))
    return dict(seq=u,exit=b['exit'],discs=b['disc'],last=b['lastdisc'],boots=len(B),states=s)
if __name__=='__main__':
    for g in sorted(os.listdir('/tmp/eu/g')):
        o=[]
        for c in ('N','P','V','J'):
            r=last(c,g)
            if r is None: continue
            o.append('%s: %s%s'%(c,' '.join('%d@%s'%(t,l) for t,l in r['seq']) or 'none',' EXIT %d'%r['exit'][0] if r['exit'] else ''))
        print(g[:50].ljust(50),' | '.join(o))
