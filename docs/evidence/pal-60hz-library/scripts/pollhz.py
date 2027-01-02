# pollhz.py NNN.. : controller transfers a second, which is what K-UI's CD music reader counts: as sold in Europe, as sold on a US console, and there with the change on the list
# The address is the place where the game's controller driver starts a transfer, found by K-UI's own search (hooks/hooks.c).
import sys,subprocess,os;sys.path.insert(0,'/tmp/eu')
from concurrent.futures import ProcessPoolExecutor
import mkcf,mkrows,allchg,struct
F,T=10000,18000
chg={}
for n,c,x in allchg.rows(): chg[n]=x
def one(a):
    n,cfg,tag,ch=a;f=mkcf.progfile(mkrows.dirof(n))
    h=[l.split() for l in subprocess.run(['/tmp/eu/hooks/hooks'],input='%s\t%s\n'%(n,f),capture_output=True,text=True).stdout.splitlines()]
    s=sorted({r[2] for r in h if '.submit' in r[1]})
    if not s: return n,tag,None
    p='/dev/shm/poll%s%s'%(n,tag);open(p+'.in','w').write('\n'.join(s))
    e={'KUI_PROF':p+'.in','KUI_PROF_FROM':str(F),'KUI_PROF_TO':str(T),'KUI_PROF_OUT':p+'.out'}
    import importlib.util
    sp=importlib.util.spec_from_file_location('tryrun','/tmp/eu/try.py');m=importlib.util.module_from_spec(sp);sp.loader.exec_module(m)
    m.run(cfg,n,tag,ch,secs=str(T//1000+1),quiet=True,extra=e)
    return n,tag,max([int(l.split()[1]) for l in open(p+'.out')] or [0])/((T-F)/1000) if os.path.exists(p+'.out') else None
J=[]
for n in sys.argv[1:]:
    b=open(mkcf.progfile(mkrows.dirof(n)),'rb').read()
    ch=['%x:%04x:%04x'%(0x8c010000+o,a,w) for o,a,w in mkrows.expand(n,chg[n])] if n in chg else []
    J+=[(n,'P','pe',[]),(n,'N','pu',[])]+([(n,'N','pc',ch)] if ch else [])
R={}
with ProcessPoolExecutor(4) as ex:
    for n,t,v in ex.map(one,J): R[n,t]=v
for n in sys.argv[1:]: print(n,os.path.basename(mkrows.dirof(n))[:40],'| Europe as sold',R[n,'pe'],'| US console as sold',R[n,'pu'],'| with the change',R.get((n,'pc')))
