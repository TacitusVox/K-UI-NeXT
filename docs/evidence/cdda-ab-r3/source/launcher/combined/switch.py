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
            rt.make_disc(folder,executable=data,cooked=bool(os.getenv('COOKED')))
            with (folder/'track03.bin').open('r+b') as f:
                if os.getenv('COOKED'):f.write(ip)
                for i in range(0 if os.getenv('COOKED') else 16):
                    f.write(raw_sector(SESSION+i,ip[DATA*i:DATA*(i+1)]))
            sizes[key]=(len(data),zlib.crc32(data),zlib.crc32(ip))
    rt.make_disc(work/'init')
    return sizes
class Experiment:
    def __init__(self,work,kind,formatter,kits,expected):
        self.work=work;self.kind=kind;self.kits=kits;self.expected=expected
        self.seq=0;self.success=0;self.fail=0
        self.payloads={};self.cached={};self.files={}
        self.host={'A':tmp/'build-combined'/'cdda-route'}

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
