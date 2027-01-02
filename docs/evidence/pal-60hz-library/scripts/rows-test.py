# run.py : builds t.c with the study's rows in place of K-UI's list, gives it every European program and every Japanese and US one, and compares with the programs as they were changed for the emulator runs
import sys,glob,os,shutil,subprocess,zlib,struct;sys.path.insert(0,'/tmp/eu')
import mkcf,mkrows,allchg
T='/root/w/kn';W='/tmp/eu/rows/inc'
shutil.rmtree(W,ignore_errors=True);shutil.copytree(T+'/include',W);shutil.copy('/tmp/eu/rows/game_tv60_catalog.inc',W+'/kui/game_tv60_catalog.inc')
subprocess.run(['cc','-std=c11','-O2','-Wall','-Wextra','-Werror','-I',W,'-o','/tmp/eu/rows/t','/tmp/eu/rows/t.c',T+'/src/core/hash.c',T+'/src/core/data.c'],check=True)
D=[d for d in sorted(glob.glob('/tmp/eu/g/*'))+sorted(glob.glob('/tmp/eu/j/*')) if os.path.isdir(d) and os.path.exists(d+'/IP.BIN') and mkcf.progfile(d)]
out=subprocess.run(['/tmp/eu/rows/t'],input=''.join('%s\t%s/IP.BIN\t%s\n'%(d.split('/')[-2]+'/'+d.split('/')[-1],d,mkcf.progfile(d)) for d in D),capture_output=True,text=True).stdout.splitlines()
print(out[0],'| programs looked at',len(D))
want={}
for n,c,x in allchg.rows():
    d=mkrows.dirof(n);b=bytearray(open(mkcf.progfile(d),'rb').read());k=mkcf.key(d)
    if k in want: continue
    for o,a,e in mkrows.expand(n,x):
        assert struct.unpack_from('<H',b,o)[0]==a,(n,hex(o));struct.pack_into('<H',b,o,e)
    want[k]='%08x'%(zlib.crc32(bytes(b))&0xffffffff)
ok=bad=none=0
for l,d in zip(out[1:],D):
    k=mkcf.key(d);f=l.split()
    if k in want:
        if f[1]=='row' and f[3]=='applied' and f[4]==want[k]: ok+=1
        else: bad+=1;print('DIFFERS',l,want[k])
    elif f[1]=='none': none+=1
    else: bad+=1;print('MATCHED BUT NOT LISTED',l)
print('changed exactly as in the emulator runs',ok,'| left alone as they should be',none,'| wrong',bad)
