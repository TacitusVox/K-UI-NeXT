# mkdisc.py SRC OUT [FILE@off:hex ...] : a sparse cooked GDI from a startup folder (own programs, other files read as zeros)
import sys,json,struct,os,glob
src,out=sys.argv[1:3];os.makedirs(out,exist_ok=True);patch={}
for a in sys.argv[3:]:
    n,r=a.split('@');o,h=r.split(':');patch.setdefault(n.upper(),[]).append((int(o,16),bytes.fromhex(h)))
j=json.load(open(src+'/startup-info.json'));tr={t['number']:t for t in j['tracks']}
inv={e['path'].strip('/'):e for e in j['inventory']}
# files that the inventory cut off but the collection holds
for f in j['files']:
    p=f.get('path') or f.get('disc_path')
    if p and p.strip('/') not in inv and f.get('lba'): inv[p.strip('/')]={'path':p.strip('/'),'lba':f['lba'],'bytes':f.get('bytes') or f.get('size'),'flags':0}
data=[n for n,t in tr.items() if t['control']&4 and n>1]
f={n:open('%s/track%02d.iso'%(out,n),'wb+') for n in data}
for n,h in f.items(): h.truncate((tr[n]['end_lba']-tr[n]['start_lba'])*2048)
def put(lba,d):
    for n,h in f.items():
        t=tr[n]
        if t['start_lba']<=lba<t['end_lba']: h.seek((lba-t['start_lba'])*2048);h.write(d);return
    raise SystemExit('outside %d'%lba)
b2=lambda v:struct.pack('<H',v)+struct.pack('>H',v)
b4=lambda v:struct.pack('<I',v)+struct.pack('>I',v)
def rec(n,lba,size,d):
    n=n if isinstance(n,bytes) else n.encode();l=33+len(n);l+=l&1
    r=bytes([l,0])+b4(lba)+b4(size)+bytes([99,12,1,0,0,0,36])+bytes([2 if d else 0,0,0])+b2(1)+bytes([len(n)])+n
    return r+b'\0'*(l-len(r))
dirs={'':None}
for p,e in inv.items():
    if e['flags']&2: dirs[p]=(e['lba'],e['bytes'])
par=lambda p:p.rsplit('/',1)[0] if '/' in p else ''
kids={d:[] for d in dirs}
for p,e in inv.items():
    if par(p) in kids: kids[par(p)].append((p,e))
    else: print('no folder for',p)
free=45040
def pack(d):
    l=dirs[d] or (45020,20*2048);pp=dirs.get(par(d)) or dirs[''] or (45020,20*2048)
    o=b''
    for r in [rec(b'\0',*l,1),rec(b'\1',*pp,1)]+[rec(p.rsplit('/',1)[-1]+('' if e['flags']&2 else ';1'),e['lba'],e['bytes'],e['flags']&2) for p,e in sorted(kids[d],key=lambda x:x[0].upper())]:
        if len(o)%2048+len(r)>2048:o+=b'\0'*(2048-len(o)%2048)
        o+=r
    return o
n=(len(pack(''))+2047)//2048;dirs['']=(45020,n*2048)
low=min(e['lba'] for e in inv.values());print('root sectors',n,'lowest file',low)
for d in dirs:
    o=pack(d);assert len(o)<=dirs[d][1],(d,len(o),dirs[d]);put(dirs[d][0],o.ljust(dirs[d][1],b'\0'))
v=bytearray(2048);v[0:7]=b'\1CD001\1';v[8:40]=b' '*32;v[40:72]=b'TEST'.ljust(32);v[80:88]=b4(549150);v[120:124]=b2(1);v[124:128]=b2(1);v[128:132]=b2(2048)
order=sorted(dirs,key=lambda p:(p.count('/')+(p!=''),p));num={p:i+1 for i,p in enumerate(order)};pl=pm=b''
for p in order:
    m=p.rsplit('/',1)[-1].encode() or b'\0';q=num[par(p)];z=b'\0'*(len(m)&1)
    pl+=bytes([len(m),0])+struct.pack('<IH',dirs[p][0],q)+m+z;pm+=bytes([len(m),0])+struct.pack('>IH',dirs[p][0],q)+m+z
v[132:140]=b4(len(pl));v[140:144]=struct.pack('<I',45018);v[148:152]=struct.pack('>I',45019);v[156:190]=rec(b'\0',*dirs[''],1)[:34];v[190:813]=b' '*623;v[881]=1
pl=pl[:2048];pm=pm[:2048]
ip=bytearray(open(src+'/IP.BIN','rb').read());ip[0x30:0x38]=b'JUE     ';ip[0x40:0x4a]=b'T0000TEST ';ip[0x60:0x70]=os.environ['BOOTNAME'].encode().ljust(16) if os.environ.get('BOOTNAME') else ip[0x60:0x70];ip[0x3d:0x3e]=(b'%X'%(int(chr(ip[0x3d]),16)|1)) if os.environ.get('KUI_VGAFLAG') else ip[0x3d:0x3e];put(45016,bytes(v));put(45017,b'\xffCD001\1'.ljust(2048,b'\0'));put(45018,pl);put(45019,pm)
k=0
for p,e in inv.items():
    s=src+'/'+p.replace('/','_')
    if not e['flags']&2 and os.path.exists(s):
        b=bytearray(open(s,'rb').read());assert len(b)==e['bytes'],p
        for o,h in patch.pop(p.upper(),[]): print(p,hex(o),b[o:o+len(h)].hex(),'->',h.hex());b[o:o+len(h)]=h
        put(e['lba'],bytes(b));k+=1
assert not patch,patch
put(45000,bytes(ip))
print(k,'files real of',len(inv))
L=[]
for i,t in sorted(tr.items()):
    a=t['control']&4;x='track%02d.%s'%(i,'iso' if a else 'raw');s=2048 if a else 2352
    if i not in f: h=open(out+'/'+x,'wb');h.truncate((t['end_lba']-t['start_lba'])*s);h.close()
    L.append('%d %d %d %d %s 0'%(i,t['start_lba'],4 if a else 0,s,x))
pass
open(out+'/disc.gdi','w').write('%d\n'%len(L)+'\n'.join(L)+'\n')
