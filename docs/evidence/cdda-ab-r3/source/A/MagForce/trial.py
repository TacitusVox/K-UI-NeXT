# SPDX-License-Identifier: GPL-3.0-only
"""Run the original US MagForce allocator and the linked output slots logic.
Usage: PYTHONPATH=tests python3 -B trial.py US.bin PAL.bin baseline-worker.elf trial-worker.elf
The original game assets and the modeled position read are private test inputs.
The script checks control flow only. No game code, samples or driver bytes are written.
"""
import hashlib, sys, struct
from pathlib import Path
from sh4_mini import Machine
import test_toy_cdda_slots_linked as lib

us,eu,old,new=sys.argv[1:]
us=Path(us).read_bytes();eu=Path(eu).read_bytes()
assert hashlib.sha256(us).hexdigest()=='8daa659f15e1ad90bee424211cefc47bb7e4eda710ab7b74a4ab8f590e391ea3'
assert hashlib.sha256(eu).hexdigest()=='afaae83a2631ee61fa0b157373d8094eeeb3f9dfe99fcf661edb7c325c6f3a0c'
flags=0x8c1ff0d8
tables=0x8c210000
gstack=0x8c300000
class Worker(lib.Worker):
    def write(self,a,v,w):
        if 0x8c1ff000<=a<0x8c200000:self.game_stores.append((a,v,w))
        return super().write(a,v,w)
    def step(self):
        # Model the Audio64 driver responses and the game clock only.
        pc=self.pc
        if pc==0x8c04b588:
            idx=(self.r[4]-0x8c230000)//4
            assert 12<=idx<32
            self.write(self.r[5], self.positions.get(idx,0),4)
            self.queries.append(idx)
            self.r[0]=1
        elif pc==0x8c04a1d8:
            self.opens.append(self.r[4]);self.r[0]=1
        elif pc==0x8c049ca2:
            self.plays.append(self.r[4]);self.r[0]=1
        elif pc==0x8c0170e0:
            self.ticks+=70;self.r[0]=self.ticks
        elif pc in [0x8c04b1ec,0x8c04b1f8,0x8c04a884,0x8c04a032,0x8c04a5d4,
                    0x8c0489d8,0x8c048c2c,0x8c021a64,0x8c021a4c]:
            self.r[0]=0
        elif pc==0x8c0218c8:
            self.r[0]=0
        else:
            return super().step()
        self.pc=self.pr
lib.Worker=Worker
def init(elf, image=us, forced=None):
    m,stack=lib.machine(elf,image, hashlib.sha256(forced or image).digest())
    m.map(0x8c1f0000,bytes(0x120000))
    m.ticks=0;m.positions={};m.queries=[];m.opens=[];m.plays=[]
    m.write(0x8c1ff050,tables,4)
    for i in range(42):
        for o,v in [(0,0x10000),(4,0x20000),(8,16),(12,1000),(16,22050)]:
            m.write(tables+i*36+o,v,4)
    m.write(0x8c0633f0,1,4);m.write(0x8c1ff52c,0x8c220000,4);m.write(0x8c2200e8,0x10000,4)
    return m,stack

def start(m):
    m.pc=0x8c048336;m.r[15]=gstack
    for _ in range(20000):
        if m.pc==0x8c048480:break
        m.step()
    else:raise AssertionError('no completion')
    assert m.bytes_at(flags,32)==b'\2'*12+bytes(20),m.bytes_at(flags,32)
    assert m.opens==[c for i in range(12) for c in (i,i+32)]
    m.opens=[];m.plays=[]
def effect(m):
    idx=m.call(0x8c0487e8,0xffffffff,stack=gstack)
    if idx==0xffffffff:return -1
    assert 12<=idx<32 and not m.positions.get(idx,0)
    m.call(0x8c048de0,idx,22050,65536,0,stack=gstack)
    m.call(0x8c048e20,idx,3,0,stack=gstack)
    assert m.opens[-2:]==[idx,idx+32] and m.plays[-2:]==[idx,idx+32]
    assert m.read(flags+idx,1)==1
    return idx

