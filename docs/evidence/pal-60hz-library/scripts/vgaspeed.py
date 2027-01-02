# vgaspeed.py NNN FROM TO [-h V] : a European game on a VGA cable with K-UI's own VGA list entry: calls a second as sold (European TV), on VGA now, on VGA with the one-in-six routine as well
import sys,collections,statistics;sys.path.insert(0,'/tmp/eu')
from cmp2 import *
import tr as T, skip6, vgalist
a=sys.argv[1:];V=None
if '-h' in a: i=a.index('-h');V=int(a[i+1],16);del a[i:i+2]
n,f,t=a[:3];m=vgalist.edits(n)
p=P(find(n));open('/dev/shm/pv%s.txt'%n,'w').write('\n'.join('%x'%x for x in p.fs))
def run(cfg,tag,ch):
    o='/dev/shm/pv%s.%s'%(n,tag)
    T.run(cfg,n,tag,ch,secs=str(int(t)//1000+1),quiet=True,extra={'KUI_PROF':'/dev/shm/pv%s.txt'%n,'KUI_PROF_FROM':f,'KUI_PROF_TO':t,'KUI_PROF_OUT':o})
    d=(int(t)-int(f))/1000
    return {int(l.split()[0],16):int(l.split()[1])/d for l in open(o)}
st=skip6.txt((skip6.stubh(n,V) if V else skip6.stub(n))[0]).split()
A=run('P','eu',[]);X=run('V','vga',m);Y=run('V','vga6',m+st)
S=[x for x in A if 15<=A[x]<=110];g=collections.Counter(round(A[x]) for x in S)
print(n,'routine halfwords',len(st),'functions',len(S))
for k,_ in g.most_common(3):
    Q=[x for x in S if round(A[x])==k]
    print('  %3d a second as sold (%d functions): on VGA with K-UI\'s list %.1f, with the routine as well %.1f'%(k,len(Q),statistics.median(X.get(x,0) for x in Q),statistics.median(Y.get(x,0) for x in Q)))
