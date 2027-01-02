# divs.py [NNN..] : in each program's own code, multiplications and divisions by 60, 50, 30, 25 (and the clock numbers), which show the picture rate the program counts with
import sys,struct,pickle,collections,bisect;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
from concurrent.futures import ProcessPoolExecutor
import numpy as np
B=0x8c010000
T=pickle.load(open('/tmp/eu/fnt.pkl','rb'))
V={60,50,30,25,3600,3000,1800,1500,59,49}
def one(g):
    b=open(progfile('/tmp/eu/g/'+g),'rb').read();n=len(b)//4*2;H=struct.unpack('<%dH'%n,b[:n*2]);HA=np.array(H)
    fn=T[g];st=[a for a,l in fn];lib=[l for a,l in fn];C=collections.defaultdict(list)
    # which call targets divide: functions containing div1 with many steps
    div1=np.nonzero((HA&0xf00f)==0x3004)[0]
    cnt=collections.Counter()
    for i in div1:
        y=bisect.bisect_right(st,B+2*int(i))-1
        if y>=0: cnt[st[y]]+=1
    def near_div(t): 
        y=bisect.bisect_right(st,t)-1
        return y>=0 and cnt[st[y]]>=4 and abs(st[y]-t)<0x80 or any((H[(t-B)//2+j]&0xf00f)==0x3004 for j in range(0,40) if 0<=(t-B)//2+j<n)
    def own(p):
        y=bisect.bisect_right(st,p)-1
        return y<0 or not lib[y]
    k=HA>>12
    for i in np.nonzero((k==0xe)|(k==9)|(k==0xd))[0]:
        i=int(i);h=H[i];r=h>>8&15
        if h>>12==0xe: v=h&255;v=v-256 if v>127 else v
        elif h>>12==9:
            q=i+2+(h&255)
            if q>=n: continue
            v=H[q];v=v-65536 if v>32767 else v
        else:
            q=(i//2+1+(h&255))*2
            if q+1>=n: continue
            v=H[q]|H[q+1]<<16
            if v in(0x88888889,0x51eb851f,0xaaaaaaab,0x91a2b3c5,0x057619f1,0xaec33e1f,0x10624dd3,0x1b4e81b5,0xcccccccd,0x66666667):
                # magic division: find dmuls/dmulu with this register and the shift after it
                for j in range(1,10):
                    if i+j>=n: break
                    w=H[i+j]
                    if (w&0xf00f) in(0x300d,0x3005) and r in(w>>8&15,w>>4&15):
                        sh=0
                        for m in range(1,14):
                            if i+j+m>=n: break
                            x=H[i+j+m]
                            if x>>12==0xe and (x&0x80): s2=256-(x&255)
                            else: s2=0
                            if s2 and s2<12: sh=s2;break
                            if (x&0xff)==0x21: sh+=1
                            if (x&0xff)==0x09 and x>>12==4: sh+=2
                            if (x&0xff)==0x01 and x>>12==4: sh+=1
                        d={(0x88888889,5):60,(0x88888889,4):30,(0x51eb851f,4):50,(0x51eb851f,3):25,(0x91a2b3c5,11):3600,(0x10624dd3,6):1000,(0x057619f1,6):3000,(0x057619f1,5):1500}.get((v,sh))
                        if d and own(B+2*i): C['/%d'%d].append(B+2*i)
                        break
                continue
        if v not in V: continue
        if not own(B+2*i): continue
        for j in range(1,9):
            if i+j>=n: break
            w=H[i+j];hi,lo=w>>12,w&15
            if (w&0xf00f)==7 and r in(w>>8&15,w>>4&15): C['*%d'%v].append(B+2*i);break          # mul.l
            if (w&0xf00f) in(0x200e,0x200f) and r in(w>>8&15,w>>4&15): C['*%d'%v].append(B+2*i);break
            if (w&0xf00f) in(0x3000,0x3002,0x3003,0x3006,0x3007) and r in(w>>8&15,w>>4&15): C['?%d'%v].append(B+2*i);break  # compare
            if (w&0xf0ff)==0x400b or (w>>12==0xb):
                # call: to a divide routine?
                if w>>12==0xb: d=w&0xfff;d=d-4096 if d>2047 else d;t=B+2*(i+j)+4+2*d
                else:
                    t=None;q=w>>8&15
                    for m in range(1,12):
                        x=H[i+j-m]
                        if x>>12==0xd and (x>>8&15)==q:
                            z=((i+j-m)//2+1+(x&255))*2
                            if z+1<n: t=H[z]|H[z+1]<<16
                            break
                if t and B<=t<B+2*n-100 and near_div(t) and r in(0,1,4,5): C['/%d'%v].append(B+2*i)
                break
            if ((w>>8&15)==r and hi in(6,0xe,9,0xd,5)) : break
    return g,C
if __name__=='__main__':
    gs=[g for g in T if not sys.argv[1:] or g[:3] in sys.argv[1:]];res={}
    with ProcessPoolExecutor(4) as ex:
        for g,C in ex.map(one,gs,chunksize=3): res[g]=dict(C)
    if not sys.argv[1:]: pickle.dump(res,open('/tmp/eu/divs.pkl','wb'))
    for g,C in sorted(res.items()):
        q=lambda *a:sum(len(C.get(x,[])) for x in a)
        print('%-34s 60: /%d *%d | 50: /%d *%d | 30: /%d *%d | 25: /%d *%d | ?: 60 %d 50 %d 30 %d 25 %d 3600 %d 3000 %d 1800 %d 1500 %d 59 %d 49 %d'%(g[:34],q('/60'),q('*60'),q('/50'),q('*50'),q('/30'),q('*30'),q('/25'),q('*25'),q('?60'),q('?50'),q('?30'),q('?25'),q('?3600','/3600','*3600'),q('?3000','/3000','*3000'),q('?1800','/1800','*1800'),q('?1500','/1500','*1500'),q('?59'),q('?49')))
