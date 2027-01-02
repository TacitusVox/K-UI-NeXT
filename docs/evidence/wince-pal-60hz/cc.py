# cc.py DIR... : programs that ask for the console's country, with callers
import sys,glob;sys.path.insert(0,'/root/w/t')
from pe import Pe
show=sys.argv[1]=='-v'
for f in sorted(x for d in sys.argv[1+show:] for x in glob.glob(d+'/*.EXE')+glob.glob(d+'/*.DLL')):
    if 'WINCE_' in f or b'FirmwareGetCountryCode' not in open(f,'rb').read(): continue
    try:p=Pe(f)
    except Exception as e: print(f,e);continue
    I=[a for a,v in p.imp.items() if 'FirmwareGetCountryCode' in v];t=p.S[0]
    if not I: print(f,'name only');continue
    T=set(I)
    thunk=[x for x in range(t[1],t[1]+t[4],2) if p.h(x)>>12==13 and p.w((x&~3)+4+(p.h(x)&255)*4) in T]
    print(f,'refs',[hex(x) for x in thunk])
    st=set()
    for x in thunk:
        a=p.fn(x)[0];n=p.fn(x)[1]-a
        C=[y for y in range(t[1],t[1]+t[4],2) if p.h(y)>>12==13 and p.w((y&~3)+4+(p.h(y)&255)*4) in(x,x&~3) or p.h(y)>>12==11 and (lambda d:y+4+d*2)((p.h(y)&0xfff)-(0x1000 if p.h(y)&0x800 else 0)) in (x,)]
        print('   ref',hex(x),'in',hex(a),n,'called from',[hex(c) for c in C])
        if show: 
            print('\n'.join(p.show(x-10,50)))
            for c in C: print('  --');print('\n'.join(p.show(c-8,45)))
