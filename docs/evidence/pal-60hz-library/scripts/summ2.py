# per run: boots split at the console bootstrap's own picture writes; for each boot the game's picture states in time order, and the exit
import gzip,glob,os,re,sys,json
R=re.compile(r'REG (\w+) (\w+)>(\w+) pc=(\w+) pr=(\w+) (.*)')
def boots(p):
    B=[];cur=None
    for l in gzip.open(p,'rt',errors='replace'):
        t,_,r=l.partition(' ')
        if not t.isdigit(): continue
        t=int(t)
        m=R.match(r)
        if m:
            pc=int(m[4],16)&0x1fffffff
            sys_=0x0c008000<=pc<0x0c00b000
            if sys_ and m[1]=='VO_CONTROL' and m[3]=='00ff0008' or cur is None:
                cur=dict(t0=t,ev=[],game=[],disc=0,exit=None,cable=[],misc=[],lastdisc=0);B.append(cur)
            cur['ev'].append((t,m[1],int(m[3],16),pc,int(m[5],16),sys_,m[6]))
        elif cur is None: continue
        elif r.startswith('DISC'): cur['disc']+=1;cur['lastdisc']=t
        elif r.startswith('SYSCALL_MISC 1 '): cur['exit']=(t,re.search(r'pr=(\w+)',r)[1])
        elif r.startswith('END'): cur['end']=t
    return B
def lab(v):
    L,C=v.get('SPG_LOAD',0x20c0359),v.get('SPG_CONTROL',0x150)
    lines=(L>>16&0x3ff)+1
    k={0x40:'60',0x80:'50',0:'VGA'}.get(C&0xc0,'?')
    return f"{k}{'i' if C&0x10 else 'p'}{lines}"
def states(b):
    v={};out=[]
    last=None
    for t,n,x,pc,pr,s,rest in b['ev']:
        v[n]=x
        if s: continue
        st=(lab(v),v.get('FB_R_SIZE',0),v.get('SCALER_CTL',0)&0x7ffff,v.get('VO_STARTY',0)&0x3ff,v.get('SPG_VBLANK',0))
        if last is None or t-last[0]>40: out.append([t,st])
        else: out[-1][1]=st
        last=(t,)
    return out
if __name__=='__main__':
    for c in sys.argv[1:] or ['N']:
        for p in sorted(glob.glob('/tmp/eu/r/%s/*/t.txt.gz'%c)):
            g=p.split('/')[-2];B=boots(p)
            b=B[0];s=states(b);u=[]
            for t,st in s:
                if not u or u[-1][1]!=st: u.append([t,st])
            print(c,g[:44].ljust(44),'boots',len(B),'exit %s@%s'%(b['exit'][0],b['exit'][1]) if b['exit'] else '-','discs',b['disc'],'last',b['lastdisc'],' '.join('%d:%s/%x/%x/y%x'%(t,x[0],x[1],x[2],x[3]) for t,x in u[:1]+u[-3:] if u))
