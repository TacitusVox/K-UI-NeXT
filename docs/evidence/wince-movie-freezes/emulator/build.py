# build.py OUTDIR SRCDIR name=file ... [patch=off:hex ...]  : Resident Evil 2's disc from its inventory (names, places, sizes),
# its own programs, and stand-in movies. Cooked sectors, sparse files. Private.
import sys,json,struct,os
out,src=sys.argv[1:3];os.makedirs(out,exist_ok=True)
sub={};patch=[];movies={};alias={}
for a in sys.argv[3:]:
    k,v=a.split('=',1)
    if k=='patch': o,h=v.split(':');patch.append((int(o,0),bytes.fromhex(h)))
    elif k=='alias': n,o=v.upper().split(':');alias[n]=o   # file n of the directory is file o's place and size
    else: sub[k.upper()]=v
j=json.load(open(src+'/startup-info.json'));inv=[dict(e) for e in j['inventory']]
for e in inv: e['path']=e['path'].strip('/')
at={e['path'].upper():(e['lba'],e['bytes']) for e in inv}
for e in inv:
    if e['path'].upper() in alias: e['lba'],e['bytes']=at[alias[e['path'].upper()]];sub[e['path'].upper()]=sub[alias[e['path'].upper()]]
tr={t['number']:t for t in j['tracks']}
f={n:open('%s/track%02d.iso'%(out,n),'wb+') for n in (3,6)}
for n,h in f.items(): h.truncate((tr[n]['end_lba']-tr[n]['start_lba'])*2048)
def put(lba,data):
    for n,h in f.items():
        t=tr[n]
        if t['start_lba']<=lba<t['end_lba']:
            assert lba*2048+len(data)<=t['end_lba']*2048,(lba,len(data))
            h.seek((lba-t['start_lba'])*2048);h.write(data);return
    raise SystemExit('outside %d'%lba)
def b2(v): return struct.pack('<H',v)+struct.pack('>H',v)
def b4(v): return struct.pack('<I',v)+struct.pack('>I',v)
def rec(name,lba,size,d):
    n=name if isinstance(name,bytes) else name.encode()
    l=33+len(n);l+=l&1
    r=bytes([l,0])+b4(lba)+b4(size)+bytes([99,12,1,0,0,0,36])+bytes([2 if d else 0,0,0])+b2(1)+bytes([len(n)])+n
    return r+b'\0'*(l-len(r))
dirs={'':(45020,2048)}
for e in inv:
    if e['flags']&2: dirs[e['path']]=(e['lba'],e['bytes'])
for p,(lba,size) in dirs.items():
    parent=dirs[p.rsplit('/',1)[0] if '/' in p else '']
    body=[rec(b'\0',lba,size,1),rec(b'\1',parent[0],parent[1],1)]
    kids=[e for e in inv if (e['path'].rsplit('/',1)[0] if '/' in e['path'] else '')==p]
    kids.sort(key=lambda e:e['path'].upper())
    for e in kids:
        n=e['path'].rsplit('/',1)[-1];d=e['flags']&2;b=e['bytes']
        if e['path'].upper() in sub and not d: b=min(b,os.path.getsize(sub[e['path'].upper()]))
        body.append(rec(n if d else n+';1',e['lba'],b,d))
    o=b''
    for r in body:
        if len(o)%2048+len(r)>2048: o+=b'\0'*(2048-len(o)%2048)
        o+=r
    assert len(o)<=size,(p,len(o),size)
    put(lba,o+b'\0'*(size-len(o)))
pvd=bytearray(2048);pvd[0:7]=b'\1CD001\1';pvd[8:40]=b' '*32;pvd[40:72]=b'RE2'.ljust(32)
total=tr[6]['end_lba'];pvd[80:88]=b4(total);pvd[120:124]=b2(1);pvd[124:128]=b2(1);pvd[128:132]=b2(2048)
order=sorted(dirs,key=lambda p:(p.count('/')+(p!=''),p));num={p:i+1 for i,p in enumerate(order)}
pl=b'';pm=b''
for p in order:
    n=p.rsplit('/',1)[-1].encode() or b'\0';par=num[p.rsplit('/',1)[0] if '/' in p else '']
    pad=b'\0'*(len(n)&1)
    pl+=bytes([len(n),0])+struct.pack('<IH',dirs[p][0],par)+n+pad;pm+=bytes([len(n),0])+struct.pack('>IH',dirs[p][0],par)+n+pad
pvd[132:140]=b4(len(pl));pvd[140:144]=struct.pack('<I',45018);pvd[148:152]=struct.pack('>I',45019)
pvd[156:190]=rec(b'\0',45020,2048,1)[:34];pvd[190:813]=b' '*623;pvd[881]=1
put(45016,bytes(pvd));put(45017,b'\xffCD001\1'.ljust(2048,b'\0'));put(45018,pl);put(45019,pm)
put(45000,open(src+'/IP.BIN','rb').read())
have={'0WINCEOS.BIN':'0WINCEOS.BIN','BIO2DC.EXE':'BIO2DC.EXE','MMTIMER.DLL':'MMTIMER.DLL','COMMON/SOUND/MANATEE.DRV':'COMMON/MANATEE.DRV','COMMON/MANATEE.DRV':'COMMON/MANATEE.DRV'}
for e in inv:
    p=e['path'];s=None
    if p.upper() in sub: s=open(sub[p.upper()],'rb').read()[:e['bytes']]
    elif p in have or p.upper().endswith('MANATEE.DRV'):
        s=open(src+'/'+have.get(p,'COMMON/MANATEE.DRV'),'rb').read();assert len(s)==e['bytes'],(p,len(s),e['bytes'])
        if p=='BIO2DC.EXE':
            s=bytearray(s)
            for o,h in patch: print('patch',hex(o),s[o:o+len(h)].hex(),'->',h.hex());s[o:o+len(h)]=h
    if s is not None: put(e['lba'],bytes(s));print(p,e['lba'],len(s))
for h in f.values(): h.close()
# small low-density part, and audio tracks (sparse)
for n,ext in ((1,'bin'),(2,'raw'),(4,'raw'),(5,'raw')):
    t=tr[n];h=open('%s/track%02d.%s'%(out,n,ext),'wb');h.truncate((t['end_lba']-t['start_lba'])*(2048 if n==1 else 2352));h.close()
os.replace(out+'/track01.bin',out+'/track01.iso')
open(out+'/disc.gdi','w').write('6\n'+''.join('%d %d %d %d track%02d.%s 0\n'%(n,tr[n]['start_lba'],4 if x=='iso' else 0,2048 if x=='iso' else 2352,n,x) for n,x in ((1,'iso'),(2,'raw'),(3,'iso'),(4,'raw'),(5,'raw'),(6,'iso'))))
