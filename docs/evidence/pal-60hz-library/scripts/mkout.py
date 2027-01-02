# mkout.py OUTDIR : writes library.tsv (one line a disc) and changes.txt (one line a program that is changed) from table.py, chg.txt and the sweeps
import sys,os,glob,json,re,zlib,struct,subprocess,pickle,collections;sys.path.insert(0,'/tmp/eu')
import table,mkcf,pict,allchg
out=sys.argv[1];os.makedirs(out,exist_ok=True)
IDX={}
for x in json.load(open('/tmp/eu/index.json')):
    if x.get('archive'): IDX[x['archive'].split('/')[-1][:3]]=x
def sent(n):
    # the 13 sent earlier: take product and version from the disc header
    b=open(glob.glob('/tmp/eu/g/%s-*/IP.BIN'%n)[0],'rb').read()
    return dict(product=b[0x40:0x4a].decode('latin1').strip(),version=b[0x4a:0x50].decode('latin1').strip(),region=b[0x30:0x38].decode('latin1').strip())
def info(n):
    x=IDX.get(n) or sent(n);d=glob.glob('/tmp/eu/g/%s-*'%n)[0];f=mkcf.progfile(d);b=open(f,'rb').read()
    return dict(product=x['product'],version=x['version'],region=x['region'],file=os.path.basename(f),bytes=len(b),crc='%08x'%(zlib.crc32(b)&0xffffffff),dir=d)
MV=re.compile(r'(?i)\.(sfd|sfv|sfa|avi|roq|bik|mpg|m1v)$')
def movies(d):
    try: inv=json.load(open(d+'/startup-info.json')).get('inventory',[])
    except Exception: return None
    return sum(1 for i in inv if MV.search(i['path']))
RATE=json.load(open('/tmp/eu/movrate2.json'));NO=set(RATE.pop('none'))
def key(n): return mkcf.key(glob.glob('/tmp/eu/g/%s-*'%n)[0])
KR={}
for n,v in RATE.items(): KR[key(n)]=v
CH={}
for n,c,ch in allchg.rows(): CH[n]=(c,ch)
KC={key(n):n for n in CH}
def expand(n,ch):
    x=[]
    for t in ch:
        if t.startswith('stub'):
            r=subprocess.run(['python3','/tmp/eu/skip6.py',t.split('=')[0],n]+t.split('=')[1:],capture_output=True,text=True).stdout.split()
            x+=[y for y in r if re.fullmatch('[0-9a-f]{8}:[0-9a-f]{4}:[0-9a-f]{4}',y)]
        else: x.append(t)
    return x
def lines(st):
    if not st: return '-'
    sc=st[2]&0xffff
    if st[0] in('60p263','50p313'): return '%s 240 lines'%st[0]
    sc=0x400 if sc==0x401 else sc
    n=480*1024/sc if sc else 0
    if n and n<400: n*=2
    return '%s %d lines y%d'%(st[0],int(n)&~1,st[3])
HD=['entry','title','product','version','area','program','bytes','crc32','group','change','why the speed is right','TV cable, US console, as sold','TV cable, European console, as sold','movies on the disc','movie rate at 60']
GN=dict(A='starts at 50',R='refuses',F='60, a fifth too fast',U='60, uneven',Q='asks 50 or 60',S='60 by itself',M='60, main program not seen',D='menu or browser')
FX={'n':'picture numbers','r':'picture numbers and routine','c':'picture and clock numbers','k':'K-UI has it or it is built','t':'routine','w':'own 50 set','u':'own 60 set (read only)','p':'answer changed','q':'answer changed (read only)','h':'not in the list: choose 60','m':'movie number','o':'optional picture number','-':'','':''}
L=['\t'.join(HD)];rows=[]
for r in table.ROWS:
    for n in r[1].split():
        i=info(n);pc=pict.out.get(n,{});N=pc.get('N',(None,None));P=pc.get('P',(None,None))
        k=mkcf.key(i['dir']);rate=KR.get(k)
        mv=movies(i['dir'])
        rt='%.2f'%(rate[0]/1000) if rate and r[0] not in 'AR' else ''
        L.append('\t'.join(str(v) for v in [n,r[2],i['product'],i['version'],i['region'],i['file'],i['bytes'],i['crc'],GN[r[0]],'picture numbers in its second program' if n in('288','289') else FX[r[3]],table.WHY[r[4]],'goes back to the console menu' if r[0]=='R' and not N[0] else '60i525 its own refusal page' if n=='253' else lines(N[0]),lines(P[0]),'' if mv is None else mv,rt]))
        rows.append((n,r,i,mv,rate,N[0],P[0]))
open(out+'/library.tsv','w').write('\n'.join(L)+'\n')
pickle.dump(rows,open('/tmp/eu/outrows.pkl','wb'))
# changes
TI={n:r for r in table.ROWS for n in r[1].split()}
S=[];seen={}
for n,(c,ch) in CH.items():
    k=key(n)
    if k in seen: seen[k][1].append(n);continue
    seen[k]=[n,[n]]
order=sorted(seen.values(),key=lambda v:(v[0]))
K2={}
for r in table.ROWS:
    for n in r[1].split(): K2.setdefault(key(n),[]).append(n)
for n,ns in order:
    c,ch=CH[n];i=info(n) if n not in('514','515') else None
    same=K2.get(key(n),[n])
    if n in('514','515'):
        m={'514':'288','515':'289'}[n];j=info(m);f=mkcf.progfile(glob.glob('/tmp/eu/g/%s-*'%n)[0]);b=open(f,'rb').read()
        head='%s | %s | %s %s %s | RELEASE.BIN %d %08x'%(m,TI[m][2],j['product'],j['version'],j['region'],len(b),zlib.crc32(b)&0xffffffff)
    else:
        ids=sorted({'%s %s %s'%(info(x)['product'],info(x)['version'],info(x)['region']) for x in same})
        head='%s | %s | %s | %s %d %s'%(' '.join(same),TI[n][2],' ; '.join(ids),i['file'],i['bytes'],i['crc'])
    x=expand(n,ch);S.append('%s\n    %s: %s'%(head,c,' '.join(x)))
open(out+'/changes.txt','w').write('''# Every change of the European library study, one entry a program.
# entries | title | product, version, area of each disc that carries the program | program, bytes, CRC-32
#     class: ADDRESS:OLD:NEW (halfwords, little-endian; file offset = address - 8C010000). The one-in-six routine is written out.
# classes: num picture numbers (and clock numbers for Code: Veronica); stub picture numbers and the one-in-six routine; refuse for a game
# that turns a US console away; row already in K-UI or built; fast for a game at 60 that runs too fast; uneven Chicken Run (read only);
# page an answer of the 50/60 page (tried); page-read the same, read only; movie the movie player's number.
'''+'\n'.join(S)+'\n')
print(len(rows),'discs',len(S),'programs changed')
