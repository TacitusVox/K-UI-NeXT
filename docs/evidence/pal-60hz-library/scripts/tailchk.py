# tailchk.py : programs of the list whose size in memory differs from the file K-UI identified (zero tail), or that K-UI starts shortened or in another program's place
import sys,glob,re,subprocess,os;sys.path.insert(0,'/tmp/eu')
import mkcf,mkrows,allchg,table
T='/root/w/kn'
seen={}
for n,c,x in allchg.rows(): seen.setdefault(mkcf.key(mkrows.dirof(n)),(n,c))
inp=''.join('%s\t%s\n'%(v[0],mkcf.progfile(mkrows.dirof(v[0]))) for k,v in seen.items())
out=subprocess.run(['/tmp/eu/hooks/hooks'],input=inp,capture_output=True,text=True).stdout.splitlines()
Tn={n:r[2] for r in table.ROWS for n in r[1].split()}
size={};ext={}
for l in out:
    n,kind,a,b=l.split()
    f=os.path.getsize(mkcf.progfile(mkrows.dirof(n)))
    if kind=='size':
        e=int(a,16)-0x8c010000
        if e!=f: print('extent shorter',n,Tn.get(n,'')[:40],'file',f,'extent',e,'cut',f-e)
    if kind=='filesize' and int(b)!=f: print('RECORD NAMES LESS',n,Tn.get(n,'')[:40],'file',f,'record',b,'cut',f-int(b))
src=open(T+'/src/core/native_direct_start.c').read()+open(T+'/src/core/native_short_start.c').read()+open(T+'/src/core/vmu_native_program.c').read()
for k,(n,c) in seen.items():
    i=mkrows.ident(n)
    if '"%s"'%i[0] in src: print('named in direct/short start',n,i,Tn.get(n,''))
    if re.search(r'\b%du?\b'%i[3],src): print('size named in direct/short/tail table',n,i,Tn.get(n,''))
