# allchg.py [NNN ...] : run every changed program of chg.txt on the US console and the unchanged one on the European console; picture, drawing height and the movie player's rate
import sys,os,glob,gzip,struct,subprocess,re,concurrent.futures as cf,json;sys.path.insert(0,'/tmp/eu')
import importlib.util
spec=importlib.util.spec_from_file_location('tr','/tmp/eu/tr.py') if os.path.exists('/tmp/eu/tr.py') else None
import summ2, mvhz
PAD='9000:3 11000:0 13000:3 15000:0 17000:3 19000:0 21000:8 23000:3'
def rows():
    for l in open('/tmp/eu/chg.txt'):
        if l.startswith('#') or not l.strip(): continue
        n,c,ch=[x.strip() for x in l.split('|')];yield n,c,ch.split()
def job(a):
    n,cfg,ch,tag=a
    e=dict(os.environ,KUI_RAM='/dev/shm/ram_%s_%s_%s'%(tag,cfg,n))
    r=subprocess.run(['python3','/tmp/eu/try.py',cfg,n,tag]+ch+['-s','25','-p',PAD],env=e,capture_output=True,text=True)
    g=os.path.basename(glob.glob('/tmp/eu/g/%s-*'%n)[0]);o='/tmp/eu/t/%s/%s/%s'%(tag,cfg,g)
    line=[x for x in r.stdout.splitlines() if x.startswith(cfg+' [')]
    hz=None;rp=e['KUI_RAM']
    if os.path.exists(rp):
        m=open(rp,'rb').read()
        hz=[struct.unpack_from('<I',m,v&0xffffff)[0] for p,v in mvhz.find(n) if v]
        os.remove(rp)
    clip={}
    for l in gzip.open(o+'/t.txt.gz','rt',errors='replace'):
        m=re.match(r'(\d+) (FB_Y_CLIP|TA_GLOB_TILE_CLIP|FB_X_CLIP) ([0-9a-f]+) = .*?pc=([0-9a-f]+)',l)
        if m and int(m[4],16)>=0x8c010000: clip.setdefault(m[2],[]).append((int(m[1]),m[3]))
    return n,cfg,(line[0] if line else (r.stdout+r.stderr)[-200:]),clip,hz
if __name__=='__main__':
    import mkcf
    args=sys.argv[1:];cfgs=args.pop(0) if args and args[0] in('N','P','NP','O') else 'NP';out=args.pop(0) if args and args[0].endswith('.json') else '/tmp/eu/allchg.json'
    want=args;jobs=[];seen=set()
    for n,c,ch in rows():
        if want and n not in want: continue
        k=mkcf.key(glob.glob('/tmp/eu/g/%s-*'%n)[0])
        if k in seen and not want: continue
        seen.add(k)
        x=[]
        for t in ch:
            if t.startswith('stub'): x+=[y for y in subprocess.run(['python3','/tmp/eu/skip6.py',t.split('=')[0],n]+t.split('=')[1:],capture_output=True,text=True).stdout.split() if re.fullmatch('[0-9a-f]{8}:[0-9a-f]{4}:[0-9a-f]{4}',y)]
            else: x.append(t)
        jobs+= [(n,g if g!='O' else ('P' if c=='refuse' else 'N'),x if g=='N' else [],{'N':'c1','P':'p1','O':'o1'}[g]) for g in cfgs]
    res={}
    with cf.ThreadPoolExecutor(4) as ex:
        for n,cfg,line,clip,hz in ex.map(job,jobs):
            res.setdefault(n,{})[cfg]=dict(line=line,clip=clip,hz=hz)
            print(line,'| Y',sorted(set(v for t,v in clip.get('FB_Y_CLIP',[])))[:6],'| tiles',sorted(set(v for t,v in clip.get('TA_GLOB_TILE_CLIP',[])))[:6],'| movie rate',hz,flush=True)
    json.dump(res,open(out,'w'))
