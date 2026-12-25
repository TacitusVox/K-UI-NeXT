#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""stack_moves.py ID... : every halfword of each program that, if it is code, gives R15 a value that is not a push, a
pop or a frame restore from R14: MOV.L @(disp,PC),R15 with a RAM literal, MOV Rm,R15 (m not 14), MOV.L @Rm,R15 and
@(disp,Rm),R15, LDC/ADD Rm,R15. Read in place (python3 -I). Prints addresses, the register and, for a literal load, the
value. Data can look like any of these: each hit is read by hand before it counts."""
import os,struct,sys,importlib.util
H=os.path.dirname(os.path.abspath(__file__));B=0x8C010000
s=importlib.util.spec_from_file_location('corpus',os.path.join(H,'..','cdda-b2-study-2026-12-05','corpus.py'))
corpus=importlib.util.module_from_spec(s);s.loader.exec_module(corpus)
c=corpus.load();by={i.split('-')[0]:c[i] for i in c}
for n in sys.argv[1:]:
    b=open(by[n]['path'],'rb').read();lit=[];mv={};ind=[];add=[]
    for o in range(0,len(b)-1,2):
        op=b[o]|b[o+1]<<8;a=B+o
        if op&0xFF00==0xDF00:
            q=((a+4)&~3)+4*(op&255)
            if q+4<=B+len(b):
                v=struct.unpack_from('<I',b,q-B)[0]
                if 0x0C000000<=v&0x1FFFFFFF<=0x0D000000 and v>>29 in (0,4,5): lit.append('%08X=%08X'%(a,v))
        elif op&0xFF0F==0x6F03 and (op>>4)&15!=14: mv.setdefault((op>>4)&15,[]).append('%08X'%a)
        elif op&0xFF0F==0x6F02 or op&0xFF00==0x5F00: ind.append('%08X'%a)
        elif op&0xFF0F==0x3F0C: add.append('%08X'%a)
    print('%s: literal loads into R15 with a RAM value: %s'%(n,' '.join(lit) or 'none'))
    print('  MOV Rm,R15, m not 14: '+('; '.join('R%d %d (%s%s)'%(k,len(v),' '.join(v[:8]),' ...' if len(v)>8 else '') for k,v in sorted(mv.items())) or 'none'))
    print('  indirect loads into R15: %d (%s)  ADD Rm,R15: %d'%(len(ind),' '.join(ind[:6]),len(add)))
