# pat.py ZIP... : where the wait-for-the-screen loop stands in every Windows CE program, exact and loose
exec(open('/tmp/scan/flips.py').read().split("if __name__")[0])
import re
P=struct.pack('<14H',0xe048,0x6492,0x6242,0x022e,0x420b,0xe502,0x2008,0x8bf7,0xe600,0x6482,0x6242,0x522b,0x420b,0xe500)
# loose: mov #2,r5 ; tst r0,r0 ; bf back ; mov #0,r6, then within 12 bytes mov.l @(44,Rm),Rn
L=re.compile(rb'\x02\xe5\x08\x20[\xe0-\xfe]\x8b\x00\xe6(?:..){0,6}?[\x0b\x1b\x2b\x3b\x4b\x5b\x6b\x7b\x8b\x9b\xab\xbb\xcb\xdb\xeb\xfb][\x50-\x5e]',re.S)
n=0;files=set()
for g,z in games(sorted(sys.argv[1:])):
    nl=z.namelist()
    if not any('WINCEOS' in x.upper() for x in nl): continue
    for x in nl:
        if x.endswith('/'): continue
        d=z.read(x)
        h=hashlib.sha1(d).hexdigest()
        if h in files: continue
        files.add(h);n+=1
        e=[m.start() for m in re.finditer(re.escape(P),d)];l=[m.start() for m in L.finditer(d)]
        if e or l: print(g[:44],x,len(d),'exact',[hex(i) for i in e],'loose',[hex(i) for i in l])
print(n,'different files searched')
