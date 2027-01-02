# kd.py KIMG va [n] : disassemble the code of a module in the Windows CE image at its run address; literals resolved
import struct,sys,subprocess,re,os
src='/tmp/g/x/re2a/0WINCEOS.BIN'
d=open(src,'rb').read();im=d[0x800:]
def w(a): return struct.unpack_from('<I',im,a-0x8c010000)[0]
MODS={'nk':(0x8c010000,0x1000,0x1dc00,0x8c011000),'coredll':(0x1e50000,0x1000,0x2ce00,0x8c031000),'ddraw':(0x1db0000,0x1000,0xe400,0x8c0b8000),'d3dim':(0x1d90000,0x1000,0x13000,0x8c0c7000),'ddhal':(0x1d50000,0x1000,0x23200,0x8c0da000),'wsegacd':(0x1de0000,0x1000,0x4e00,0x8c0ac000),'maple':(0x1dd0000,0x1000,0x6e00,0x8c0b1000),'gwes':(0x10000,0x1000,0x2ec00,0x8c066000),'wdmlib':(0x1e00000,0x1000,0x2c00,0x8c0a8000),'mapledev':(0x1d20000,0x1000,0xcc00,0x8c101000)}
def mod(va,name=None):
    for n,(b,r,l,p) in MODS.items():
        if n!='gwes' and b+r<=va<b+r+l or name==n: return n,b,r,l,p
def text(n):
    b,r,l,p=MODS[n];f='/tmp/re2sim/%s.dis'%n
    if not os.path.exists(f):
        open('/tmp/re2sim/%s.bin'%n,'wb').write(im[p-0x8c010000:p-0x8c010000+l])
        o=subprocess.run([os.environ.get('OBJDUMP','sh-elf-objdump'),'-D','-b','binary','-m','sh4','-EL','--adjust-vma=0x%x'%(b+r),'/tmp/re2sim/%s.bin'%n],capture_output=True,text=True).stdout
        open(f,'w').write(o)
    L={}
    for x in open(f):
        m=re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+)\t(.*)',x)
        if m: L[int(m[1],16)]=m[3].strip()
    return L
def word(va):
    n,b,r,l,p=mod(va);return w(p+va-b-r)
def half(va):
    n,b,r,l,p=mod(va);return struct.unpack_from('<H',im,p+va-b-r-0x8c010000)[0]
def show(va,cnt):
    n,b,r,l,p=mod(va);L=text(n);x=va;out=[]
    for _ in range(cnt):
        if x not in L: break
        c=half(x);s=L[x].split('!')[0].strip()
        if c>>12==0xd: s+='  ; =%x'%word((x&~3)+4+(c&255)*4)
        if c>>12==0x9: s+='  ; =%x'%half(x+4+(c&255)*2)
        out.append('%x: %s'%(x,s));x+=2
    return n,out
if __name__=='__main__':
    n,o=show(int(sys.argv[1],16),int(sys.argv[2]) if len(sys.argv)>2 else 60)
    print('==',n);print('\n'.join(o))
