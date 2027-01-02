# sumry.py : the counts that the study states, from library.tsv and table.py
import sys,pickle,collections,re;sys.path.insert(0,'/tmp/eu')
import table
rows=pickle.load(open('/tmp/eu/outrows.pkl','rb'))
C=collections.Counter();D=collections.Counter()
for r in table.ROWS: C[r[0]]+=1
for n,r,i,mv,rate,N,P in rows: D[r[0]]+=1
print('titles',sum(C.values()),dict(C));print('discs',sum(D.values()),dict(D))
F=collections.Counter((r[0],r[3]) for r in table.ROWS);print('fix',sorted(F.items()))
W=collections.Counter((r[0],r[4]) for r in table.ROWS);print('why',sorted(W.items()))
WA=collections.Counter(r[4] for r in table.ROWS);print('why all',WA.most_common())
print('programs that differ',len({i['crc'] for n,r,i,mv,rate,N,P in rows}))
