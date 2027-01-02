# run.py : gives K-UI's hand-over code (stage, stageown) every European program and every Japanese and US one, as on a US console with a TV cable, and compares with the programs as they were changed for the emulator runs.
# Then the same with a VGA cable and with a European console: nothing of the 60 Hz list may be written.
import sys,glob,os,subprocess,zlib,struct;sys.path.insert(0,'/tmp/eu')
import mkcf,mkrows,allchg,table
Tn={n:r[2] for r in table.ROWS for n in r[1].split()}
D=[d for d in sorted(glob.glob('/tmp/eu/g/*'))+sorted(glob.glob('/tmp/eu/j/*')) if os.path.isdir(d) and os.path.exists(d+'/IP.BIN') and mkcf.progfile(d)]
inp=''.join('%s\t%s/IP.BIN\t%s\n'%(d.split('/')[-2]+'/'+d.split('/')[-1],d,mkcf.progfile(d)) for d in D)
def run(exe,*a): return [l.split('\t') for l in subprocess.run(['/tmp/eu/stage/'+exe,*a],input=inp,capture_output=True,text=True,check=True).stdout.splitlines()]
want={}
for n,c,x in allchg.rows():
    d=mkrows.dirof(n);k=mkcf.key(d)
    if k in want: continue
    want[k]=[(o,a,e) for o,a,e in mkrows.expand(n,x)]
for exe in ('stage','stageown'):
    R=run(exe,'00110','3');ok=left=refused=bad=0;both=[]
    for r,d in zip(R,D):
        k=mkcf.key(d);st=r[3]
        if k in want:
            if st[0]=='Y': ok+=1
            else: refused+=1;print(exe,'NOT APPLIED',r[0][:60],'bytes taken off the size:',r[2],st,r[5][:120])
            if set(st[1:])-{'-'}: both.append((r[0][:50],st,r[5]))
        elif st[0]=='-': left+=1
        else: bad+=1;print('MATCHED BUT NOT LISTED',r)
    print(exe,'| programs',len(D),'| applied',ok,'| left alone',left,'| not applied',refused,'| wrong',bad)
    for b in both: print('   with another list of K-UI:',b)
for nm,a in (('VGA cable',('00110','0')),('European console',('00211','3')),('cable code 1',('00110','1'))):
    R=run('stageown',*a);print(nm,'| 60 Hz rows written',sum(1 for r in R if r[3][0]!='-'),'| lines on the screen about it',sum('PAL 60 HZ' in r[5] for r in R))
R=run('stageown','00000','2');print('Japanese console, RGB cable | applied',sum(1 for r in R if r[3][0]=='Y'))
