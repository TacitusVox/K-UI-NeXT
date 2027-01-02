# hookchk.py : does a row of the 60 Hz list touch a place in the program that K-UI's own readers change before the game starts?
# K-UI checks every old halfword of a row at the last moment, and leaves the whole row out if one differs.
# hooks/hooks.c finds the places with K-UI's own search; its tables for single games are read from include/kui/*.inc of the tree.
import sys,glob,re,subprocess,collections;sys.path.insert(0,'/tmp/eu')
import mkcf,mkrows,allchg
T='/root/w/kn'
R={}
for n,c,x in allchg.rows():
    k=mkcf.key(mkrows.dirof(n))
    if k not in R: R[k]=(n,c,[(0x8c010000+o,a,b) for o,a,b in mkrows.expand(n,x)])
inp=''.join('%s\t%s\n'%(k,mkcf.progfile(mkrows.dirof(v[0]))) for k,v in R.items())
out=subprocess.run(['/tmp/eu/hooks/hooks'],input=inp,capture_output=True,text=True).stdout.splitlines()
H=collections.defaultdict(list);rec=set();size={}
for l in out:
    k,kind,a,b=l.split()
    if kind=='RECORD': rec.add(k);continue
    if kind=='size': size[k]=int(a,16);continue
    if kind.startswith('heap.area'): continue
    A=(int(a,16)&0x1fffffff)|0x8c000000
    H[k].append((kind,A,int(b)))
    if kind.endswith('heap.initializer'): H[k].append(('memory code that K-UI checks while the game runs',A,0x270))
near=int(sys.argv[1]) if len(sys.argv)>1 else 0
bad=0;none=[]
for k,(n,c,x) in R.items():
    if not H[k]: none.append(n)
    for kind,a,b in H[k]:
        for p,o,w in x:
            if p+2>a-near and p<a+b+near:
                bad+=1;print('NEAR' if near else 'TOUCHES',n,c,'row %08x %04x:%04x'%(p,o,w),kind,'%08x..%08x'%(a,a+b))
    for p,o,w in x:
        if p>=size[k]: print('beyond the program extent',n,'%08x'%p,'%08x'%size[k])
print('programs',len(R),'| with a full record',len(rec),'| with no place found at all',len(none),none,'| places',sum(len(v) for v in H.values()),'| touching',bad)
