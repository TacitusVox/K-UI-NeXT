#!/usr/bin/env python3
"""Replay the 15 December 2026 reader comparison matrix across fa8cf2c6.

Run this from a K-UI checkout containing both commits, with the pinned KOS
environment sourced, after setting an absolute external scratch directory as
argv[1]. Optionally specify one of prepare, ce, native and one tag.
Only the fresh temporary build trees receive build products.
"""
from pathlib import Path
import sys,os,hashlib,json,subprocess as sp,shlex,shutil,difflib
R=Path.cwd()
W=Path(sys.argv[1]).resolve()
W.mkdir(parents=True,exist_ok=True)
mode=sys.argv[2] if len(sys.argv)>2 else 'all'
tags=sys.argv[3:] or ['pre','post']
commits={'pre':'1c3422afe00e2534e3ac5e498c55502d9fcddc21','post':'fa8cf2c62aef8d3cfaa7429466783244bd88eb67'}
main='2e732f6e29c8101aec5f0c1b82e27f6965d0043a'
def git(*a,root=R):return sp.check_output(['git',*a],cwd=root,text=True).strip()
def sha(d):return hashlib.sha256(d).hexdigest()
def raw(d):return hashlib.sha1(b'blob '+str(len(d)).encode()+b'\0'+d).hexdigest()
def assertions(t):
 ref=commits[t]
 T=W/t
 assert git('rev-parse','HEAD',root=T)==ref
 return T
def prep(t):
 ref=commits[t]
 src=W/t
 src.mkdir()
 git('init','-q',root=src)
 objects=Path(git('rev-parse','--path-format=absolute','--git-common-dir'))/'objects'
 (src/'.git/objects/info/alternates').write_text(str(objects)+'\n')
 git('update-ref','HEAD',ref,root=src)
 git('read-tree',ref,root=src)
 rows=git('ls-tree','-r',ref).splitlines()
 byname={line.split('\t')[1]:line.split('\t')[0].split()[2] for line in rows}
 names=[n for n in byname if n.startswith(('src/','include/','config/','tools/','third_party/','Makefile','tests/','firmware/','resources/updater-bindings/','resources/distribution/apps/')) or n in ('dependencies.json','docs/evidence/wince-cdda-bam4-kernels-2026-11-22.json','docs/evidence/wince-cdda-wwp-kernels-2026-11-21.json','docs/evidence/cdda-edc-study-2026-12-05/switches.txt')]
 found=sp.check_output(['git','cat-file','--batch-check=%(objectname)'],input=''.join(byname[n]+'\n' for n in names),text=True).splitlines()
 selected=[]
 for name,entry in zip(names,found):
  if entry.endswith(' missing'):
   for p in (W/'hist').glob('*/'+name):
    if p.is_file() and raw(p.read_bytes())==byname[name]:
     assert git('hash-object','-w',str(p),root=src)==byname[name];break
   else:continue
  selected.append(name)
 sp.run(['git','checkout-index','--stdin'],input=''.join(n+'\n' for n in selected),cwd=src,text=True,check=True)
 for n in selected:assert raw((src/n).read_bytes())==byname[n],n
 (src/'.deps').symlink_to((R/'.deps').resolve(),target_is_directory=True)
 return src
def runner(t):
 src=assertions(t)
 out=W/(t+'-evidence')
 out.mkdir(exist_ok=True)
 sys.path.insert(0,str(src/'tools'))
 import stage_distribution as sd, rebuild_distribution_wince as ce, runtime_package as rp
 paths=sd.reader_input_paths(src)
 pins=json.loads((src/'config/distribution.json').read_text())
 assert sd.reader_digest(src)==pins['reader_inputs_sha256']
 (out/'inputs.sha256').write_text(''.join(sha((src/n).read_bytes())+'  '+n+'\n' for n in paths))
 print(t,len(paths),sd.reader_digest(src),flush=True)
 env={k:v for k,v in os.environ.items() if not k.startswith(('KUI_','TOY_','ARMADA_','GIT_')) and k not in ('BUILD_ID','MAKEFLAGS','MFLAGS','GNUMAKEFLAGS','MAKEOVERRIDES','SD_PROFILE')}
 env['PYTHONDONTWRITEBYTECODE']='1'
 if mode=='ce':
  roles=ce.recipes(src)
  assert len(roles)==24
  for name,recipe in sorted(roles.items()):
   old=(src/'resources/distribution/apps/games'/name).read_bytes()
   assert sha(old)==pins['files']['apps/games/'+name]
   label=rp.verify(old)['build']
   dest=out/name
   new=ce.compile_role(src,recipe,label,3,out/(name+'.log'),env)
   dest.write_bytes(new)
   print(t,name,label,sha(new),'equals shipped' if new==old else 'differs from shipped',flush=True)
 if mode=='native':native(src,out,env,rp)
def native(src,out,env,rp):
 opts=(src/'docs/evidence/cdda-edc-study-2026-12-05/switches.txt').read_text().split()
 opts+=['TOY_'+x+'=1' for x in 'WIRE_SHUT EXIT_RULE_FORMS EXIT_STACK LEFTOVER_CLEAR HOOK_PUTBACK TV60 TOP_STACK HEAP_RESTART DRIVER_RESTART MEMORY_FIT HEAP_ROUTINE HEAP_START HEAP_V201 LOW_KEEP'.split()]
 extra=['TOY_'+x+'=1' for x in 'ROUTE_REBIND CDDA_WAIT_ALL GAME_STACK TMU2_RESET CDDA_SHARE PORT_SPLIT EARLY_SDK'.split()]
 s5=['TOY_'+x+'=1' for x in 'PD107 PD107_RAM_END ZERO_TAIL HEAP_CALL EARLY_P2_FORM2 LATE_ROUTE DISC_CHECK_PASS ZERO_TAIL_CACHED ROUTE_BIND_CACHED'.split()]
 cases=[]
 for key,label,opt in [('s5-new','713ffc33dbcf',extra+s5),('cart-lease','be05b52800ec',extra+['TOY_GD_STOP_PAGE=1','TOY_CART_LEASE=1']),('cdda','2169b7ca8619',[])]:
  cases.append((key,label,'Makefile.vmu-native-toy-suite',opts+opt,'retail-toy-test-105.kui'))
 cases += [('cmp-installed','f8807cb16561','Makefile.vmu-native-background-compact',['KUI_NATIVE_BACKGROUND_MAP160=0'],'retail-native-dual.kui'),('cmp-t84','4abc63b0cc58','Makefile.vmu-native-background-compact',[],'retail-native-dual.kui'),('retail-physical','f8807cb16561','Makefile.dc','KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1'.split(),'retail-physical.kui')]
 for key,label,mk,flags,fname in cases:
  path='build/'+key+'/'+fname
  args=['make','-j3','-f',mk,'BUILD_ID='+label,*flags]+(['retail-physical'] if mk=='Makefile.dc' else ['BUILD=build/'+key,path])
  log=out/(key+'.log')
  with log.open('w') as f:
   print(shlex.join(args),file=f,flush=True)
   result=sp.run(args,cwd=src,env=env,stdout=f,stderr=sp.STDOUT)
  if result.returncode:raise RuntimeError(f'Build error in {key}. See {log}')
  new=(src/path).read_bytes()
  (out/(key+'.kui')).write_bytes(new)
  print(src.name,key,label,sha(new),len(new),flush=True)
if __name__=='__main__':
 for t in tags:
  if mode in ('all','prepare') and not (W/t).exists():prep(t)
  if mode=='all':
   for part in ('native','ce'):sp.run([sys.executable,'-B',__file__,str(W),part,t],check=True)
  else:runner(t)
