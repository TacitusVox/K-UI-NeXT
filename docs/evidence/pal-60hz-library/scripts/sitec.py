# sitec.py GROUPS START COUNT : the calls of alive.py that something can reach, with the planned changes of each program beside them, one entry per different list
import sys,re;sys.path.insert(0,'/tmp/eu')
from table import ROWS
g=set(sys.argv[1]);ids={}
for r in ROWS:
    if r[0] in g:
        for i in r[1].split(): ids[i]=r[0]+' '+r[2]
chg={}
for l in open('/tmp/eu/chg.txt'):
    p=[x.strip() for x in l.split('|')]
    if len(p)>=3 and re.match(r'\d{3}',p[0]): chg[p[0][:3]]=p[1]+' '+p[2]
blk={};cur=None
for l in open('/tmp/eu/alv/all.txt'):
    l=l.rstrip()
    if l.startswith('## '): cur=l[3:6];blk[cur]=[l]
    elif cur: blk[cur].append(l)
seen={};out=[]
for i in sorted(ids):
    if i not in blk: continue
    body=tuple(x for x in blk[i][1:] if not x.startswith('dead') and not re.search(r'P:\w+\(\w+\) -> \w+  arg4$',x) and 'other ways' not in x)
    if (body,chg.get(i)) in seen: seen[(body,chg.get(i))][2].append(i);continue
    seen[(body,chg.get(i))]=e=[i,ids[i],[],body,blk[i][0]];out.append(e)
a=int(sys.argv[2]) if len(sys.argv)>2 else 0;n=int(sys.argv[3]) if len(sys.argv)>3 else 999
print(len(out),'lists')
for e in out[a:a+n]:
    print('##',e[0],e[1],'(same: %s)'%' '.join(e[2]) if e[2] else '','| CHANGES:',(chg.get(e[0]) or '-')[:230],'|',e[4].split('  sets')[-1])
    if len(sys.argv)>3:
        for l in e[3]: print('  ',l)
