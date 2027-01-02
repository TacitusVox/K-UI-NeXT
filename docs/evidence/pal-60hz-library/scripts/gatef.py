# gatef.py GROUPS : the part of gate/all.txt that needs reading
import sys,re;sys.path.insert(0,'/tmp/eu')
from table import ROWS
g=set(sys.argv[1]);ids={}
for r in ROWS:
    if r[0] in g:
        for i in r[1].split(): ids[i]=r[2]
cur=None;buf=[];out=[]
for l in open('/tmp/eu/gate/all.txt'):
    l=l.rstrip()
    if l.startswith('##'):
        cur=l[3:6];out.append([cur,ids.get(cur),[]]);continue
    m=re.match(r'\s+\[(\w+)\] file (\S+) reads (\d+) writes (\d+): ?(.*)',l)
    if not m or cur not in ids: continue
    a,f,rd,wr,w=m.groups()
    ws=re.findall(r'(\S):(\w+)\((\w+)\)=(.*?)(?= \S:\w+\(|$)',w)
    vals={x[3] for x in ws}
    if not ws: continue
    if all(v.startswith('ret(') for v in vals) and len(ws)==1: continue
    out[-1][2].append('  [%s]=%s r%s w%s: %s'%(a,f,rd,wr,' '.join('%s%s(%s)=%s'%x for x in ws)))
n=0
for c,t,b in out:
    if t and b: print('##',c,t);print('\n'.join(b));n+=1
print(n,'programs',sum(len(b) for c,t,b in out if t),'variables')
