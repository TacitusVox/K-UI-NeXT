# movrate2.py OUT.json [-s SECS] [NNN..] : every unchanged program that holds the CRI movie player, run on the US console as sold: the rate the player was started with
import sys,os,glob,json,struct,subprocess,concurrent.futures as cf;sys.path.insert(0,'/tmp/eu')
import mkcf,mvhz,allchg
a=sys.argv[1:];out=a.pop(0);secs='10'
if '-s' in a: i=a.index('-s');secs=a[i+1];del a[i:i+2]
chg={n for n,c,ch in allchg.rows() if c not in('fast','uneven','page','page-read')}
L=[];seen=set();no=[]
for d in sorted(glob.glob('/tmp/eu/g/*')):
    n=os.path.basename(d).split('-')[0]
    if a and n not in a: continue
    if n in chg: continue
    k=mkcf.key(d)
    if k in seen: continue
    seen.add(k)
    (L if [v for p,v in mvhz.find(n) if v] else no).append(n)
print(len(L),'programs with the player',len(no),'without',flush=True)
res=json.load(open(out)) if os.path.exists(out) else {}
res['none']=no
def go(n):
    rp='/dev/shm/ram_mr2_%s'%n
    try:
        r=subprocess.run(['python3','/tmp/eu/try.py','N',n,'mr2','-s',secs],env=dict(os.environ,KUI_RAM=rp),capture_output=True,text=True,timeout=200)
        m=open(rp,'rb').read();hz=[struct.unpack_from('<I',m,v&0xffffff)[0] for p,v in mvhz.find(n) if v];os.remove(rp)
        line=[x for x in r.stdout.splitlines() if x.startswith('N [')]
        return n,hz,line[0] if line else ''
    except Exception as e: return n,None,'error %s'%e
with cf.ThreadPoolExecutor(5) as ex:
    for n,hz,line in ex.map(go,[x for x in L if x not in res]):
        res[n]=hz;print(n,hz,line[20:140],flush=True);json.dump(res,open(out,'w'))
