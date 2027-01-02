# gate.py [NNN..] : for programs that reach 60 by themselves on a US console, every variable that stands between the game and a 50 Hz picture
# (from the dossier's conditions and from the reading notes), with every place that writes it. A later write can undo what the start set.
import sys,re,os,glob;sys.path.insert(0,'/tmp/eu')
from res import *
from drop import cov,hit
P50={0x3a,0x7a,0x72,0x78,0x32,0x2a,0x1a,0x12,0x22,0x6a,0x62,0x26,0x36,0x14,0xa,0x13,0x52,0x5a,0x24,0x25}
def modes(s):
    o=[]
    for x in s.replace('init:','').split():
        try: o.append(int(x,16)&0xff)
        except ValueError: o.append(None)
    return o
notes={}
for l in open('/tmp/eu/notes.txt'):
    p=l.split(' | ')
    if len(p)<3: continue
    ids=re.findall(r'\b\d{3}\b',p[0])
    for a,b in re.findall(r'(\d{3})-(\d{3})',p[0]): ids+=['%03d'%i for i in range(int(a),int(b)+1)]
    for i in set(ids): notes.setdefault(i,set()).update(re.findall(r'\[(8c[0-9a-f]{6})\]',l))
def run(d,out):
    n=os.path.basename(d);i=n[:3];df='/tmp/eu/d/%s.txt'%n
    V=set(notes.get(i,()))
    t=open(df).read() if os.path.exists(df) else ''
    for l in t.splitlines():
        m=re.search(r'mode (?:\{([^}]*)\}|from)',l)
        if not m: continue
        V|=set(re.findall(r'\[(8c[0-9a-f]{6})\]',l))
    k=key(d)
    if not V or not k or not os.path.exists('/tmp/eu/cf/%s.txt.gz'%k): return
    c=CC(d,k=k);N=cov('N',n);E=cov('P',n);R=Res(c)
    out('## %s'%n[:44])
    for v in sorted(V):
        a=int(v,16);w=c.S.get(a,[])
        f=c.im.has(a) and '%x'%c.im.w(a&~3) or '-'
        h=lambda x:'N' if hit(N,x) else 'P' if hit(E,x) else '-'
        out('  [%s] file %s reads %d writes %d: %s'%(v,f,len(c.L.get(a,[])),len(w),' '.join('%s:%x(%x)=%s'%(h(x[0]),x[0],x[1],sv(x[3])) for x in w[:14])))
if __name__=='__main__':
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        n=os.path.basename(d)
        if len(sys.argv)>1 and n[:3] not in sys.argv[1:]: continue
        try: run(d,print)
        except Exception as e: print('##',n,'failed',repr(e)[:80])
