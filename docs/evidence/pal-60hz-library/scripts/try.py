# try.py CONFIG NNN TAG [ADDR:OLD:NEW ...] [-s SECS] [-p PAD]  : run a game's own program with changed halfwords (old/new hex, 4 or 8 digits, little-endian values)
import sys,os,glob,subprocess,struct,shutil;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
import summ2
def run(cfg,n,tag,ch,secs='25',pad=None,quiet=False,extra=None):
    d=glob.glob('/tmp/eu/g/%s-*'%n)[0];f=progfile(d);g=os.path.basename(d);b=open(f,'rb').read()
    arg=[]
    meta=os.path.basename(f)
    for c in ch:
        a,o,w=c.split(':');a=int(a,16)-0x8c010000;k=len(o)//2
        cur=int.from_bytes(b[a:a+k],'little')
        if cur!=int(o,16): raise SystemExit('%s: at %x the program has %0*x, not %s'%(g,a+0x8c010000,len(o),cur,o))
        arg.append('%s@%x:%s'%(meta,a,int(w,16).to_bytes(k,'little').hex()))
    root='/tmp/eu/t/%s'%tag;o='%s/%s/%s'%(root,cfg,g);os.makedirs(o,exist_ok=True);dd='/dev/shm/t_%d_%s'%(os.getpid(),n);os.makedirs(dd,exist_ok=True)
    r=subprocess.run(['python3','-I','/root/w/emu/mkdisc.py',d,dd]+arg,capture_output=True,text=True)
    if r.returncode: print(r.stdout[-300:],r.stderr[-500:]);shutil.rmtree(dd);return
    if not quiet:
        for l in r.stdout.splitlines():
            if '->' in l: print('  ',l)
    R,B,C={'N':(1,0,3),'P':(2,1,3),'V':(1,0,0),'J':(0,0,3),'W':(2,1,0)}[cfg]
    e=dict(os.environ,KUI_TRACE=o+'/t.txt',KUI_COV=dd+'/cov.bin',KUI_REGION=str(R),KUI_BROADCAST=str(B),KUI_CABLE=str(C),KUI_PAD=pad if pad is not None else '9000:3 11000:8 13000:3 15000:8 17000:3 19000:8 21000:8 23000:3')
    e.update(extra or {})
    subprocess.run(['timeout','100','/root/w/fc/host',dd+'/disc.gdi',str(secs),'80'],env=e,cwd=dd,stderr=open(o+'/err.txt','w'),stdout=subprocess.DEVNULL)
    if os.path.exists(dd+'/cov.bin'): subprocess.run('gzip -1c %s/cov.bin > %s/cov.gz'%(dd,o),shell=True)
    subprocess.run(['gzip','-f',o+'/t.txt']);shutil.rmtree(dd)
    p=o+'/t.txt.gz';Bt=summ2.boots(p)
    if not Bt: print(g,tag,cfg,'no picture at all');return
    u=[]
    for t,st in summ2.states(Bt[0]):
        if not u or u[-1][1]!=st: u.append([t,st])
    b0=Bt[0]
    print('%s [%s] %s %s%s discs %d last %d'%(cfg,tag,g[:40],' '.join('%d:%s/%x/%x/y%x'%(t,x[0],x[1],x[2],x[3]) for t,x in u),' EXIT %s@%s'%b0['exit'] if b0['exit'] else '',b0['disc'],b0['lastdisc']))
if __name__=='__main__':
    a=sys.argv[1:];secs='25';pad=None
    if '-s' in a: i=a.index('-s');secs=a[i+1];del a[i:i+2]
    if '-p' in a: i=a.index('-p');pad=a[i+1];del a[i:i+2]
    run(a[0],a[1],a[2],a[3:],secs,pad)
