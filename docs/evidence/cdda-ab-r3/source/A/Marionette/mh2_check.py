#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host reproduction for the T2204M V1.004 CD music profile.

python3 -B mh2_check.py READER_CHECKOUT 1ST_READ.BIN IP.BIN MANATEE_207.DRV [MANATEE_205.DRV]
Requires cc, Unicorn 2.1.4 and Capstone 5.0.9. All four inputs are the
owner's original files. No game or sound data is written to disk.
The game runs only its sound initializer, split call, command packer and
port-opening loop. The output harness models two minutes of card data,
chip clock and play after the driver processes the game's packed records.
"""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import zlib

APPLY = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "kui/game_port_split.h"
static uint8_t game[1650382], ip[256];
int main(void) {
    assert(fread(ip,1,sizeof ip,stdin) == sizeof ip);
    assert(fread(game,1,sizeof game,stdin) == sizeof game);
    const struct kui_game_vga_profile *p = kui_game_port_split_candidate(ip,sizeof game,0x0c19faeau);
    assert(p && p->count == 1 && kui_game_port_split_expected(p,game,sizeof game));
    assert(kui_game_port_split_apply(p,game,sizeof game,0x0c19faeau));
    assert(fwrite(game,1,sizeof game,stdout) == sizeof game);
    return 0;
}
"""
# The passive reader's reported image word is the first four bytes of its
# program SHA-256. No Toy Commander game table should be read or written.
STUB = r"""
#include <stdint.h>
#include <stdlib.h>
uint32_t kui_vmu_native_passive_image_word(void) { return 0x0c092645u; }
uint32_t kui_toy_cdda_output_test_game_read(uint32_t a, unsigned n) {
    (void)a; (void)n; abort();
}
void kui_toy_cdda_output_test_game_write(uint32_t a, uint32_t v, unsigned n) {
    (void)a; (void)v; (void)n; abort();
}
"""
def identity(path, valid):
    data = path.read_bytes()
    sha = hashlib.sha256(data).hexdigest()
    assert sha in valid, (path.name,sha)
    print(path.name,sha)
    return data

def build(root, tmp):
    flags = ['cc','-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-Wpedantic',
             '-fno-pie','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all',
             '-Iinclude','-Isrc/loader']
    subprocess.run(flags + ['-x','c','-','-o',tmp/'apply'], cwd=root, input=APPLY.encode(),check=True)
    macros = 'OUTPUT VOLUME ADPCM SPARE AUDIO64 RETURN LEND RESERVE OUTPUT_HOST_TEST'.split()
    subprocess.run(flags + ['-DKUI_TOY_CDDA_'+name+'=1' for name in macros] +
                   ['tests/test_toy_cdda_output_drivers.c','src/loader/toy_cdda_output.c',
                    '-x','c','-','-o',tmp/'out'], cwd=root, input=STUB.encode(),check=True)
    for name in ('library_run.py','model.py','programs.py'):
        target = 'docs/evidence/cdda-stream-ports-2026-12-12/'+name
        code = (root/target).read_bytes() if (root/target).exists() else subprocess.check_output(
            ['git','show','HEAD:'+target], cwd=root)
        (tmp/name).write_bytes(code)
    sys.path[:0] = [str(tmp),str(root/'tools')]

def pack(root, program, streams):
    from library_run import Session, STACK
    s = Session(str(root), program, dict(site=0x8c048682,engine='mh2',lib_init=0x8c19c884))
    # The game's kernel tables predate the sound initializer. Model
    # these with empty tables, as in the original port-split study.
    s.cells = [0x8c19fcd8,0x8c1a2578]
    state = s.boot(0)
    calls = s.run(state,0x8c048682,until=(0x8c04868c,))
    assert len(calls)==1
    entry,midi,fx,st,_,rc = calls[0]
    assert (entry,midi,fx,st,rc) == (0x8c19b3e8,8,32,streams,0)
    context = state.read(0x8c1a27e0,4)
    assert state.read(context+24,4) == 2
    queue = state.read(context+16,4)
    board = state.read(context+8,4)
    packets=[]
    for ix, expected in enumerate(((48,8,8),(8,32,streams))):
        assert state.call(0x8c19c6e4,queue+ix*32,stack=STACK)==0
        packet = bytes(state.read(board+ix*16+i,1) for i in range(16))
        assert packet[0] == 0x8d and tuple(packet[2:5])==expected
        packets.append(packet)
    assert state.read(context+24,4) == 0
    calls = s.run(state,0x8c04868c,until=(0x8c0486e0,))
    handles=[state.read(0x8c3512d0+44*i+12,4) for i in range(32)]
    answers=[c[-1] for c in calls if c[0]==0x8c19a630]
    assert answers == [0]*32 and len(set(handles))==32 and min(handles)>0
    print('SH4 PASS game initializer and command packing',
          [tuple(p[2:5]) for p in packets], '32 of 32 one-shot handles opened')
    return packets

def run_driver(driver,packets,streams):
    import manatee_read as arm
    model = arm.Run(driver[32:])
    assert model.go(0,3000000) and not model.fault
    model.phase='timer'
    mu=model.mu
    def tick():
        for _ in range(100):
            new=model.interrupt(2)
            assert model.go(mu.reg_read(arm.UC_ARM_REG_PC),4000 if new else 2000) and not model.fault
            if new: return
        raise AssertionError('timer masked')
    for pkt in packets:
        mu.mem_write(0x12200,pkt)
        mu.mem_write(0x12400,b'\x01')
        for i in range(100):
            tick()
            if not mu.mem_read(0x12400,1)[0] and not mu.mem_read(0x12200,1)[0]:
                break
        else: raise AssertionError('split not processed')
    mark=len(model.chip_writes)
    for _ in range(882):
        tick()
    assert not any(a<0x2000 for _,a,_ in model.chip_writes[mark:])
    assert not any(0x16000<=a<0x18000 for a in model.touched['timer'])
    cfg=tuple(mu.mem_read(0x12060,3))
    assert cfg == (32-streams,32,streams)
    assert model.word(0x12068)==0x800000+128*(64-streams)
    if streams:
        assert all(not (model.word(a)&1) for a in [0x13800,0x13840])
    print('ARM PASS split',cfg,'stream base %08x'%model.word(0x12068),
          'no slot writes in the next 882 timer interrupts, ring untouched')
    return bytes(mu.mem_read(0,0x18000))

def output(tmp,mem,streams):
    data=subprocess.check_output([tmp/'out','0x12418','0','0x16000','62','63'],input=mem)
    result=dict(token.split('=') for token in data.decode().split())
    assert result['family']=='1' and result['channels']=='62,63'
    if streams:
        assert result['phase']=='2' and result['why']=='0'
        assert result['key_ons']=='2' and result['keys']=='1'
        assert result['ring']=='16000' and int(result['looks'])>6000
        assert all(result[name]=='0' for name in ['faults','timeouts','underruns','restarts','takes','clock_faults'])
    else:
        assert (result['why'],result['detail'],result['key_ons'],result['ring_stores'])==('4','1','0','0')
    print('C output PASS',data.decode().strip())

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for n in ('checkout','boot','ip'): parser.add_argument(n,type=Path)
    parser.add_argument('driver',type=Path,nargs='+')
    options=parser.parse_args()
    root=options.checkout.resolve()
    game=identity(options.boot,{'4526090cb90840370518beb404fe1ec45c6aa20ef0247c46134573a595a969bf'})
    ip=identity(options.ip,{'e976189aea20aefe3fa032db2d62a927bcfabf81239f0ebc1f5f09eab4cff648'})
    assert zlib.crc32(game)==0xc19faea
    os.environ['ASAN_OPTIONS']='detect_leaks=0'
    with TemporaryDirectory() as d:
        tmp=Path(d)
        build(root,tmp)
        changed=subprocess.check_output([tmp/'apply'],input=ip[:256]+game)
        assert game[0x38684:0x38686]==bytes.fromhex('00e6')
        assert changed==game[:0x38684]+bytes.fromhex('02e6')+game[0x38686:]
        packets={0:pack(root,game,0),2:pack(root,changed,2)}
        for path in options.driver:
            driver=identity(path,{'509589f6b96de2103dc4ba1c6196f636b37450f961d92dcdd947af04f87e4c56',
                                  '3f6aabe1fc731f4b936b96e74ff25f36a1c6fe5235dde35bce01a15125b4bb5b'})
            for streams in packets: output(tmp,run_driver(driver,packets[streams],streams),streams)
    print('PASS modeled initialization, driver processing and two minutes of simulated output. Hardware pending.')
if __name__=='__main__':
    if not __debug__: raise SystemExit('Use Python with assertions enabled')
    main()
