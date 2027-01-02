# same.py A B ADDR.. : the place in B's program whose surrounding code equals that of A (literals and call targets left out)
import sys,struct;sys.path.insert(0,'/tmp/eu')
import skip6
B=0x8c010000
a,b=sys.argv[1:3]
_,x,HA=skip6.load(a);_,y,HB=skip6.load(b)
def key(h):
    t=h>>12
    if t in(0xd,9): return h&0xff00
    if t in(0xa,0xb): return h&0xf000
    if (h&0xff00)==0xc700: return 0xc700
    return h
KA=[key(h) for h in HA];KB=[key(h) for h in HB]
idx={}
for i in range(len(KB)-5): idx.setdefault(tuple(KB[i:i+6]),[]).append(i)
for s in sys.argv[3:]:
    i=(int(s,16)-B)//2;best=[]
    for back in range(0,24):
        for p in idx.get(tuple(KA[i-back:i-back+6]),[]):
            j=p+back
            n=0
            while n<60 and i+n<len(KA) and j+n<len(KB) and KA[i+n]==KB[j+n]: n+=1
            m=0
            while m<60 and i-m-1>=0 and 0<=j-m-1<len(KB) and KA[i-m-1]==KB[j-m-1]: m+=1
            best.append((n+m,j))
    best=sorted(set(best),reverse=True)[:3]
    print(s,'%04x'%HA[i],'->',' '.join('%x(%04x, %d alike)'%(B+2*j,HB[j],q) for q,j in best))
