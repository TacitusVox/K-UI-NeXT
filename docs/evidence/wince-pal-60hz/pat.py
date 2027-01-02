# pat.py : the halfwords of each row, and every place of each in all programs at hand
import sys,glob,struct;sys.path.insert(0,'/root/w/t')
from pe import Pe
P='/root/w/pal/'
R=[('Super Runabout',glob.glob(P+'SUPER_R*/SUPERRA.EXE')[0],0x3dff8,14,0x3e006,2),
('KISS flags',glob.glob(P+'KISS*/*CLIENTDC.EXE')[0],0x759d8,14,0x759e2,1),
('KISS rate',glob.glob(P+'KISS*/*CLIENTDC.EXE')[0],0x759d8,14,0x759ea,1),
('Tetris start',glob.glob(P+'THE_N*/TETRISDC.EXE')[0],0x5a72e,13,0x5a738,2),
('Tetris back',glob.glob(P+'THE_N*/TETRISDC.EXE')[0],0x5b88a,14,0x5b894,2)]
files=sorted(glob.glob('/root/w/pal/*/*')+glob.glob('/root/w/us/*/*'))
D={f:open(f,'rb').read() for f in files if f[-3:] in('EXE','DLL','BIN')}
for n,f,a,c,ch,k in R:
    p=Pe(f);h=[p.h(a+2*i) for i in range(c)];b=struct.pack('<%dH'%c,*h)
    print(n,'first',(ch-a)//2,'changed',k,'{'+','.join('0x%04xu'%x for x in h)+'}')
    print('   ',[(g.split('/')[-2][:22],g.split('/')[-1],d.count(b)) for g,d in D.items() if b in d])
print(len(D))
