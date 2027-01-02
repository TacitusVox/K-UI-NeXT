# cmp6.py NNN FROM TO MODECHANGES.. : calls a second per function on a European console as sold, on a US console with the 60 Hz picture alone, and with one blank in six left out
import sys,os,glob,re,subprocess;sys.path.insert(0,'/tmp/eu')
from cmp2 import *
import tr as T, skip6
n,f,t=sys.argv[1:4];mode=sys.argv[4:];V=None
if '-h' in mode: i=mode.index('-h');V=int(mode[i+1],16);del mode[i:i+2]
p=P(find(n));open('/dev/shm/pf%s.txt'%n,'w').write('\n'.join('%x'%x for x in p.fs))
def run(cfg,tag,ch):
    o='/dev/shm/pf%s.%s'%(n,tag)
    T.run(cfg,n,tag,ch,secs=str(int(t)//1000+1),quiet=True,extra={'KUI_PROF':'/dev/shm/pf%s.txt'%n,'KUI_PROF_FROM':f,'KUI_PROF_TO':t,'KUI_PROF_OUT':o})
    d=(int(t)-int(f))/1000
    return {int(l.split()[0],16):int(l.split()[1])/d for l in open(o)}
st=skip6.txt((skip6.stubh(n,V) if V else skip6.stub(n))[0]).split()
A=run('P','eu',[]);Bb=run('N','us60',mode);C=run('N','us60s',mode+st)
def near(D,a): return D.get(a,0)
S=[x for x in A if 15<=A[x]<=110]
import statistics
g=collections.Counter(round(A[x]) for x in S)
print('functions called at each rate as sold (top):',g.most_common(4))
for k,_ in g.most_common(3):
    X=[x for x in S if round(A[x])==k]
    print('  %3d a second as sold (%d functions): 60 Hz picture alone %.1f, with one blank in six left out %.1f'%(k,len(X),statistics.median(near(Bb,x) for x in X),statistics.median(near(C,x) for x in X)))
odd=[x for x in S if A[x]>20 and abs(near(C,x)-A[x])>0.06*A[x]]
print('  functions whose rate still differs by more than 6%%: %d of %d'%(len(odd),len(S)),' '.join('%x:%.0f/%.0f'%(x,A[x],near(C,x)) for x in odd[:8]))
