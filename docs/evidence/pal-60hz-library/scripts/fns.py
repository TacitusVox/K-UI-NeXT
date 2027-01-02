# fns.py: functions on the call path of the game's picture writes, clustered by masked code
import sys,gzip,glob,re,collections,hashlib,pickle,os;sys.path.insert(0,'/tmp/eu')
from cg import *
def mask(im,a,n=48):
    """hash of n halfwords with addresses masked; stops at the end of the function"""
    o=[];x=a;k=0;lits=set()
    while k<n and im.has(x):
        if (x&~3) in lits: break
        c=im.h(x)
        if c>>12==0xd:
            l=(x&~3)+4+(c&255)*4;lits.add(l)
            if im.has(l):
                v=im.w(l);o.append(c);o.append('P' if 0x0c<=(v>>24&0x1f)<0x0d else v)
            else: o.append(c)
        elif c>>12==0xb: o.append('bsr')
        else: o.append(c)
        if c==0x000b and k>6: o.append(im.h(x+2));break
        x+=2;k+=1
    return hashlib.md5(repr(o).encode()).hexdigest()[:10],k
def chain(p):
    """ordered distinct return-address chains at the picture writes"""
    out=[]
    for l in gzip.open(p,'rt',errors='replace'):
        m=re.match(r'(\d+) REG (SPG_LOAD|SPG_CONTROL|SPG_VBLANK|SPG_WIDTH|VO_CONTROL|VO_STARTX|VO_STARTY|FB_R_SIZE|SCALER_CTL) (\w+)>(\w+) pc=(\w+) pr=(\w+) .*? calls ?(.*)',l)
        if not m or (int(m[5],16)&0x1fffffff)<0x0c00b000: continue
        out.append((int(m[1]),m[2],int(m[3],16),int(m[4],16),[(int(m[5],16)&0x1fffffff)|0x80000000,(int(m[6],16)&0x1fffffff)|0x80000000]+[(int(x.split(':')[0],16)&0x1fffffff)|0x80000000 for x in m[7].split()]))
    return out
if __name__=='__main__':
    db=collections.defaultdict(list)
    for p in sorted(glob.glob('/tmp/eu/r/N/*/t.txt.gz')):
        n=p.split('/')[-2];f='/tmp/eu/g/'+n+'/1ST_READ.BIN'
        if not os.path.exists(f): continue
        g=CG(f);im=g.im;fs={}
        for t,r,a,b,ch in chain(p):
            for i,x in enumerate(ch):
                if im.has(x):
                    s=g.start(x-4 if i else x);fs.setdefault(s,set()).add((r,i))
        for s in fs:
            h_,k=mask(im,s);db[h_].append((n[:30],s,k,len(g.calls.get(s,[])),sorted(fs[s])[:4]))
    pickle.dump(dict(db),open('/tmp/eu/fns.pkl','wb'))
    for h_,v in sorted(db.items(),key=lambda x:-len(x[1]))[:70]: print(h_,len(v),v[0])
