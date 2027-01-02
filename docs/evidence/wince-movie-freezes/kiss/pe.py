# pe.py EXE va [n]  |  pe.py EXE -f va : the function around va : disassembly with literals, strings and imports resolved
import struct,sys,subprocess,re,os,bisect,pickle
class Pe:
    def __init__(s,f):
        s.f=f;b=s.b=open(f,'rb').read();pe=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,pe+6)[0];o=pe+24+struct.unpack_from('<H',b,pe+20)[0]
        s.base=struct.unpack_from('<I',b,pe+52)[0];s.entry=s.base+struct.unpack_from('<I',b,pe+40)[0];s.S=[]
        for i in range(n):
            q=b[o+40*i:o+40*i+40];vs,va,rs,ra=struct.unpack_from('<4I',q,8);s.S.append((q[:8].rstrip(b'\0').decode(),s.base+va,vs,ra,rs))
        d=pe+24+96;s.dirs=[struct.unpack_from('<2I',b,d+8*i) for i in range(16)]
        s.imp={};a=s.dirs[1][0]
        while a:
            q=[s.w(s.base+a+4*i) for i in range(5)]
            if not q[3]: break
            dll=s.s(s.base+q[3]);t=q[0] or q[4];i=0
            while s.w(s.base+t+4*i):
                v=s.w(s.base+t+4*i);s.imp[s.base+q[4]+4*i]=dll.split('.')[0]+':'+(str(v&0xffff) if v>>31 else s.s(s.base+v+2));i+=1
            a+=20
        t=s.S[0];c='/tmp/disc/dis_'+f.strip('/').replace('/','_')+'.pk'
        if os.path.exists(c): s.L=pickle.load(open(c,'rb'))
        else:
            p='/tmp/disc/_t%d.bin'%os.getpid();open(p,'wb').write(b[t[3]:t[3]+t[4]])
            o=subprocess.run(['sh4-linux-gnu-objdump','-D','-b','binary','-m','sh4','-EL','--adjust-vma=0x%x'%t[1],p],capture_output=True,text=True).stdout;os.remove(p)
            s.L={int(m[1],16):m[2].split('!')[0].strip() for m in re.finditer(r'^\s*([0-9a-f]+):\t[0-9a-f ]+\t(.*)$',o,re.M)};pickle.dump(s.L,open(c,'wb'))
        p=[x for x in s.S if x[0]=='.pdata'];s.pd=sorted(struct.unpack_from('<I',b,p[0][3]+8*i)[0] for i in range(p[0][2]//8)) if p else []
        s.pd=[x for x in s.pd if x]
    def off(s,a):
        for n,v,vs,ra,rs in s.S:
            if v<=a<v+rs: return ra+a-v
    def w(s,a):
        o=s.off(a);return struct.unpack_from('<I',s.b,o)[0] if o is not None and o+4<=len(s.b) else None
    def h(s,a):
        o=s.off(a);return struct.unpack_from('<H',s.b,o)[0] if o is not None else 0
    def s(s,a): pass
    def name(s,v):
        if v in s.imp: return '['+s.imp[v]+']'
        o=s.off(v) if v else None
        if o is None: return ''
        x=s.b[o:o+80]
        m=re.match(rb'[\x09\x0a\x0d\x20-\x7e]{3,}\0',x)
        if m: return repr(m.group()[:-1].decode())
        m=re.match(rb'(?:[\x20-\x7e]\0){3,}',x)
        if m: return 'L'+repr(m.group().decode('utf-16le'))
        if s.S[0][1]<=v<s.S[0][1]+s.S[0][2]: return '' if v not in s.pd else 'fn'
        return ''
    def show(s,a,n=60):
        out=[];x=a
        for _ in range(n):
            c=s.h(x);t=s.L.get(x,'?');e=''
            if c>>12==0xd:
                q=(x&~3)+4+(c&255)*4;v=s.w(q);e='  ; =%x %s'%(v or 0,s.name(v))
            if c>>12==0x9: e='  ; =%x'%s.h(x+4+(c&255)*2)
            out.append('%x: %s%s'%(x,t,e));x+=2
        return out
    def fn(s,a):
        i=bisect.bisect_right(s.pd,a)-1;st=s.pd[i];en=s.pd[i+1] if i+1<len(s.pd) else st+0x200
        return st,en
def _s(self,a):
    o=self.off(a);return self.b[o:self.b.index(b'\0',o)].decode('latin1') if o is not None else '?'
Pe.s=_s
if __name__=='__main__':
    p=Pe(sys.argv[1]);r=sys.argv[2:]
    if not r: print('entry %x'%p.entry,len(p.pd),'functions');print('\n'.join('%x %s'%x for x in sorted(p.imp.items())))
    elif r[0]=='-f':
        for a in r[1:]:
            st,en=p.fn(int(a,16));print('== %x..%x'%(st,en));print('\n'.join(p.show(st,min((en-st)//2,600))))
    else: print('\n'.join(p.show(int(r[0],16),int(r[1]) if len(r)>1 else 60)))
