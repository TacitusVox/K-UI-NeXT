import sys,re
# usage: dr.py BIN DIS LO HI  -- compact listing with string annotation
d=open(sys.argv[1],'rb').read(); B=0x8c010000
lo,hi=int(sys.argv[3],16),int(sys.argv[4],16)
def s(v):
    o=v-B
    if not (0<=o<len(d)): return None
    e=d.find(b'\0',o,o+64)
    if e<=o+1: return None
    t=d[o:e]
    return t.decode() if all(32<=c<127 for c in t) else None
for line in open(sys.argv[2]):
    m=re.match(r'([0-9a-f]{8}):\t(?:[0-9a-f]{2} ){2}\s*\t(.*)',line)
    if not m: continue
    a=int(m.group(1),16)
    if a<lo: continue
    if a>=hi: break
    ins=m.group(2).strip()
    if ins=='nop' : continue
    mm=re.search(r'! ([0-9a-f]{8})$',ins)
    if mm:
        t=s(int(mm.group(1),16))
        if t: ins+='  "'+t+'"'
    print(m.group(1)[2:]+': '+re.sub(r'\s+',' ',ins))
