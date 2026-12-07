# C/D study tool (a reading aid): a normalized signature of the code before each call of the
# upper wrapper, per group-D program, grouped. Literal loads keep only their register.
# Its output holds instruction words of the owner's programs: keep it in scratch, never in the repository.
# usage: B2_CORPUS=... python3 -I rootsig.py DIR  (DIR holds why_layout and why_layout.json; writes DIR/rootsig.json)
import sys,json,os,subprocess,struct,importlib.util,collections
d=sys.argv[1]
spec=importlib.util.spec_from_file_location('corpus',os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','cdda-b2-study-2026-12-05','corpus.py'))
cor=importlib.util.module_from_spec(spec); spec.loader.exec_module(cor)
C=cor.load()
wl=json.load(open(d+'/why_layout.json'))
LOAD=0x8c010000
def norm(op,p,at,targets):
    if (op&0xf000)==0xd000:
        slot=((at+4)&~3)+4*(op&255); v=struct.unpack_from('<I',p,slot)[0] if slot+4<=len(p) else None
        tag='U' if v in targets else ''
        return 'L%d%s'%((op>>8)&15,tag)
    if (op&0xf000)==0xe000: return 'I%d=%d'%((op>>8)&15,(op&255) if op&255<128 else (op&255)-256)
    if (op&0xf0ff)==0x400b: return 'J%d'%((op>>8)&15)
    if op==0x0009: return 'nop'
    return '%04x'%op
groups=collections.defaultdict(list)
detail={}
for k,w in sorted(wl.items()):
    if w.get('driver')!=1: continue
    path=C[k]['path']; p=open(path,'rb').read(); n=len(p)
    res=json.loads(subprocess.run([d+'/why_layout',path],capture_output=True,text=True).stdout)
    targets=set()
    for name in ('upper_u','upper_v'):
        t=res[name]
        if t: targets|={t,t|0xa0000000,t&0x1fffffff}
    sites=[]
    for name in ('upper_u','upper_v'):
        t=res[name]
        if not t: continue
        slots=[at for at in range(0,n-3,4) if struct.unpack_from('<I',p,at)[0] in (t,t|0xa0000000,t&0x1fffffff)]
        for slot in slots:
            for at in range(max(0,slot-1024),slot,2):
                op=struct.unpack_from('<H',p,at)[0]
                if (op&0xf000)!=0xd000 or ((at+4)&~3)+4*(op&255)!=slot: continue
                reg=(op>>8)&15
                for j in range(at+2,min(n-1,at+66),2):
                    if struct.unpack_from('<H',p,j)[0]==(0x400b|(reg<<8)):
                        sig=' '.join(norm(struct.unpack_from('<H',p,x)[0],p,x,targets) for x in range(j-16,j+4,2))
                        sites.append((name,'%08x'%(LOAD+j),sig)); break
    detail[k]=dict(family=res['family'],sites=sites,title=w['title'],region=w['region'],tracks=w['tracks'],drv=w['drv'])
    key=tuple(sorted(set((s[0],s[2]) for s in sites)))
    groups[key].append(k)
json.dump(detail,open(d+'/rootsig.json','w'),indent=1)
for key,ks in sorted(groups.items(),key=lambda kv:-len(kv[1])):
    print(len(ks),'programs:',', '.join('%s %s %s'%(detail[k]['title'][:22],detail[k]['region'],detail[k]['tracks']) for k in ks))
    for name,sig in key: print('    ',name,sig)
