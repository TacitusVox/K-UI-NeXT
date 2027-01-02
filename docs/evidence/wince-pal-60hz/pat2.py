import sys,glob,struct;sys.path.insert(0,'/root/w/t')
from pe import Pe
P='/root/w/pal/';g=lambda x:glob.glob(P+x)[0]
R=[('RT2',g('RAIL*/RT2DC.EXE'),0x47640,14,(0x47642,0x47646)),
('Surf',g('CHAMP*50_V1.002/SURF.EXE'),0x4687a,9,(0x4687e,)),('Surf patch',g('CHAMP*50_V1.002/SURF.EXE'),0x46898,9,(0x4689c,)),
('Surf both',g('CHAMP*50_V1.002/SURF.EXE'),0x4687a,14,(0x4687e,)),('Surf patch long',g('CHAMP*50_V1.002/SURF.EXE'),0x46890,14,(0x4689c,)),
('Urban',g('URB*/FALLENDC.EXE'),0xc351a,14,(0xc3526,))]
D={f:open(f,'rb').read() for f in sorted(glob.glob(P+'*/*')+glob.glob('/root/w/us/*/*')) if f[-3:] in('EXE','DLL','BIN')}
for n,f,a,c,ch in R:
    p=Pe(f);h=[p.h(a+2*i) for i in range(c)];b=struct.pack('<%dH'%c,*h)
    print(n,'first',[(x-a)//2 for x in ch],'{'+','.join('0x%04xu'%x for x in h)+'}');print('   ',[(q.split('/')[-2][:45],q.split('/')[-1],d.count(b)) for q,d in D.items() if b in d])
print(len(D))
