# ram.py OUT : main memory of the newest flycast of run NAME
import sys,re,os,glob
n,out=sys.argv[1:3];l=open('/root/w/emu/runs/%s/log'%n).read();a=int(re.findall(r'RAM\(16 MB\) (0x[0-9a-f]+)',l)[-1],16)
for p in glob.glob('/proc/[0-9]*/environ'):
    try: e=open(p,'rb').read().split(b'\0');c=open(p.replace('environ','cmdline'),'rb').read()
    except Exception: continue
    if b'HOME=/root/w/emu/runs/'+n.encode() in e and b'flycast' in c:
        m=open(p.replace('environ','mem'),'rb');m.seek(a);d=m.read(1<<24);open(out,'wb').write(d);print(len(d));break
