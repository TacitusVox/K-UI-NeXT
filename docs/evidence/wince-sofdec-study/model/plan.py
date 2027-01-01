# SPDX-License-Identifier: GPL-3.0-only
"""plan.py SURF.chd KIT VARIANT [offset:hex ...]   write local.bin (program edits over the disc's sectors) in the current directory.
VARIANT: stock, intro, s2, s3, s4; '-offset' as an extra leaves one of the variant's edits out."""
import ast,sys,struct,zlib,hashlib,json
from pathlib import Path
path,kit,variant=sys.argv[1:4]; kit=Path(kit)
sys.path.insert(0,str(kit/'qvu1'))
from chd_reader import Disc
from scan_quartz import inventory
t=(kit/'live/apply.py').read_text()
cond=next(n for n in ast.parse(t).body if isinstance(n,ast.If))
s4=dict(ast.literal_eval(cond.body[0].value)); s3=dict(ast.literal_eval(cond.orelse[0].value))
counter={0x84184,0x8421e,0x84d90,0x85842,0x85866}; stereo={0x9e2a8,0x9e36e}
s2={k:v for k,v in s3.items() if k not in counter|stereo}
intro={k:v for k,v in s3.items() if k in (0x83968,0x93172,0x961ba)}
plan=dict({'stock':{},'intro':intro,'s2':s2,'s3':s3,'s4':s4}[variant])
for a in sys.argv[4:]:
    if a[0]=='-': del plan[int(a[1:],0)]; continue
    o,h=a.split(':'); plan[int(o,0)]=h
with Disc(Path(path)) as disc:
    files={};inventory(disc.read,files);l,n=files['/SURF.EXE'];b=disc.read(l,n)
assert (l,n)==(483398,786944) and hashlib.sha256(b).hexdigest().startswith('763d1734ad15a798')
x=bytearray(b)
for o,h in plan.items(): x[o:o+len(h)//2]=bytes.fromhex(h)
p=Path('local.bin');old=p.read_bytes();assert len(old)==2060
p.write_bytes(b''.join(struct.pack('<III2048s',l+150+i//2048,zlib.crc32(b[i:i+2048]),zlib.crc32(x[i:i+2048]),bytes(x[i:i+2048])) for i in range(0,n,2048) if b[i:i+2048]!=x[i:i+2048])+old)
Path('plan.json').write_text(json.dumps({'variant':variant,'edits':{hex(k):v for k,v in plan.items()},'exe_sha256':hashlib.sha256(x).hexdigest()},indent=1))
print(variant,hashlib.sha256(x).hexdigest()[:16])
