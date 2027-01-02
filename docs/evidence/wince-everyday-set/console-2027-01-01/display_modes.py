#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# SetDisplayMode call sites (vtable offset 84) of Windows CE programs, with the constants given. Private game files, not in the repository.
# usage: display_modes.py FOLDER...   (each holding a game's .EXE files; ../../wince-movie-freezes/kiss/pe.py beside it)
import sys,re,glob,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from pe import Pe
def scan(f):
    try:p=Pe(f)
    except Exception as e: return ['?? %s'%e]
    if not any('DirectDrawCreate' in v for v in p.imp.values()): return None
    t=p.S[0];out=[]
    for x in range(t[1],t[1]+t[4],2):
        if p.L.get(x,'')!='mov\t#84,r0': continue
        W=[(x+2*i,p.L.get(x+2*i,'')) for i in range(-24,16)]
        A=[l for a,l in W if a>=x][:14]
        if not any(re.match(r'mov\.l\t@\(r0,r\d+\),r\d+',l) for l in A) or not any(l.startswith('jsr') for l in A): continue
        j=next(a for a,l in W if a>x and l.startswith('jsr'));r={};hz=fl=None;dim=set()
        for a,l in W:
            if a>j+2: break
            c=p.h(a)
            if c>>12==0xe: v=c&255; r[(c>>8)&15]=v-256 if v>127 else v
            elif c>>12==9: r[(c>>8)&15]=p.h(a+4+(c&255)*2)
            elif c>>12==0xd: r[(c>>8)&15]=p.w((a&~3)+4+(c&255)*4)
            elif l.startswith('shll2\t') : k=int(l.split('r')[1]); r[k]=(r.get(k) or 0)*4
            elif l.startswith('shll8\t') : k=int(l.split('r')[-1]); r[k]=(r.get(k) or 0)*256
            elif (m:=re.match(r'mov\.l\tr(\d+),@\((16|20),r15\)',l)):
                v=r.get(int(m[1]),'r'+m[1]); 
                if m[2]=='16': hz=v
                else: fl=v
            elif (m:=re.match(r'(mov|mov\.l|mov\.w)\t[^,]*(\([^)]*\))?,r(\d+)$',l)): r[int(m[3])]='var'
        if hz is None: continue
        out.append('%x in %x: %sx%sx%s at %s flags %s'%(x,p.fn(x)[0],r.get(5),r.get(6),r.get(7),hz,fl))
    return out
if __name__=='__main__':
    for d in sys.argv[1:]:
        print('==',os.path.basename(d.rstrip('/')))
        for f in sorted(glob.glob(d+'/*.EXE')):
            if 'WINCE_' in f: continue
            s=scan(f)
            if s is not None: print('  ',os.path.basename(f),*(s or ['no site found']),sep='\n      ')
