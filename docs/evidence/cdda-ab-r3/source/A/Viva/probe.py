# SPDX-License-Identifier: GPL-3.0-only
"""Run from a private scratch directory with program, ip, sectors and disc.gdi."""
import sys,re,hashlib,subprocess as sp
from pathlib import Path
for i in ['program','ip','sectors','disc.gdi']:print(i,hashlib.sha256(Path(i).read_bytes()).hexdigest())
print('lease cable CD-track artificial-wait elapsed result copied')
for lease in (1,0):
 for cable in (3,0):
  for song in (12,0):
   for delay,ticks in [(0,0),(2,15625000),(12,15625001),(-1,0)]:
    proc=sp.run([sys.argv[1],str(lease),str(cable),'1','0','20b4e0',str(song),str(delay),str(ticks)],text=True,capture_output=True,timeout=12)
    assert proc.returncode==0,proc.stderr[-260:]
    log=proc.stderr
    result=int(re.search('transition 8 result=([0-9a-f]+)',log)[1],16)
    if result>=2**31:result-=2**32
    word=re.search('copied=([0-9a-f]+)',log)[1]
    print(lease,cable,song,delay,ticks,result,word,flush=True)
    if song:assert 'transition 7 result=00000003' in log
    assert 'lost=0' in log
    assert result==(-28 if delay<0 else -21 if ticks>15625000 else 0)
    assert word==('5a5a5a5a' if result else '01010101')
