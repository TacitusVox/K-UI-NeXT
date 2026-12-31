# SPDX-License-Identifier: GPL-3.0-only
import csv,json,sys,struct
from pathlib import Path
data=Path(sys.argv[1])
def collect():
    with (data/'telemetry.csv').open() as f:
        for d in csv.DictReader(f):
            if str(d.get('psize'))!='4096' or not d.get('avail'):continue
            row={k:int(v,16 if k=='kd' else 10) for k,v in d.items()}
            if row['pages'] and 0 < row['avail'] <= row['pages']:
                yield row
rows=list(collect());assert rows
def summary(a,b):
    subset=[r for r in rows if a<=r['iteration']<=b]
    if not subset:return
    low=min(subset,key=lambda r:r['avail'])
    end=subset[-1]
    return dict(first=subset[0]['iteration'],last=end['iteration'],ce_ms=end['ce_msec']-subset[0]['ce_msec'],free_min_pages=low['avail'],free_min_step=low['iteration'],free_max_pages=max(r['avail'] for r in subset),free_end_pages=end['avail'],free_min_KiB=low['avail']*4,nonzero_sample_pairs=sum(r['nonzero_pairs']for r in subset))
verified=[]
for f in sorted(data.glob('out-*.ram')):
    n=int(f.stem.split('-')[1])
    row=next((r for r in rows if r['iteration']==n),None)
    if not row or f.stat().st_size!=16777216: continue
    with f.open('rb') as fp:
        fp.seek(0x174c8);offset=struct.unpack('<I',fp.read(4))[0]-0x8c000000
        assert offset==row['kd'];fp.seek(offset)
        m=fp.read(0x330)
        for k,d in [('ce_msec',0x88),('psize',0x304),('avail',0x310),('pages',0x32c)]:
            assert struct.unpack_from('<I',m,d)[0]==row[k]
        verified.append(n)
print(json.dumps(dict(kdata=hex(rows[-1]['kd']+0x8c000000),page_size=rows[-1]['psize'],pages=rows[-1]['pages'],ram_matches=verified,stages={name:summary(x,y) for name,x,y in [('startup',150,1079),('intro',1080,1260),('menus',1261,2199),('m1_cutscene',2200,2459),('m1_loading',2460,3239),('m1_play',3300,3840),('timeout_return',3841,4519),('retry',4520,100000)]}),indent=2))
