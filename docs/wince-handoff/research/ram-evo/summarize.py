# SPDX-License-Identifier: GPL-3.0-only
"""Summarize the original image control. Run here on the developer machine only."""
import hashlib,struct,json,csv
from pathlib import Path
def digest(p):
 h=hashlib.sha256()
 with p.open("rb") as f:
  for b in iter(lambda:f.read(1000000),b''): h.update(b)
 return h.hexdigest()
def summarize():
 x=dict(title='4x4 Evo USA',reader='stock CHD, no overlays',host=digest(Path('host')),inputs=digest(Path('input.pad')),
    room='Dreamcast system RAM, WinCE page counters only. not VRAM, sound RAM, or unallocated space within game heaps.',
    caveat='Samples are at specific iterations only. This run does not establish a continuous minimum. Count 120 omitted before page initialization.',
    samples=[],visual={})
 with open('telemetry.csv')as f:tim={int(r['iteration']):r for r in csv.DictReader(f)}
 for p in sorted(Path('.').glob('evo-*.ram')):
  n=int(p.stem.split('-')[1])
  if n not in tim or p.stat().st_size!=0x1000000:continue
  with p.open('rb')as f:
   def w(o): f.seek(o);return struct.unpack('<I',f.read(4))[0]
   kd=w(0x174c8);assert kd==0x8c1b1800;kd&=0xffffff
   if w(kd+0x304)!=4096:
    assert n==120;continue
   assert w(kd+0x334)==0x8c1b1800 and w(kd+0x300)==0x8c1ba6e0
   hdr=w(kd+0x330)&0xffffff
   assert w(hdr+28)==0x8cfd0000
   tick=w(kd+0x88);assert tick==int(tim[n]['ce_msec'])
   free=w(kd+0x310);total=w(kd+0x32c)
   assert total==3602 and 0<free<=total
   x['samples'].append(dict(iteration=n,tick=tick,pages=total,free=free,free_kib=4*free,in_use_kib=4*(total-free)))
   q=p.with_suffix('.ppm')
   if q.exists(): x['visual'][n]=digest(q)
 x['minimum']=min(x['samples'],key=lambda row:row['free'])
 return x
if __name__=='__main__':print(json.dumps(summarize(),indent=2))
