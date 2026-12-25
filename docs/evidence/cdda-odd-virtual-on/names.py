"""abs.py ID LO HI: words with a RAM address in the range"""
import sys,os
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vo import *
p=P(sys.argv[1]);lo,hi=[int(x,16)&0x1fffffff for x in sys.argv[2:4]]
from collections import defaultdict
d=defaultdict(list)
for a in range(B,p.E-3,4):
    v=p.l(a)
    if v>>29 in(4,5) and lo<=(v&0x1fffffff)<hi:
        u=[x for x in range(max(B,(a-1024)&~1),a,2) if p.w(x)>>12==0xD and load(p.w(x),x)[1]==a]
        d[v].append((a,len(u)))
for v in sorted(d,key=lambda v:v&0x1fffffff):
    x=d[v];code=[a for a,u in x if u];data=[a for a,u in x if not u]
    print('%08X code %d %s data %d %s'%(v,len(code),' '.join('%08X'%a for a in code[:4]),len(data),' '.join('%08X'%a for a in data[:6])))
