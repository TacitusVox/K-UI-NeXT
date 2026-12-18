#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test MagForce US under missed or delayed controller polling.
Usage: PYTHONPATH=$SOURCE/tests python3 -B timing.py US.bin PAL.bin BASE/native-worker.elf R2/native-worker.elf R3
R3 is a build dir containing stage.elf and native-worker.elf. Inputs are read only.
"""
from pathlib import Path
import sys, struct, hashlib, random, zlib
from collections import deque
from contextlib import redirect_stdout
import io
assert len(sys.argv)==6
candidate = Path(sys.argv.pop())
assert __debug__
with redirect_stdout(io.StringIO()):
    import trial as t
import sh4_mini
us=t.us
assert zlib.crc32(us)==0xFF1143D5
proposed=bytearray(us)
for at,old,new in ((0x3875e,0xe320,0xe31e),(0x38792,0x8801,0xc8fe)):
    assert struct.unpack_from('<H',us,at)[0]==old
    struct.pack_into('<H',proposed,at,new)
proposed=bytes(proposed)
def verify_handoff(proposed):
    stage=(candidate/'stage.bin').read_bytes()
    mod=(candidate/'retail-toy-test-105.kui').read_bytes()
    assert mod.count(stage)==1
    sym=sh4_mini.Machine.symbols(candidate/'stage.elf')
    tab=sym['_kui_game_port_split_profiles']
    rows=[tab+44*i for i in range(9) if struct.unpack_from('<II',stage,tab-0x8ce00000+44*i+12)==(len(us),zlib.crc32(us))]
    assert len(rows)==1
    assert all(struct.unpack_from('<II',stage,tab-0x8ce00000+44*i+12)!=(len(t.eu),zlib.crc32(t.eu)) for i in range(9))
    for mode in ['ok','null','crc','length','word1','word2','europe']:
        original=t.eu if mode=='europe' else us
        m=sh4_mini.Machine()
        r=m.map(0x8c000000,bytes(0x1000000))
        r[0xe00000:0xe00000+len(stage)]=stage
        r[0x10000:0x10000+len(original)]=original
        m.write(sym['_native_port_split_profile'],0 if mode=='null' else rows[0],4)
        m.write(sym['_boot_crc'],zlib.crc32(original)^(mode=='crc'),4)
        m.write(sym['_exec_bytes'],len(original)-2*(mode=='length'),4)
        if mode.startswith('word'):r[0x4875e if mode=='word1' else 0x48792]^=1
        before=bytes(r[0x10000:0x10000+len(original)])
        m.call(sym['_kui_native_vga_handoff'],stack=0x8c00f300,limit=10000)
        after=bytes(r[0x10000:0x10000+len(original)])
        if mode=='ok':
            assert after==proposed
            proposed=after
        else:assert after==before
    print('PASS linked reader',mod[40:52].decode(),hashlib.sha256(mod).hexdigest(),'two planned edits, six refusals including forced US profile on Europe')
    return proposed
proposed=verify_handoff(proposed)
candidate_elf=str(candidate/'native-worker.elf')
def open_game(version):
    m,s=t.init(candidate_elf if version=='R3' else (t.new if version=='R2' else t.old),proposed if version=='R3' else us,us)
    t.start(m)
    return m,s
def heartbeat(m,s):
    # Actual linked consumer and stack check. No CD music requested.
    m.game_stores.clear()
    m.call(m.sym['_kui_toy_cdda_consumer_heartbeat'],stack=s,limit=20000)
    return list(m.game_stores)
for version in ['stock','R2','R3']:
    overlaps=[]
    for delay in [0,1,3,10,18,19,20,50]:
        m,s=open_game(version)
        writes=[]
        for i in range(50):
            if i>=delay:writes.extend(heartbeat(m,s))
            idx=t.effect(m)
            assert idx>=12
        expected=[(t.flags+30,1,1),(t.flags+31,1,1)] if version=='R2' and delay==0 else []
        assert writes==expected,(writes,expected)
        hit=sum(port>=62 for port in m.plays)
        assert hit==(0 if expected or version=='R3' else 2)
        overlaps.append(hit)
    print('PASS',version,'50 completed one-shots, delays 0 1 3 10 18 19 20 50, collisions',*overlaps)
for version in ['R2','R3']:
    m,s=open_game(version); heartbeat(m,s)
    def high_demand(limit):
        active=deque()
        before=len(m.plays)
        for i in range(60):
            if len(active)==limit:
                idx=active.popleft();m.positions[idx]=0
            idx=t.effect(m)
            assert idx>=12 and idx not in active
            m.positions[idx]=i+1;active.append(idx)
            if i % 3 == 0:heartbeat(m,s)
        assert len(set(active))==limit
        assert sum(port>=62 for port in m.plays[before:])==(0 if limit<=18 else 3*(limit-18))
        assert limit!=20 or t.effect(m)==-1
    for limit in range(1,21):
        m,s=open_game(version);heartbeat(m,s)
        high_demand(limit)
    print('PASS',version,'occupancy 1..20, no active eviction, 21st refused')
    m,s=open_game(version)
    for cycle in range(5):
        if cycle:m.opens.clear();t.start(m)
        if cycle%2==0:heartbeat(m,s)
        for i in range(32):
            assert t.effect(m)>=12
            heartbeat(m,s)
        assert sum(port>=62 for port in m.plays)==(2 if cycle%2 and version=='R2' else 0)
    print('PASS',version,'five sound reinitializations with alternating delayed controller')
# Probe the second pass on arbitrary status bytes. No active effect may be stolen.
m,s=open_game('R3')
for j in range(12,30):
    m.write(t.flags+j,1,1)
    m.positions[j]=j
m.write(t.flags+31,2,1)
for state in range(256):
    m.write(t.flags+30,state,1)
    m.positions[30]=0
    got=m.call(0x8c04875c,stack=t.gstack)
    assert got==(30 if state<2 else 0xffffffff),(state,got)
    m.write(t.flags+30,state,1);m.positions[30]=1
    got=m.call(0x8c04875c,stack=t.gstack)
    assert got==0xffffffff,(state,got)
print('PASS R3, every flag value with both idle and busy position, 512 checks')
# Random active lifetimes, using the game's release routine at the end of
# some effects. Other effects simply run out and keep their flag.
rng=random.Random(1762)
m,s=open_game('R3')
active=[];mixed=0
for i in range(2048):
    for slot,until in list(active):
        if until<=i:
            m.positions[slot]=0
            if rng.randrange(2):
                m.call(0x8c0488ac,slot,stack=t.gstack)
            active.remove((slot,until))
    if rng.randrange(3)==0:assert not heartbeat(m,s)
    idx=t.effect(m)
    assert idx>=12 if len(active)<20 else idx==-1
    if idx>=12:
        assert idx not in [j for j,_ in active]
        if idx>=30:
            assert all(m.positions.get(j,0) for j in range(12,30))
            mixed+=1
        m.positions[idx]=i+1
        active.append((idx,i+1+rng.randrange(38)))
print('PASS R3, 2048 requests with mixed explicit and natural stops. All',mixed,'uses of high pair needed under pressure')
for image,forced in [(t.eu,t.eu),(t.eu,us),(us,t.eu),(us,us)]:
    q,sp=t.init(candidate_elf,image,forced)
    for at in range(0,12,4):q.write(t.flags+at,0x02020202,4)
    assert not heartbeat(q,sp)
print('PASS linked worker, US, Europe and swapped digests, no slot-table writes')
