import sys,glob,os,subprocess,collections;sys.path.insert(0,'/tmp/eu')
import mkcf
D=[d for d in sorted(glob.glob('/tmp/eu/g/*'))+sorted(glob.glob('/tmp/eu/j/*')) if os.path.isdir(d) and os.path.exists(d+'/IP.BIN') and mkcf.progfile(d)]
inp=''.join('%s\t%s/IP.BIN\t%s\n'%(d.split('/')[-2]+'/'+d.split('/')[-1],d,mkcf.progfile(d)) for d in D)
R=[l.split('\t') for l in subprocess.run(['/tmp/eu/stage/stage','00110','0'],input=inp,capture_output=True,text=True,check=True).stdout.splitlines()]
print(collections.Counter(r[6] for r in R))
for r in R:
    if r[6]=='vga-NOT-APPLIED' : print(r[0],'size less',r[2],r[3],r[5])
print('programs whose size gets smaller:',[(r[0][:60],r[2]) for r in R if r[2]!='0'])
