#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run with python3 -B commands.py READER_CHECKOUT CD-audio-05.zip R3_BUILD.
The archive must contain the owner's original MH2 V1.004 startup extraction.
The test consumes boot, driver and disc metadata only. No program or driver is written.
"""
import sys, hashlib, shlex, subprocess, tempfile, os, json, zipfile, io
from pathlib import Path
import mh2_check as mh

def harness(root, tmp, tracks):
    assert [t['number'] for t in tracks]==list(range(1,18))
    assert [t['number'] for t in tracks if not t['control'] and t['start_lba']>=45000]==list(range(4,17))
    toc='enum { TRACKS=17 }; static const union kui_retail_slot tracks[TRACKS] = {\n'
    toc+=''.join('    {.track={.start_lba=%du,.end_lba=%du,.control=%du}},\n'%(t['start_lba'],t['end_lba'],t['control']) for t in tracks)
    toc+='};\n'
    drive=(root/'tests/test_toy_cdda_drive.c').read_text().split('static unsigned scenarios;')[0]
    drive=drive.split('/* A GD disc like')[0]+toc+drive[drive.index('static kui_retail_async_region_type R;'):]
    timer='tcnt -= tcnt_falls; return tcnt + tcnt_falls;'
    assert drive.count(timer)==1
    drive=drive.replace(timer, 'return UINT32_C(0xf0000000)-(uint32_t)now;')
    output=(root/'tests/test_toy_cdda_output_drivers.c').read_text().split("/* The player's hold")[0]
    output=output.replace('struct kui_toy_cdda_drive kui_toy_cdda_drive;', '')
    output=output.replace('ticks * 882u / 15625u','ticks * 1764u / KUI_TOY_CDDA_TICKS_3_SECTORS')
    source=output+drive+mh.STUB+Path(__file__).with_suffix('.c').read_text()
    flags=(root/'docs/evidence/cdda-edc-study-2026-12-05/switches.txt').read_text().split()
    make=subprocess.check_output(['make','-n','-f','Makefile.vmu-native-toy-suite',*flags,
        'TOY_CDDA_WAIT_ALL=1','TOY_CDDA_SHARE=1','BUILD_ID=1523735084fd','BUILD='+str(tmp),
        'toy-cdda-drive-host-test'],cwd=root,text=True)
    cc=shlex.split(next(s for s in make.replace(chr(92)+'\n',' ').splitlines() if 'tests/test_toy_cdda_drive.c' in s))
    cc=cc[:cc.index('tests/test_toy_cdda_drive.c')]
    assert all('-DKUI_TOY_CDDA_'+k+'=1' in cc for k in ['OUTPUT','CARD','PICKUP','RESERVE','LEND','WAIT_ALL'])
    assert '-fsanitize=address,undefined' in cc
    cmd=cc+['-DKUI_TOY_CDDA_OUTPUT_HOST_TEST=1','-Wno-unused-function','-Wno-unused-variable',
        '-fno-sanitize-recover=all','src/core/retail_gd.c','src/loader/toy_cdda_player.c',
        'src/loader/toy_cdda_card.c','src/loader/toy_cdda_output.c','-Wl,--gc-sections','-x','c','-','-o',tmp/'replay']
    subprocess.run(cmd,input=source.encode(),cwd=root,check=True)

def verify(data,expected):
    assert hashlib.sha256(data).hexdigest()==expected
    return data

def handoff(root, build, game):
    import struct, zlib
    sys.path.insert(0,str(root/'tests'))
    from sh4_mini import Machine
    os.environ['PATH']=str(root/'.deps/sh-elf/bin')+os.pathsep+os.environ['PATH']
    sym=Machine.symbols(build/'stage.elf')
    mod=(build/'retail-toy-test-105.kui').read_bytes()
    stage=(build/'stage.bin').read_bytes()
    assert mod.count(stage)==1
    base=sym['_kui_game_port_split_profiles']
    rows=[base+44*i for i in range(9) if struct.unpack_from('<II',stage,base-0x8ce00000+44*i+12)==(len(game),zlib.crc32(game))]
    assert len(rows)==1
    for mode in ['wrongword','crc','size','null','ok']:
        m=Machine()
        r=m.map(0x8c000000,bytes(0x1000000))
        r[0xe00000:0xe00000+len(stage)]=stage
        r[0x10000:0x10000+len(game)]=game
        m.write(sym['_native_port_split_profile'],0 if mode=='null' else rows[0],4)
        m.write(sym['_boot_crc'],zlib.crc32(game)^(mode=='crc'),4)
        m.write(sym['_exec_bytes'],len(game)-2*(mode=='size'),4)
        if mode=='wrongword':r[0x48684]^=1
        before=bytes(r[0x10000:0x10000+len(game)])
        m.call(sym['_kui_native_vga_handoff'],stack=0x8c00f300,limit=10000)
        after=bytes(r[0x10000:0x10000+len(game)])
        if mode!='ok':assert after==before
    print('PASS linked reader',mod[40:52].decode(),hashlib.sha256(mod).hexdigest(),'one expected change, four refusals')
    return after

def main():
    root=Path(sys.argv[1]).resolve()
    with zipfile.ZipFile(sys.argv[2]) as archive:
        nested=io.BytesIO(archive.read('games/715-T2204M-MARIONETTE-HANDLER2.zip'))
    with zipfile.ZipFile(nested) as z:
        g=verify(z.read('1ST_READ.BIN'),'4526090cb90840370518beb404fe1ec45c6aa20ef0247c46134573a595a969bf')
        ip=verify(z.read('IP.BIN'),'e976189aea20aefe3fa032db2d62a927bcfabf81239f0ebc1f5f09eab4cff648')
        drivers={k:verify(z.read(k+'/MANATEE.DRV'),v) for k,v in
            [('DATAFILE','509589f6b96de2103dc4ba1c6196f636b37450f961d92dcdd947af04f87e4c56'),
            ('DPETC','3f6aabe1fc731f4b936b96e74ff25f36a1c6fe5235dde35bce01a15125b4bb5b')]}
        tracks=json.loads(z.read('startup-info.json'))['tracks']
    os.environ['ASAN_OPTIONS']='detect_leaks=0'
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        harness(root,tmp,tracks)
        mh.build(root,tmp)
        changed=handoff(root,Path(sys.argv[3]).resolve(),g)
        assert changed==subprocess.check_output([tmp/'apply'],input=ip[:256]+g)
        assert changed==g[:0x38684]+bytes.fromhex('02e6')+g[0x38686:]
        pkts={0:mh.pack(root,g,0),2:mh.pack(root,changed,2)}
        for tag,driver in drivers.items():
            print('Driver',tag,hashlib.sha256(driver).hexdigest())
            for n in [0,2]:
                data=mh.run_driver(driver,pkts[n],n)
                mh.output(tmp,data,n)
                for group in ['7','10','0','1']:
                    sys.stdout.flush()
                    subprocess.run([tmp/'replay',str(n),group],input=data,check=True)
if __name__=='__main__':
    if not __debug__:raise SystemExit('Assertions required')
    main()
