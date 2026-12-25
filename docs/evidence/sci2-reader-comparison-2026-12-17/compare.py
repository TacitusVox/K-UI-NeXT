"""From the reviewed K-UI checkout, after replay.py, run compare.py SCRATCH."""
import csv,json,sys,hashlib,subprocess
from pathlib import Path
R=Path.cwd()
sys.path.insert(0,str(R/'tools'))
import runtime_package as runtime
W=Path(sys.argv[1]).resolve()
def sha(data):return hashlib.sha256(data).hexdigest()
def read(label,fn):return (W/(label+'-evidence')/fn).read_bytes()
def git(*args):return subprocess.check_output(['git',*args],text=True).strip()
def table(name,rows):
 with (W/name).open('w',newline='') as f:
  writer=csv.DictWriter(f,list(rows[0]),lineterminator='\n')
  writer.writeheader()
  writer.writerows(rows)
def inputs(label):
 return {v:k for k,v in (line.split('  ',1) for line in read(label,'inputs.sha256').decode().splitlines())}
a,b=inputs('pre'),inputs('post')
assert a.keys()==b.keys() and len(a)==962
changed=[n for n in a if a[n]!=b[n]]
assert sorted(changed)==['Makefile.dc','src/dreamcast/sci2_gate.h']
print('Changed inputs:',changed)
table('reader-inputs.csv',[dict(path=n,before=a[n],after=b[n]) for n in sorted(a)])
dirs=[W/'pre',W/'post',R]
pins=[{n:v for n,v in json.loads((root/'config/distribution.json').read_text())['files'].items() if n.startswith('apps/')} for root in dirs]
assert pins[0]==pins[1]==pins[2] and len(pins[0])==48
files=[]
for n,v in sorted(pins[0].items()):
 x,y,z=[(root/'resources/distribution'/n).read_bytes() for root in dirs]
 assert x==y==z and sha(x)==v
 files.append(dict(path=n,bytes=len(x),pinned_sha256=v))
table('preserved-apps.csv',files)
print('48 pinned files match on disk and against their original SHA-256s.')
ref='2e732f6e29c8101aec5f0c1b82e27f6965d0043a'
def evidence(n):
 n='docs/evidence/'+n
 p=R/n
 if not p.exists():p=W/'hist'/ref[:10]/n
 data=p.read_bytes()
 assert git('rev-parse',ref+':'+n)==hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()
 return data
native={Path(n).parent.name:v for v,n in (row.split() for row in evidence('ripper-va1-2026-12-15/B-native.sha256').decode().splitlines())}
artifacts={'s5-new':'cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui','cdda':'cdda-bd-round/retail-native-cdda-2169b7ca8619.kui','cart-lease':'cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui'}
names=sorted(p.name for p in (W/'pre-evidence').glob('*.kui'))
assert len(names)==30
rows=[]
for name in names:
 k=Path(name).stem
 x,y=read('pre',name),read('post',name)
 assert x==y
 m=runtime.verify(x)
 report=dict(recipe=k,build=m['build'],crc32=m['crc32'],bytes=len(x),before_sha256=sha(x),after_sha256=sha(y),before_equals_after=True)
 if k in native:
  assert sha(x)==native[k]
  report.update(reference='15 Dec native comparison',reference_sha256=native[k],reference_bytes='',equals_reference=True)
  if k in artifacts:
   data=evidence(artifacts[k])
   assert x==data
   report.update(reference=artifacts[k],reference_bytes=len(data))
 else:
  fn='apps/games/'+name
  data=(R/'resources/distribution'/fn).read_bytes()
  assert runtime.verify(data)['build']==m['build'] and pins[0][fn]==sha(data)
  report.update(reference=fn,reference_sha256=sha(data),reference_bytes=len(data),equals_reference=x==data)
 rows.append(report)
table('reader-replay.csv',rows)
print(len(rows),'byte identical pairs;',sum(r['equals_reference'] for r in rows),'matching references.')
for r in rows:
 if r['recipe'] in ('ce-boot','s5-new'):print(r)
