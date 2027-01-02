# bhrun.py : run every by-hand pair in the emulator exactly as typed (two 32-bit words) and compare the picture with the full change's run
import csv,subprocess,sys,struct,glob,concurrent.futures as cf;sys.path.insert(0,'/tmp/eu')
import mkcf
B=0x8c010000
def job(r):
    n=r['entries'].split()[0];b=open(mkcf.progfile(glob.glob('/tmp/eu/g/%s-*'%n)[0]),'rb').read();ch=[]
    for i in '12':
        if not r.get('address '+i): continue
        a=int(r['address '+i],16);v=int(r['value '+i],16);o=struct.unpack_from('<I',b,a-B)[0]
        ch.append('%08x:%08x:%08x'%(a,o,v))
    x=subprocess.run(['python3','/tmp/eu/try.py','N',n,'bh']+ch+['-s','16','-p','9000:3 11000:0 13000:3 15000:0'],capture_output=True,text=True).stdout
    return n,r['title'],[l for l in x.splitlines() if l.startswith('N [')] or x[-200:]
R=[r for r in csv.DictReader(open('/tmp/eu/out/by-hand.tsv'),delimiter='\t') if len(sys.argv)<2 or r['entries'].split()[0] in sys.argv[1:]]
with cf.ThreadPoolExecutor(4) as ex:
    for n,t,l in ex.map(job,R): print(l[0] if isinstance(l,list) else (n,l),flush=True)
