#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild WinCE modules in a private checkout, using the original launch label.

From a K-UI checkout with KOS sourced, run this file with a new output
directory outside the checkout. The results are for comparison only.
"""
import csv
import hashlib
import json
import os
from pathlib import Path
import subprocess as sp
import sys

if not __debug__:
    raise SystemExit("Enable assertions for the comparison")
if len(sys.argv) != 3 or sys.argv[2] not in ("current", "label"):
    raise SystemExit("Usage: version_replay.py NEW_DIRECTORY {current,label}")

root=Path.cwd().resolve()
out=Path(sys.argv[1]).resolve()
assert not out.is_relative_to(root)
mode=sys.argv[2]
assert not out.exists()
src=out/'source'
src.mkdir(parents=True)
sys.path.insert(0,str(root/'tools'))
import stage_distribution as stage
import rebuild_distribution_wince as ce
import runtime_package as runtime

def git(*args, cwd=root):
    return sp.check_output(['git',*args],cwd=cwd,text=True).strip()

def sha(data):
    return hashlib.sha256(data).hexdigest()

ref=git('rev-parse','HEAD')
pins=json.loads((root/'config/distribution.json').read_text())
inputs=stage.reader_input_paths(root)
assert stage.reader_digest(root)==pins['reader_inputs_sha256']
print('source',ref,'fingerprint',stage.reader_digest(root),flush=True)
# Use only committed inputs. Isolate generated objects and metadata.
git('init','-q',cwd=src)
common=Path(git('rev-parse','--path-format=absolute','--git-common-dir'))
(src/'.git/objects/info/alternates').write_text(str(common/'objects')+'\n')
git('update-ref','HEAD',ref,cwd=src)
git('read-tree',ref,cwd=src)
files=git('ls-tree','-r','--name-only',ref).splitlines()
needed=set(inputs)|set(ce.GROUP_RECORDS.values())
needed.update(n for n in files if n.startswith(('tools/','config/','Makefile','src/','include/','third_party/','firmware/','tests/')) and (root/n).is_file())
sp.run(['git','checkout-index','--stdin'],input=''.join(n+'\n' for n in sorted(needed)),text=True,cwd=src,check=True)
(src/'.deps').symlink_to((root/'.deps').resolve(),target_is_directory=True)
assert all((root/p).read_bytes()==(src/p).read_bytes() for p in inputs)
header=src/'include/kui/version.h'
release=b'#define KUI_VERSION "2.0.0"'
current=b'#define KUI_VERSION "3.0.0-rc.1"'
original=header.read_bytes()
assert original.count(current)==1
# This is the sole difference in the two temporary input sets.
if mode=='label':
    header.write_bytes(original.replace(current,release))
    assert header.read_bytes().replace(release,current)==original
env={k:v for k,v in os.environ.items() if not k.startswith(('KUI_','TOY_','ARMADA_','GIT_')) and k not in ('BUILD_ID','MAKEFLAGS','MFLAGS','GNUMAKEFLAGS','MAKEOVERRIDES','SD_PROFILE')}
env['PYTHONDONTWRITEBYTECODE']='1'
roles=ce.recipes(src)
assert len(roles) == 24
assert {n.rsplit('/', 1)[-1] for n in pins['files'] if n.startswith('apps/games/ce-') and
        (n.startswith('apps/games/ce-cdda-') or n.endswith(('/ce-boot.kui', '/ce-armada-all-on.kui')))} == set(roles)
rows=[]
for name in sorted(roles,key=lambda n:(n!='ce-boot.kui',n)):
    rel='apps/games/'+name
    shipped=(root/'resources/distribution'/rel).read_bytes()
    assert sha(shipped)==pins['files'][rel]
    label=runtime.verify(shipped)['build']
    test=ce.compile_role(src,roles[name],label,3,out/(name+'.log'),env)
    assert runtime.verify(test)['build']==label
    (out/name).write_bytes(test)
    matched=test==shipped
    rows.append(dict(name=name, build=label, shipped_bytes=len(shipped),
                     test_bytes=len(test), shipped_sha256=sha(shipped),
                     test_sha256=sha(test), identical=matched))
    print(name,len(test)-len(shipped),matched,sha(test),flush=True)
with (out/'result.csv').open('w') as file:
    writer=csv.DictWriter(file,fieldnames=list(rows[0]),lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
assert all((root/p).read_bytes()==(src/p).read_bytes() for p in inputs if p!='include/kui/version.h')
print(sum(r['identical'] for r in rows),'of',len(rows),'identical to the shipped modules.')

if mode == 'label':
    assert all(r['identical'] for r in rows), "Historical reproduction failed"
else:
    with Path(__file__).with_name('reader-replay.csv').open() as file:
        previous = {r['recipe'] + '.kui': r for r in csv.DictReader(file)}
    for r in rows:
        pair = previous[r['name']]
        assert r['test_sha256'] == pair['before_sha256'] == pair['after_sha256']
        assert r['test_bytes'] == r['shipped_bytes'] + 16
