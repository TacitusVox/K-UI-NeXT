# slotchk.py : every change that has been made, checked against the processor's rules the emulator does not enforce
# (no branch, no PC-relative load or mova, no trapa / ldc sr in the slot of a delayed branch; word alignment of stubs)
import sys,re,glob,os,struct,subprocess;sys.path.insert(0,'/tmp/eu')
import skip6
B=0x8c010000
def delayed(h):
    t=h>>12
    if t in(0xa,0xb): return True
    if (h&0xff00) in(0x8d00,0x8f00): return True
    if (h&0xf0ff) in(0x400b,0x402b,0x0003,0x0023): return True
    return h in(0x000b,0x002b)
def badslot(h):
    t=h>>12
    if delayed(h): return 'a delayed branch'
    if (h&0xff00) in(0x8900,0x8b00): return 'a branch'
    if (h&0xff00)==0xc300: return 'trapa'
    if t in(0xd,9): return 'a PC-relative load'
    if (h&0xff00)==0xc700: return 'mova'
    if (h&0xf0ff) in(0x400e,0x4007): return 'ldc sr'
    return None
def check(n,ch,base=B):
    d,b,H=skip6.load(n);H=list(H);C=[]
    for c in ch:
        m=re.match(r'([0-9a-f]{8}):([0-9a-f]{4}):([0-9a-f]{4})$',c)
        if not m: continue
        a,o,w=[int(x,16) for x in m.groups()];i=(a-B)//2
        if not 0<=i<len(H): print(n,c,'outside the boot program');continue
        if H[i]!=o: print(n,c,'file has %04x'%H[i])
        H[i]=w;C.append(i)
    bad=[]
    for i in C:
        if i+1<len(H) and delayed(H[i]):
            q=badslot(H[i+1])
            if q: bad.append('%x %04x: slot %04x is %s'%(B+2*i,H[i],H[i+1],q))
        if i>0 and delayed(H[i-1]):
            q=badslot(H[i])
            if q: bad.append('%x %04x sits in the slot of %04x and is %s'%(B+2*i,H[i],H[i-1],q))
    return C,bad
if __name__=='__main__':
    tot=0
    for l in open(sys.argv[1] if len(sys.argv)>1 else '/tmp/eu/chg.txt'):
        p=[x.strip() for x in l.split('|')]
        if len(p)<3: continue
        n=p[0].split()[0];ch=p[2].split()
        if not n[0].isdigit(): continue
        x=[]
        for t in ch:
            if t.startswith('stub'):
                r=subprocess.run(['python3','/tmp/eu/skip6.py',t.split('=')[0],n]+t.split('=')[1:],capture_output=True,text=True).stdout.split()
                q=[y for y in r if re.fullmatch('[0-9a-f]{8}:[0-9a-f]{4}:[0-9a-f]{4}',y)]
                if not q: print(n,'no routine made')
                x+=q
            else: x.append(t)
        ch=x
        try: C,bad=check(n,ch)
        except Exception as e: print(n,'error',e);continue
        tot+=len(C)
        if bad: print(n,p[1],'\n    '+'\n    '.join(bad))
    print('halfwords checked',tot)
