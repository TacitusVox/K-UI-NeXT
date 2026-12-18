# SPDX-License-Identifier: GPL-3.0-only
"""Use switch.py's arguments and two CHECK_PRESSURE builds named Apressure and Bpressure."""
import sys,tempfile
from pathlib import Path as P
import os
helper=P(__file__).with_name('switch.py').read_text()
exec(helper[:helper.index('with tempfile.TemporaryDirectory(dir=tmp) as folder:')])
def measure(kind,letter,kits,work,formatter):
    vol=work/(kind+'.vol')
    clean=work/(kind+'.img')
    rt.run([formatter,kind,vol]);partition_image(vol,clean,kind);vol.unlink()
    cards=rt.Cards(tmp/('build-'+letter+'pressure')/'cdda-route',work,kind+letter,clean)
    install=list(kits[letter].items())
    for key in targets[letter]:
        path=exp if key in (424,742) else reg
        module=kits[letter][path].read_bytes()
        original=(sources[letter]/f'{key}.bin').read_bytes()
        control=None
        budgets=[7704576,4730880]
        if path==exp: budgets.extend([5200000,5400000,5500000,6000000])
        for budget in budgets:
            run=('original','whole',rt.CDDA|rt.NEW_X)
            laps=cards.launches(work/str(key),'cdda-reader','off',install,[run,run],in_turn=True,
                            env=dict(rt.ENV,HEAP_BUDGET=str(budget)))
            for it,lap in enumerate(laps):
                stats=next(line for line in lap.log if line.startswith('HOST-HEAP'))
                fields=dict((k,int(v)) for k,v in (s.split('=') for s in stats.split()[1:]))
                assert fields['peak']<=budget
                if lap.prepared:
                    if control is None:control=lap.payload
                    assert lap.payload==control
                    rt.payload_accounting(module,lap)
                    assert lap.staged['build']==rt.identity(module)[0]
                    assert lap.map['boot_crc']==zlib.crc32(original) and lap.map['boot_bytes']==len(original)
                    assert lap.timing['source_module_path']==path and lap.report['source module build']==rt.identity(module)[0]
                    assert fields['remaining']==len(module)-64
                    assert lap.route['builds']==int(it==0 or key==1370)
                    tag='READY'
                else:
                    assert path==exp and fields['denied']>0,lap.stdout[-2000:]
                    assert not lap.writes and not lap.changed and not lap.payload and fields['remaining']==0
                    tag='REFUSED'
                reads=rt.exec_reads(lap,len(original))
                assert reads==([2] if path==exp else [1]),reads
                print(kind,letter,key,budget,it+1,tag,stats,'program-sector-reads',reads[0],flush=True)
            if budget==7704576:assert all(x.prepared for x in laps)
            if budget==4730880:assert all(x.prepared==(path!=exp) for x in laps)
    clean.unlink()
with tempfile.TemporaryDirectory(dir=tmp) as folder:
    work=P(folder);kits=zipfiles(work);expected=make(work)
    formatter=tmp/'format-fatfs-fixture'
    if not formatter.exists():formatter=im.private_formatter(tmp)
    for kind in ('fat32','exfat'):
        for letter in ('A','B'):
            measure(kind,letter,kits,work,formatter)
        print('PASS heap and read-count checks',kind,flush=True)
