import sys,json,hashlib,re
from pathlib import Path
O=Path(sys.argv[1]); sys.path.insert(0,str(O/'after/tools'))
from runtime_package import flatten_elf,envelope,verify
sha=lambda b:hashlib.sha256(b).hexdigest()
import subprocess
changed=set(subprocess.check_output(['git','diff','--name-only','5f607914','16b7f9e70'],cwd=O/'after',text=True).split())
C=json.load(open(O/'after/config/distribution.json'))['files']
g='apps/games/';d='apps/disc/'
M=[('probes','entry.elf',[g+'probe.kui']),('probes','image_entry.elf',[g+'image-probe.kui']),
('disc','native-disc.kui',[d+'native-disc.kui']),('disc-vmu','native-disc-vmu.kui',[d+'native-disc-vmu.kui']),
('disc-vmu-a1','native-disc-vmu-a1.kui',[d+'native-disc-vmu-a1.kui']),('boot','retail-native-vmu-lite-paced.kui',[g+'retail-boot.kui']),
('dual','retail-native-dual.kui',[g+'retail-native-dual.kui']),('dual-a1','retail-native-dual.kui',[g+'retail-native-dual-a1.kui']),
('physical','retail-physical.kui',[g+'retail-physical.kui']),('zso','entry.elf',[g+'zso-boot.kui']),('lzo','entry.elf',[g+'lzo-boot.kui']),
('mdk2','retail-mdk2-cdda.kui',[g+'cdda-native-mdk2.kui',g+'retail-cdda-mdk2.kui']),
('toy-raw','retail-toy-pilot.kui',[g+'cdda-native-toy-raw.kui',g+'cdda-toy-raw.kui']),
('toy-cooked','retail-toy-pilot.kui',[g+'cdda-native-toy-cooked.kui',g+'cdda-toy-cooked.kui']),
('smash-menu','retail-smash-menu.kui',[g+'retail-smash-menu.kui']),('smash-native','retail-smash-native-menu.kui',[g+'retail-smash-native-menu.kui']),
('smash-vc2','retail-smash-vc2-child.kui',[g+'retail-smash-vc2.kui']),('smash-swirl','retail-smash-swirl-child.kui',[g+'retail-smash-swirl.kui']),
('tools-v4','tools.kui',['tools.kui'])]
rep={}
for p in list((O/'work').glob('vgadisc/*.kui'))+list((O/'work').glob('vgasd/release/*.kui')): rep[p.stem]=p
n=0
for f,k,names in M:
  def blob(t):
    b=(O/'work/keep'/t/f/k).read_bytes()
    if k.endswith('.elf'):
      p,m=flatten_elf(b); return p
    return b
  a,b=blob('before'),blob('after')
  dep=set((O/'work/keep/after'/f/'deps.txt').read_text().split())
  for nm in names:
    n+=1;st=(O/'after/resources/distribution'/nm).read_bytes(); assert sha(st)==C[nm]
    direct='MATCH' if sha(b)==C[nm] or (k.endswith('.elf') and st[64:]==b) else 'no'
    r=rep.get(Path(nm).stem); rr='-' if not r else ('MATCH' if sha(r.read_bytes())==C[nm] else 'no')
    print(nm,len(a),len(b),sha(a)[:16],sha(b)[:16],'SAME' if a==b else 'DIFFER','stored-direct',direct,'stored bytes',len(st),'replay',rr,'changed inputs in .d:',sorted(dep&changed),len(dep))
print(n)
for v in ('9209cc9e1e42','5f607914','16b7f9e70f5b'):
  for p in (O/'work'/('sci4-'+v)).rglob('*.kui'):
    x=p.read_bytes(); st=(O/'after/resources/distribution/apps/games/retail-physical.kui').read_bytes()
    print(v,p.name,sha(x)==sha(st),x[64:]==st[64:],verify(x)['build'])
