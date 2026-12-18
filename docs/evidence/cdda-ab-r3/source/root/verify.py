# SPDX-License-Identifier: GPL-3.0-only
"""python3 -B verify.py SOURCE KITS ZIP_JSON FORMATTER_AND_TEST_DIRECTORY [A_R2_ZIP]"""
from pathlib import Path as P
import sys,os,json,struct,hashlib,subprocess as sp,zipfile,tempfile
source,kits,index,out=map(lambda x:P(x).resolve(),sys.argv[1:5])
sys.path.insert(0,str(source/'tools'))
import runtime_package as rp
def sha(d):return hashlib.sha256(d).hexdigest()
os.environ['ASAN_OPTIONS']='detect_leaks=0'
def bundle(gui):
    marker=b'KUIMB01\0'+struct.pack('<II',1,96)
    assert gui.count(marker)==1
    off=gui.index(marker)
    count,stride,size=struct.unpack_from('<III',gui,off+16)
    assert 1<=count<=64 and stride==128 and 96+count*stride < size <= len(gui)-off
    table=gui[off+96:off+96+count*stride]
    assert sha(table)==gui[off+64:off+96].hex()
    return str(off-64),str(size)
assert __debug__
meta=json.loads(index.read_text())
paths=meta['paths']
f=kits/meta['file']
assert f.stat().st_size==meta['size'] and sha(f.read_bytes())==meta['sha256']
boot='KUI/boot.kui'; reg='KUI/apps/games/retail-native-cdda'
names=[boot,'KUI/runtime.kui']+[reg+'-'+k+'.kui' for k in ('a3','b3','exp3')]
print(f.name,meta['sha256'])
with tempfile.TemporaryDirectory() as td:
    root=P(td)
    with zipfile.ZipFile(f) as z:
        assert not z.testzip()
        assert sorted(n for n in z.namelist() if n.lower().startswith('kui/'))==sorted(names)
        gui=z.read(boot)
        assert gui==z.read(names[1])
        off,size=bundle(gui)
        for n in names:
            d=z.read(n); v=rp.verify(d)
            assert sha(d)==paths[n]['sha256'] and all(paths[n][key]==v[key] for key in v)
            z.extract(n,root)
        assert z.read('Desktop/SD-SHA256SUMS.txt').decode()==''.join(paths[n]['sha256']+'  '+n+'\n' for n in names)
        inv=json.loads(z.read('Desktop/Inventory.json'))
        assert inv['root_copy']==paths and len(inv['retained_distribution_reference'])==136
        assert sha(z.read('Desktop/Optional/STREAM.TXT'))==inv['optional_blank_only_if_absent']['sha256']
    for mix in range(1+int(len(sys.argv)>5)):
        print('With previous readers',bool(mix))
        extra=[]
        if mix:
            extra=[reg+'.kui',reg+'-exp.kui']
            with zipfile.ZipFile(sys.argv[5]) as old:
                for n in extra:old.extract(n,root)
        for n in names[2:]:
            primary='0:/'+n
            rest=['0:/'+m for m in names[2:]+extra if m!=n]
            for kind in ('fat32','exfat'):
                for mode in ('auto','normal'):
                    args=[out/'test',out/(kind+'.img'),mode,paths[boot]['build'],paths[boot]['crc32'].upper(),paths[n]['build'],paths[n]['crc32'].upper(),off,size,primary,*rest]
                    line=sp.check_output(args,text=True,cwd=root)
                    assert line.endswith('writes=0 PASS\n')
                    print(kind,line.strip(),flush=True)
