# SPDX-License-Identifier: GPL-3.0-only
"""Follow a single-card menu with real production launch checks on generated FatFs GDIs.
Pass GUI_CHECKOUT PRIVATE_A PRIVATE_B PREVIOUS_KITS R2_KITS SCI2_KITS SCRATCH A3_MODULE GUI_OR_COMBINED_ZIP
Optional QUICK=1 runs all six target launches on both filesystems without the fault cases.
"""
from pathlib import Path as P
exec(P(__file__).with_name('switch.py').read_text())
a3_file,menu=map(lambda v:P(v).resolve(),sys.argv[8:10])
a3=rt.GAMES+'retail-native-cdda-a3.kui'
b3=rt.GAMES+'retail-native-cdda-b3.kui'
exp3=rt.GAMES+"retail-native-cdda-exp3.kui"
sides={a3:(715,698),b3:(1370,1026),exp3:(424,742)}
order=(715,1370,424,1026,698,742)
targets={'A':(424,715,698,742,457,697,964,1098),'B':(1370,1026,425,1066)}
seeds=json.loads(P(__file__).with_name('seeds.json').read_text())
def path_for(key):return next((s for s,values in sides.items() if key in values),reg)
def load_combined(work,kits):
    modules={a3:a3_file,b3:kits['B'][reg],exp3:kits['A'][exp]}
    if menu.suffix=='.zip':
        print('INPUT AB',menu.name,sha(menu.read_bytes()),flush=True)
        with zipfile.ZipFile(menu) as z:
            assert z.testzip() is None
            names=[n for n in z.namelist() if n.lower().startswith('kui/') and not n.endswith('/')]
            assert sorted('0:/'+n for n in names)==sorted([boot,runtime,a3,b3,exp3]),names
            for n in names:
                key='0:/'+n
                data=z.read(n)
                if key in modules:assert data==modules[key].read_bytes()
                target=work/('AB-'+P(n).name)
                target.write_bytes(data)
                modules[key]=target
    else:
        modules[boot]=modules[runtime]=menu
    assert modules[boot].read_bytes()==modules[runtime].read_bytes()
    assert rt.identity(modules[boot].read_bytes())[0]=='07f863a119b8'
    for key,src in modules.items():
        b=src.read_bytes(); i,c,size=rt.identity(b)
        print('TEST',key,i,f'{c:08X}',size,sha(b),flush=True)
    kits['AB']=modules
from games_fixture import dual32
class Combined(Experiment):
    def wrong_program(self,key):
        """Reuse this path after a valid launch. The IP and retained cache stay unchanged."""
        source=self.work/str(key)/'track03.bin'
        target='0:/Games/'+str(key)+'/track03.bin'
        stride=2048 if os.getenv('COOKED') else 2352
        length=self.expected[key][0]
        for problem in ('size','checksum'):
            buf=bytearray(source.read_bytes())
            i,offset=divmod(length-1,DATA)
            sector=20 if problem=='size' else 21+i
            pos=sector*stride
            start=pos+(16 if stride==2352 else 0)
            data=buf[start:start+DATA]
            if problem=='size':dual32(data,68+10,length-1)
            else:data[offset]^=1
            buf[pos:pos+stride]=raw_sector(SESSION+sector,bytes(data)) if stride==2352 else data
            bad=self.work/'bad-track'
            bad.write_bytes(buf)
            self.put({target:bad})
            result=self.check(key,'wrong-'+problem,'fail')
            assert 'game '+problem+' mismatch' in result.refusal
            assert result.opened(path_for(key))==int(problem=='checksum')
            if problem=='checksum':assert rt.exec_reads(result,length)==[1]
        self.put({target:source})
        self.put({target:source},True)
        assert self.check(key,'disc-restored').route['builds']==int(key==1370)

    def check(self,key,case='main',expect='ok',alloc='whole',expected_source=None):
        self.seq+=1
        out=self.work/(self.kind+'-combined-'+str(self.seq))
        out.mkdir()
        before=digest(self.card) if expect!='ok' else None
        result=self.action('check','original',alloc,f'{rt.CDDA|rt.NEW_X:x}',out,key=str(key))
        lap=rt.Launch(result.stdout,out,digest(self.card)!=before if before else bool('prepared=1' in result.stdout))
        assert all(t=='read' or n.startswith('0:/KUI/GMCACHE/') or n.endswith(('last-launch-a.txt','last-launch-b.txt')) for t,n in lap.opens),lap.opens
        stats=next(line for line in lap.log if line.startswith('HOST-HEAP'))
        fields=dict((k,int(v)) for k,v in (s.split('=') for s in stats.split()[1:]))
        path=path_for(key) if expected_source is None else expected_source
        paths=[n for t,n in lap.opens if n.startswith(rt.GAMES+'retail-native-cdda')]
        assert all(n==path for n in paths), (key,path,paths,lap.stdout[-2200:])
        if lap.prepared:
            self.success+=1
            assert expect!='fail',(case,key,lap.stdout[-2500:])
            module=self.files[path].read_bytes();build,crc,size=rt.identity(module)
            assert fields['remaining']==size and fields['denied']==0,fields
            assert int(lap.report['sequence'])==self.success
            assert lap.timing['source_module_path']==path and lap.timing['source_module_build']==build
            assert lap.report['source module build']==build and lap.report['source module crc32']==f'{crc:08X}'
            assert lap.staged==dict(build=build,crc32=crc,payload=size) and lap.decoded
            assert lap.map['reader']==rt.NEW_X and lap.map['flags']==4
            assert (lap.map['boot_bytes'],lap.map['boot_crc'],lap.map['ip_crc'])==self.expected[key]
            assert all(lap.opened(n)==int(n==path) for n in (a3,b3,reg,exp,exp3,rt.CART_PATH,rt.DUAL_PATH))
            rt.payload_accounting(module,lap)
            at=lap.seed[0]
            seed=lap.payload[at+64:at+1088]+lap.payload[at+24:at+56]
            assert len(seed)==1056 and seed[:8]==b'KUINVR01'
            assert seed[992:1024]==seed[1024:]==hashlib.sha256(seed[:992]).digest()
            assert seeds[str(key)]==sha(seed),(key,seeds[str(key)],sha(seed))
            # A different installation location changes the report, not the SDK record.
            assert self.payloads.setdefault((key,build),lap.payload)==lap.payload
            label=(key,build)
            writes=[n for t,n in lap.opens if t=='write' and '/GMCACHE/' in n]
            if writes:self.cached[label]=writes[-1].split('.tmp')[0]
            stage=(tmp/'private-records')
            stage.mkdir(exist_ok=True)
            (stage/(str(key)+'.bin')).write_bytes(seed)
            reads=rt.exec_reads(lap,self.expected[key][0])
            if key in order:
                assert reads==([2] if case=='R2-preload' and key in (424,742) else [1]),reads
            print(self.kind,case,key,'READY',build,'new SDK',lap.route['builds'],'cache attempts',len(writes),'alloc',fields['peak'],'reads',reads,'seq',self.success,flush=True)
        else:
            self.fail+=1
            assert expect!='ok',(case,key,lap.stdout[-2400:])
            assert not lap.changed and not lap.writes and not lap.payload and all(t=='read' for t,n in lap.opens)
            assert lap.said()==lap.refusal and (self.success==0 or int(lap.report['sequence'])==self.success)
            print(self.kind,case,key,'REFUSED, unchanged',lap.refusal,flush=True)
        shutil.rmtree(out)
        return lap
    def test(self):
        self.merge('4C')
        self.merge('4D')
        if os.getenv('WARM'):
            final=self.host['A']
            for name in ('A','B'):
                self.merge(name)
                self.host['A']=tmp/('build-'+name+'pressure')/'cdda-route'
                for key in order:
                    if key not in targets[name]:continue
                    self.check(key,'R2-preload',expected_source=exp if key in (424,742) else reg)
            self.update({reg:None})
            self.host['A']=final
        self.merge('AB')
        assert reg not in self.files
        for t in order:
            first=self.check(t,'no-general')
            if not os.getenv('WARM'):assert first.route['builds']==1
            else:assert first.route['builds']==int(t in (715,698,1370))
        for t in reversed(order):
            assert self.check(t,'repeat').route['builds']==int(t==1370)
        if not os.getenv('QUICK'):
            for old in ('A0','B0'):
                self.update({reg:self.kits[old][reg]})
                for t in order:self.check(t,'old-general-'+old)
            for t in order:self.wrong_program(t)
            for old,controls in [('A',(697,964,1098,457)),('B',(1066,425))]:
                self.update({reg:self.kits[old][reg]})
                for key in controls:self.check(key,'control-'+old)
            self.update({reg:self.kits['A0'][reg]})
            self.action('aux','vmu-on')
            for t in order:assert self.check(t,'vmu-on','fail').refusal==rt.R1
            self.action('aux','vmu-off')
            for t in order:assert 'SDK check incomplete' in self.check(t,'no-large-buffer','fail',alloc='large').refusal
            rt.ENV['CANCEL_ON_EXEC']='1'
            for t in order:assert 'cancelled' in self.check(t,'cancel-exec','fail').refusal
            rt.ENV.pop('CANCEL_ON_EXEC')
            for slot,keys in sides.items():
                module=self.kits['AB'][slot]
                good=module.read_bytes()
                build=rt.identity(good)[0]
                def file(name,data):
                    dest=self.work/name
                    dest.write_bytes(data)
                    return dest
                variants=[
                    ('old-A0',self.kits['A0'][reg]),('old-B0',self.kits['B0'][reg]),
                    ('old-A2',self.kits['A'][reg]),('truncated',file('short',good[:-1])),
                    ('same-id-new-crc',file('crc',rt.rewrap(good[:-1]+bytes([good[-1]^1]),build))),
                    ('wrong-id',file('build',rt.rewrap(good,'abcdef012345'))),
                    ('payload-error',file('damaged',good[:-1]+bytes([good[-1]^1])))]
                variants.extend(('mixed-'+P(n).stem,self.kits['AB'][n]) for n in sides if n!=slot)
                variants.append(('absent',None))
                for case,src in variants:
                    self.update({slot:src})
                    for t in keys:
                        miss=self.check(t,case,'fail')
                        assert 'A+B R3 reader ' in miss.refusal and not miss.opened(reg)
                        assert not any(miss.opened(s) for s in sides if s!=slot)
                self.update({slot:module})
                for t in keys:self.check(t,'restored')
            for key in order:
                if key==1370:continue
                b=rt.identity(self.files[path_for(key)].read_bytes())[0]
                dest=self.cached[key,b]
                bad=self.work/'short.nvr'
                bad.write_bytes(bytes(400))
                self.put({dest:bad})
                assert self.check(key,'short-cache').route['builds']==1
                self.put({dest:bad},True)
                broken=self.work/'damaged.nvr'
                broken.write_bytes(bytes.fromhex(P(dest).stem)+bytes(1056))
                self.put({dest:broken})
                assert self.check(key,'owned-cache-damage').route['builds']==1
                assert self.check(key,'cache-repair').route['builds']==0
            self.merge('4D')
            assert all(n in self.files for n in sides)
            self.update({n:None for n in sides})
            self.put(self.files,True)
        print('PASS',self.kind,'launch preparations',self.success,'refusals',self.fail,flush=True)
        self.card.unlink()
with tempfile.TemporaryDirectory(dir=tmp) as folder:
    print('DATA',2048 if os.getenv('COOKED') else 2352,'CACHE-PRELOAD',bool(os.getenv('WARM')),'FAULT-CASES',not bool(os.getenv('QUICK')),flush=True)
    work=P(folder);kits=zipfiles(work);expected=make(work)
    load_combined(work,kits)
    formatter=tmp/'format-fatfs-fixture'
    if not formatter.exists():formatter=im.private_formatter(tmp)
    for kind in ('fat32','exfat'):
        Combined(work,kind,formatter,kits,expected).test()
