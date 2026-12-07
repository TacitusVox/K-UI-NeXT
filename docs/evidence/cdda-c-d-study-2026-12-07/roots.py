# C/D study tool (a reading aid): for each group-D program whose driver resolves, list the
# call sites of the upper wrapper(s) the layout proof found, and disassemble
# the 48 bytes before each call. Programs are read in place; nothing is copied.
# Its output is disassembly of the owner's programs: keep it in scratch, never in the repository.
# usage: B2_CORPUS=... python3 -I roots.py DIR [ID-SUBSTRING...]  (DIR holds why_layout and why_layout.json)
import sys,json,os,subprocess,struct,importlib.util
d=sys.argv[1]; only=sys.argv[2:] 
spec=importlib.util.spec_from_file_location('corpus',os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','cdda-b2-study-2026-12-05','corpus.py'))
cor=importlib.util.module_from_spec(spec); spec.loader.exec_module(cor)
C=cor.load()
wl=json.load(open(d+'/why_layout.json'))
LOAD=0x8c010000
def dis(path,lo,hi):
    r=subprocess.run(['sh4-linux-gnu-objdump','-D','-EL','-b','binary','-m','sh4','--adjust-vma=0x8c010000',
        '--start-address=0x%x'%lo,'--stop-address=0x%x'%hi,path],capture_output=True,text=True)
    out=[]
    for line in r.stdout.splitlines():
        line=line.strip()
        if line[:2]=='8c' and ':' in line[:10]:
            parts=line.split('\t')
            out.append(parts[0].rstrip(':')+'  '+' '.join(parts[2:]) if len(parts)>2 else line)
    return out
for k,w in sorted(wl.items()):
    if w.get('driver')!=1 or (only and not any(o in k for o in only)): continue
    path=C[k]['path']; p=open(path,'rb').read(); n=len(p)
    res=json.loads(subprocess.run([d+'/why_layout',path],capture_output=True,text=True).stdout)
    print('=====',k,w['region'],w['tracks'],'family',res['family'],'upper_u %08x upper_v %08x'%(res['upper_u'],res['upper_v']))
    for name in ('upper_u','upper_v'):
        t=res[name]
        if not t: continue
        slots=[at for at in range(0,n-3,4) if struct.unpack_from('<I',p,at)[0] in (t,t|0xa0000000,t&0x1fffffff)]
        for slot in slots:
            # mov.l @(disp,pc),Rn with ((pc+4)&~3)+4*disp == slot
            for at in range(max(0,slot-1024),slot,2):
                op=struct.unpack_from('<H',p,at)[0]
                if (op&0xf000)!=0xd000: continue
                if ((at+4)&~3)+4*(op&255)!=slot: continue
                reg=(op>>8)&15
                # next jsr @reg within 32 instructions
                for j in range(at+2,min(n-1,at+66),2):
                    o2=struct.unpack_from('<H',p,j)[0]
                    if o2==(0x400b|(reg<<8)):
                        print('--',name,'load at %08x jsr at %08x'%(LOAD+at,LOAD+j))
                        for line in dis(path,LOAD+min(at,j-48),LOAD+j+4): print('   ',line)
                        break
