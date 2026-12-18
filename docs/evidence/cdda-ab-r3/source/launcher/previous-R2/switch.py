# SPDX-License-Identifier: GPL-3.0-only
"""Follow on-card transitions with real launch preparation on generated GDIs and FatFs."""
from pathlib import Path as P
import sys,zipfile,hashlib,json,tempfile,zlib,os,subprocess,shutil
assert __debug__
root,gA,gB,manual,updated,menus,tmp=map(lambda v:P(v).resolve(),sys.argv[1:8])
sys.path.insert(0,str(root/'tests'))
import test_games_native_cdda_route as rt
import test_games_library_images as im
from test_loader_probe_images import partition_image,digest
from games_fixture import DATA,SESSION,raw_sector
def sha(data):return hashlib.sha256(data).hexdigest()
boot='0:/KUI/boot.kui'; runtime='0:/KUI/runtime.kui'
reg=rt.CDDA_PATH; exp=rt.GAMES+'retail-native-cdda-exp.kui'
targets={'A':(424,715,698,742),'B':(1370,1026)}
sources={'A':gA,'B':gB}
filepair={'A0':next(manual.glob('*-A-Shared-*.zip')),'B0':next(manual.glob('*-B-Exit-J-*.zip')),
    'A':next(updated.glob('KUI-CDDA-A-*.zip')),'B':next(updated.glob('KUI-CDDA-B-*.zip')),
    '4C':next(menus.glob('KUI-SCI2-4C-*.zip')),'4D':next(menus.glob('KUI-SCI2-4D-R2*.zip'))}
def zipfiles(work):
    out={}
    for name,f in filepair.items():
        with zipfile.ZipFile(f) as z:
            paths={n for n in z.namelist() if n.startswith('KUI/') and not n.endswith('/')}
            assert {'0:/'+n for n in paths}==({boot,runtime}|(set() if name.startswith('4') else {reg})|({exp} if name=='A' else set()))
            assert z.read(boot[3:])==z.read(runtime[3:])
            out[name]={}
            for n in sorted(paths):
                module=z.read(n);build,crc,size=rt.identity(module)
                path=work/(name+'-'+P(n).name)
                path.write_bytes(module)
                out[name]['0:/'+n]=path
            print('INPUT',name,f.name,sha(f.read_bytes()),flush=True)
    return out
def make(work):
    sizes={}
    for letter,ids in targets.items():
        for key in ids:
            folder=work/str(key)
            data=(sources[letter]/f'{key}.bin').read_bytes()
            ip=(sources[letter]/f'{key}.ip').read_bytes()
            assert len(ip)==32768
            rt.make_disc(folder,executable=data)
            with (folder/'track03.bin').open('r+b') as f:
                for i in range(16):
                    f.write(raw_sector(SESSION+i,ip[DATA*i:DATA*(i+1)]))
            sizes[key]=(len(data),zlib.crc32(data),zlib.crc32(ip))
    rt.make_disc(work/'init')
    return sizes
class Experiment:
    def __init__(self,work,kind,formatter,kits,expected):
        self.work=work;self.kind=kind;self.kits=kits;self.expected=expected
        self.seq=0;self.success=0;self.fail=0
        self.payloads={};self.cached={};self.files={}
        self.host={k:tmp/('build-'+k)/'cdda-route' for k in ('A','A0','B')}
        self.host['B0']=self.host['B']
        vol=work/(kind+'.vol')
        self.card=work/(kind+'.img')
        rt.run([formatter,kind,vol]);partition_image(vol,self.card,kind);vol.unlink()
        self.action('seed','off')
        self.action('aux','folders')
        for t in expected:self.action('add','-',key=str(t))
        keeps={}
        for i,n in enumerate(('VMU/user-card.bin','SURVEY/STREAM.TXT','USER/tags.dat','system/check.dat')):
            path=work/f'sentinel-{i}'
            path.write_bytes(hashlib.sha256(n.encode()).digest()*1024)
            keeps['0:/KUI/'+n]=path
        self.update(keeps)
    def action(self,cmd,*args,key='init',kit='A'):
        return rt.run([self.host[kit],self.card,self.work/key,cmd,'cdda-reader',*args])
    def put(self,changes,verify=False):
        self.action('verify' if verify else 'install',*(key+'='+str(val or '') for key,val in changes.items()))
    def update(self,changes):
        self.put(changes)
        for dst,src in changes.items():
            if src:self.files[dst]=src
            else:self.files.pop(dst,None)
        self.put(self.files,True)
    def merge(self,name):
        self.update(self.kits[name])
        print('MERGE',self.kind,name,'menu',rt.identity(self.files[boot].read_bytes())[0],
              'regular',rt.identity(self.files[reg].read_bytes())[0] if reg in self.files else 'absent',
              'compact',exp in self.files,flush=True)
    def check(self,kit,key,mode='normal',why='whole',allow=None):
        self.seq+=1
        out=self.work/(self.kind+'check'+str(self.seq))
        out.mkdir()
        before=digest(self.card) if mode!='normal' else b''
        reply=self.action('check','original',why,f'{rt.CDDA|rt.NEW_X:x}',out,key=str(key),kit=kit)
        lap=rt.Launch(reply.stdout,out,digest(self.card)!=before if before else bool('prepared=1' in reply.stdout))
        assert all(t=='read' or n.startswith('0:/KUI/GMCACHE/') or n.endswith(('last-launch-a.txt','last-launch-b.txt')) for t,n in lap.opens),lap.opens
        allocation=[s.split(' ')[-1] for s in lap.log if s.startswith('BOOT-ALLOC')]
        path=exp if key in (424,742) and kit=='A' else reg
        if lap.prepared:
            self.success+=1
            assert mode!='must-fail',lap.stdout[-3000:]
            assert int(lap.report['sequence'])==self.success
            module=self.files[path].read_bytes();build,crc,size=rt.identity(module)
            assert lap.timing['source_module_path']==path and lap.timing['source_module_build']==build
            assert lap.report['source module build']==build and lap.report['source module crc32']==f'{crc:08X}'
            assert lap.staged==dict(build=build,crc32=crc,payload=size) and lap.decoded
            assert lap.map['reader']==rt.NEW_X and lap.map['flags']==4
            assert (lap.map['boot_bytes'],lap.map['boot_crc'],lap.map['ip_crc'])==self.expected[key]
            assert all(lap.opened(n)==int(n==path) for n in (reg,exp,rt.CART_PATH,rt.DUAL_PATH))
            rt.payload_accounting(module,lap)
            at=lap.seed[0];seed=lap.payload[at+64:at+1088]+lap.payload[at+24:at+56]
            assert len(seed)==1056 and seed[:8]==b'KUINVR01'
            assert seed[992:1024]==seed[1024:]==hashlib.sha256(seed[:992]).digest()
            label=(kit,key,build)
            assert self.payloads.setdefault(label,lap.payload)==lap.payload
            writes=[n for t,n in lap.opens if t=='write' and '/GMCACHE/' in n]
            if writes:self.cached[label]=writes[-1].split('.tmp')[0]
            if allow is not None: assert lap.route['builds']==allow,(key,allow,lap.stdout[-1900:])
            print(self.kind,mode,kit,key,'READY',build,'new SDK',lap.route['builds'],'cache updates',len(writes),'alloc',','.join(allocation),'seq',self.success,flush=True)
        else:
            self.fail+=1
            assert mode!='normal',lap.stdout[-3000:]
            assert not lap.changed and not lap.writes and not lap.payload and all(t=='read' for t,n in lap.opens)
            assert lap.said()==lap.refusal and (self.success==0 or int(lap.report['sequence'])==self.success)
            print(self.kind,mode,kit,key,'REFUSED, unchanged',lap.refusal,flush=True)
        shutil.rmtree(out)
        return lap
    def run(self):
        self.merge('4C');self.merge('4D')
        for n in ('A0','B0'):
            self.merge(n)
            for t in targets[n[0]]:
                self.check(n,t,allow=1)
                self.check(n,t,allow=int(t==1370))
        for n in ('A','B','A','B'):
            self.merge(n)
            for t in targets[n]:
                path=exp if t in (424,742) else reg
                build=rt.identity(self.files[path].read_bytes())[0]
                new=(n,t,build) not in self.payloads
                self.check(n,t,allow=int(t==1370 or new))
                self.check(n,t,allow=int(t==1370))
        self.put(self.files,True)
        for n in ('A','B'):
            self.merge(n)
            ts=targets[n]
            self.action('aux','vmu-on')
            for t in ts: assert self.check(n,t,'must-fail').refusal==rt.R1
            self.action('aux','vmu-off')
            for t in ts:self.check(n,t,'must-fail',why='large')
            for t in ts:
                if t==1370:continue
                path=exp if t in (424,742) else reg
                b=rt.identity(self.files[path].read_bytes())[0]
                dest=self.cached[n,t,b]
                bad=self.work/'short.nvr';bad.write_bytes(bytes(400))
                self.put({dest:bad})
                self.check(n,t,'short-cache',allow=1)
                self.check(n,t,'short-cache-repeat',allow=1)
                self.put({dest:bad},True)
                broken=self.work/'damaged.nvr'
                broken.write_bytes(bytes.fromhex(P(dest).stem)+bytes(1056))
                self.put({dest:broken})
                self.check(n,t,'damaged-cache',allow=1)
                self.check(n,t,'repaired-cache',allow=0)
            for label in (n+'0',{'A':'B','B':'A'}[n]):
                self.update({reg:self.kits[label][reg]})
                for t in ts:self.check(n,t,'MIX-'+label)
            self.update({reg:self.kits[n][reg]})
            for t in ts:self.check(n,t,allow=int(t==1370))
            for slot in ([reg,exp] if n=='A' else [reg]):
                original=self.kits[n][slot]
                bad=self.work/'bad.kui';bad.write_bytes(original.read_bytes()[:-1])
                for src in (bad,None):
                    self.update({slot:src})
                    for t in ts:
                        if (t in (424,742))==(slot==exp):self.check(n,t,'must-fail')
                self.update({slot:original})
            self.put(self.files,True)
        self.merge('4D')
        assert reg in self.files and exp in self.files
        self.update({reg:None,exp:None})
        self.put(self.files,True)
        print('PASS',self.kind,'launch preparations',self.success,'refusals',self.fail,'settings, survey, VMU and menu contents checked',flush=True)
        self.card.unlink()
with tempfile.TemporaryDirectory(dir=tmp) as folder:
    work=P(folder);kits=zipfiles(work);expected=make(work)
    formatter=tmp/'format-fatfs-fixture'
    if not formatter.exists():formatter=im.private_formatter(tmp)
    for kind in ('fat32','exfat'):
        Experiment(work,kind,formatter,kits,expected).run()
