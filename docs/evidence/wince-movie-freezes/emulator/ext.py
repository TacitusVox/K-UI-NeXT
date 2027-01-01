# ext.py CHD OUTDIR : copies every EXE and DLL of a disc of ours into OUTDIR (private; for comparing the movie library)
import sys,struct,os
sys.path.insert(0,'/tmp/lab/sfd1/src')
import chd_reader as c
from pathlib import Path
out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
with c.Disc(Path(sys.argv[1])) as d:
    def walk(lba,size,pre):
        b=d.read(lba,size);p=0
        while p<len(b):
            l=b[p]
            if not l: p=(p//2048+1)*2048;continue
            r=b[p:p+l];p+=l;n=r[33:33+r[32]]
            if n in (b'\0',b'\1'): continue
            e=struct.unpack_from('<I',r,2)[0];s=struct.unpack_from('<I',r,10)[0];nm=n.split(b';')[0].decode('latin1')
            if r[25]&2: walk(e,s,pre+nm+'/')
            else:
                print(pre+nm,e,s)
                if nm.upper().endswith(('.EXE','.DLL')): (out/(pre+nm).replace('/','_')).write_bytes(d.read(e,s))
    v=d.read(45016,2048);walk(struct.unpack_from('<I',v,158)[0],struct.unpack_from('<I',v,166)[0],'')
