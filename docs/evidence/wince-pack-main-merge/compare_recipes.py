#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build today's regular-game recipes from two commits with one build ID; compare every .bin, .kui and linked program.
usage: compare_recipes.py REPO COMMIT_A COMMIT_B OUT   (KOS environ sourced)"""
import sys,subprocess as sp,hashlib,tempfile,time
from concurrent.futures import ThreadPoolExecutor as P
from pathlib import Path
from threading import Lock
L=Lock()
REPO,A,B,OUT=Path(sys.argv[1]).resolve(),sys.argv[2],sys.argv[3],Path(sys.argv[4]).resolve();OUT.mkdir(parents=True)
F=('KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_RETAIL_RETURN_TRACE=0 KUI_GENERAL_SCI_RESUME_FIX=1 '
   'KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1 KUI_CE_SCI_RESUME_FIX=1').split() # tools/build_universal_loader.py
R=[('dc-physical-zso-lzo','Makefile.dc',F+['retail-physical','build/retail-zso/entry.elf','build/retail-lzo/entry.elf']),
 ('loader-probes','Makefile.dc',['build/loader/entry.elf','build/loader/image_entry.elf']),
 ('sci4-physical','Makefile.retail-physical-sci4-test',[]),
 ('standalone-general','Makefile.native-standalone-general',[]),('standalone-foreground','Makefile.native-standalone-foreground',[]),
 ('standalone-bgtime','Makefile.native-standalone-bgtime-test',['KUI_BG_RUN=1']),
 ('standalone-sci3','Makefile.native-standalone-sci3-test',[]),('standalone-ram-map-run','Makefile.native-standalone-ram-map-run-test',[]),
 ('standalone-deep-fighter','Makefile.native-standalone-deep-fighter-test',[]),
 ('standard-vmu','Makefile.vmu-native-vmu-lite-paced',[]),('background','Makefile.vmu-native-background-compact',[]),
 ('background-a1','Makefile.vmu-native-background-compact-a1',[]),
 ('disc','Makefile.disc-native',['KUI_RETAIL_NATIVE_HANDOFF_PAUSE_FRAMES=0','all']),('disc-vmu','Makefile.disc-vmu',['disc-vmu']),('disc-vmu-a1','Makefile.disc-vmu-a1',['disc-vmu']),
 ('mdk2-cdda','Makefile.mdk2_cdda',[]),('toy-cdda','Makefile.toy_pilot',[]),
 ('toy-raw','Makefile.toy_pilot',['PRIVATE_P2=1','LOADER_TRACE=1','DATA_PROBE=1','DATA_SCHEDULE_MODE=2','DATA_BUDGET_PROFILE=4','AD_FOLLOWUP_PROFILE=2','DATA_TUNING_PROFILE=1','STARTUP_IRQ_PROFILE=1','DATA_PIPELINE_PROFILE=2','NATIVE_COMPAT=1','all']),('toy-cooked','Makefile.toy_pilot',['PRIVATE_P2=1','LOADER_TRACE=1','DATA_PROBE=1','DATA_SCHEDULE_MODE=2','DATA_BUDGET_PROFILE=4','AD_FOLLOWUP_PROFILE=2','DATA_TUNING_PROFILE=1','STARTUP_IRQ_PROFILE=1','DATA_PIPELINE_PROFILE=2','COOKED_DATA_PROFILE=1','NATIVE_COMPAT=1','all']),
 ('mdk2-compat','Makefile.mdk2_cdda',['NATIVE_COMPAT=1','all']),('toy-suite','Makefile.vmu-native-toy-suite',[]),
 ('smash-native-menu','Makefile.smash-native-menu',['SMASH_CARD_SESSION=1','SMASH_PHASE_DIAGNOSTIC=2','SMASH_NATIVE_GIN_ADOPT=1']),
 ('smash-menu-loader','Makefile.smash-menu-loader',['SMASH_CARD_SESSION=1','SMASH_PHASE_DIAGNOSTIC=2']),
 ('smash-native-child','Makefile.smash-native-child',[]),
 ('smash-swirl-child','Makefile.smash-swirl-child',['SMASH_CARD_SESSION=1']),('smash-vc2-child','Makefile.smash-vc2-child',['SMASH_CARD_SESSION=1'])]
def data(p): # a linked program without its debug data: what is loaded
    if p.suffix!='.elf':return hashlib.sha256(p.read_bytes()).hexdigest()
    with tempfile.NamedTemporaryFile() as f:
        sp.run(['sh-elf-objcopy','-O','binary',str(p),f.name],check=True);b=Path(f.name).read_bytes()
    return hashlib.sha256(b).hexdigest()
def one(r):
    n,mk,args=r;res=[];s=time.time()
    for side,c in (('a',A),('b',B)):
        t=OUT/(n+'-'+side)
        with open(OUT/(n+'-'+side+'.log'),'w') as log:
            with L:sp.run(['git','worktree','add','-q','--no-checkout','--detach',str(t),c],cwd=REPO,check=True)
            sp.run(['git','checkout','HEAD','--','.',':!docs',':!resources/distribution'],cwd=t,check=True,stdout=log,stderr=sp.STDOUT)
            (t/'.deps').symlink_to(REPO/'.deps')
            rc=sp.run(['make','-f',mk,'-j1','BUILD_ID=0123456789ab',*args],cwd=t,stdout=log,stderr=sp.STDOUT,stdin=sp.DEVNULL).returncode
        h={str(p.relative_to(t)):data(p) for p in (t/'build').rglob('*') if p.suffix in ('.bin','.kui','.elf') and p.is_file()} if (t/'build').is_dir() else {}
        res.append((rc,h))
    (ra,ha),(rb,hb)=res;d=[k for k in sorted(set(ha)|set(hb)) if ha.get(k)!=hb.get(k)]
    ok=ra==rb==0 and not d and bool(ha)
    print('%-9s %-24s rc %d/%d %d linked files, %d modules, %.0fs %s'%('same' if ok else 'DIFFERENT' if d else 'NO BUILD',n,ra,rb,len(ha),sum(k.endswith('.kui') for k in ha),time.time()-s,' '.join(d[:8] or [Path(k).name+':'+v[:12] for k,v in ha.items() if k.endswith('.kui')][-1:])),flush=True)
    return ok
if __name__=='__main__':
    only=sys.argv[5:];Q=[r for r in R if not only or r[0] in only]
    with P(4) as p:x=list(p.map(one,Q))
    print(sum(x),'of',len(x),'recipes the same')
