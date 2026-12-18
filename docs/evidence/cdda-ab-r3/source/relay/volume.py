# SPDX-License-Identifier: GPL-3.0-only
import sys
import zipfile,io,json,struct
from pathlib import Path as P
def both(x,n=4):return x.to_bytes(n,'little')+x.to_bytes(n,'big')
def directory(L,N,B,name):
 sz=33+len(name)+(not len(name)%2)
 d=bytearray(sz)
 d[0]=sz;d[2:10]=both(L);d[10:18]=both(N);d[18:25]=bytes([100,1,1,0,0,0,0]);d[25]=B;d[28:32]=both(1,2);d[32]=len(name);d[33:33+len(name)]=name
 return d
with zipfile.ZipFile(sys.argv[1]) as f:
  g,=[s for s in f.namelist() if s.startswith('games/1370-')]
  k=g.split('/')[1].split('-')[0];z=zipfile.ZipFile(io.BytesIO(f.read(g)));info=json.loads(z.read('startup-info.json'))
  dirs={j['path']:(j['lba'],j['bytes']) for j in info['inventory'] if j['flags']&2}
  dirs['']=(45020,(min(v[0] for v in dirs.values())-45020 if dirs else 4)*2048)
  blocks={}
  def put(lba,b):
   for j in range(0,len(b),2048):
    assert lba+j//2048 not in blocks
    blocks[lba+j//2048]=b[j:j+2048].ljust(2048,b'\0')
  put(45000,z.read('IP.BIN'))
  pvd=bytearray(2048);pvd[:7]=b'\x01CD001\1';pvd[8:40]=b'SEGA SEGAKATANA'.ljust(32,b' ');pvd[40:72]=info['title'].encode().ljust(32,b' ');pvd[80:88]=both(549150);pvd[120:124]=both(1,2);pvd[124:128]=both(1,2);pvd[128:132]=both(2048,2);pvd[156:190]=directory(*dirs[''],2,b'\0');pvd[881]=1
  put(45016,pvd);put(45017,b'\xffCD001\1')
  for path,meta in dirs.items():
   d=directory(*meta,2,b'\0')+directory(*dirs[path.rpartition('/')[0]],2,b'\1')
   for row in info['inventory']:
    parent,_,name=row['path'].rpartition('/')
    if parent!=path:continue
    entry=directory(row['lba'],row['bytes'],row['flags'],name.encode()+(b'' if row['flags']&2 else b';1'))
    if (len(d)%2048+len(entry)>2048):d=d.ljust((len(d)+2047)//2048*2048,b'\0')
    d+=entry
   assert len(d)<=meta[1],(k,path,len(d),meta[1]);put(meta[0],d.ljust(meta[1],b'\0'))
  for row in info['inventory']:
   if row['path'] in z.namelist():put(row['lba'],z.read(row['path']))
  print(k,len(blocks),len(dirs),dirs[''])
  with open('sectors','xb') as out:
   for lba,data in sorted(blocks.items()):
    out.write(struct.pack('<I',lba)+data)
