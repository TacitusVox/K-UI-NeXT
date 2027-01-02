# sitef.py GROUPS [START] [COUNT] : the part of sit/all.txt that needs reading, one program per version, with the page or option notes beside it
import sys,re,glob,os;sys.path.insert(0,'/tmp/eu')
from table import ROWS
from mkcf import progfile
import zlib
g=set(sys.argv[1]);ids={}
for r in ROWS:
    if r[0] in g:
        for i in r[1].split(): ids[i]=r[2]
blk={};cur=None
for l in open('/tmp/eu/sit/all.txt'):
    l=l.rstrip()
    if l.startswith('## '): cur=l[3:6];blk[cur]=[l]
    elif cur: blk[cur].append(l)
seen={};out=[]
for i in sorted(ids):
    if i not in blk: continue
    body=tuple(blk[i][1:])
    if body in seen: seen[body][2].append(i);continue
    seen[body]=e=[i,ids[i],[],body];out.append(e)
if len(sys.argv)<3:
    print(len(out),'different lists',sum(len(e[3]) for e in out),'lines')
    for e in out: print(e[0],len(e[3]),e[1],' '.join(e[2]))
else:
    a=int(sys.argv[2]);n=int(sys.argv[3])
    for e in out[a:a+n]:
        print('##',e[0],e[1],'(same: %s)'%' '.join(e[2]) if e[2] else '',blk[e[0]][0].split('low')[-1])
        for l in e[3]: print(l[2:])
