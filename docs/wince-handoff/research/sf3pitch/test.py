# SPDX-License-Identifier: GPL-3.0-only
"""Offline fixture for the guarded US-only, no-extra-storage latch prototype."""
from pathlib import Path as P
import struct,hashlib,zlib,subprocess,sys,tempfile
from sh4_mini import Machine
if not __debug__:raise RuntimeError('Assertions required')
if len(sys.argv)!=3:raise SystemExit('Usage: test.py PRIVATE_EXE SURFER2_OVERLAY')
scratch=tempfile.TemporaryDirectory()
D=P(scratch.name)
b=P(sys.argv[1]).read_bytes();x=bytearray(b)
assert hashlib.sha256(b).hexdigest()=='763d1734ad15a798458c62a4d99e41850c0dde2551b34ec72944891b2c5ec1cc'
for f,old,new,page in struct.iter_unpack('<III2048s',P(sys.argv[2]).read_bytes()):
    i=(f-483548)*2048
    if 0<=i<len(b):
        assert zlib.crc32(b[i:i+2048])==old and zlib.crc32(page)==new
        x[i:i+2048]=page
assert hashlib.sha256(x).hexdigest()=='3d77b25327e79f90a563c89f42246a4cb3053057f2934e3355c02c3276286572'
subprocess.run(['sh-elf-as','-little','-isa=sh4',str(P(__file__).resolve().with_name('latch.s')),'-o',str(D/'latch.o')],check=True)
subprocess.run(['sh-elf-objcopy','-O','binary',str(D/'latch.o'),str(D/'latch.bin')],check=True)
z=(D/'latch.bin').read_bytes();y=x.copy();v=0x10c00;l=0x98328
assert x[0x98648-v:0x98658-v]==z[0x98648-l:0x98658-l]
for i,j in [(0x9832a,0x98334),(0x98494,0x98504)]:
    assert y[i-v:j-v]==b[i-v:j-v]
    y[i-v:j-v]=z[i-l:j-l]
assert y[0x98504-v:]==x[0x98504-v:]
stack,wrapper,ds,out,vt,method=0x200000,0x2225e0,0x4e29d8,0x220000,0x1c21240,0x1c22cb0
class VM(Machine):
 def __init__(self,image):
    super().__init__();self.map(0x11000,image[1024:0x9ec00]);self.map(stack-256,bytes(256));self.slots=self.map(wrapper,bytes(44*8));self.map(ds,bytes(320));self.map(out,bytes(4));self.map(vt,bytes(20));self.write(ds,vt,4);self.write(vt+16,method,4)
 def step(self):
    p=self.pc
    if p==method:
        self.calls.append('play');a,b,c=self.r[4:7];assert (a,b,c)==(ds,stack-24,stack-20)
        if not self.err:self.write(b,self.pos,4);self.write(c,0x5080,4)
        self.r[0]=self.err;self.pc=self.pr
    elif p==0x48188:
        self.calls.append((self.r[4],self.r[5]));self.r[0]=self.r[4]//self.r[5];self.pc=self.pr
    elif p==0x984d4 and self.read(p,2)==0x481e:
        self.gbr=self.r[8];self.pc+=2
    elif p in (0x984d6,0x984da) and self.read(p,2)>>8==0xc4:
        self.r[0]=self.read(self.gbr+(self.read(p,2)&255),1);self.pc+=2
    else:super().step()
 def run(self,i,active,has_ds,err,play,gap,minimum,bits=16,channels=2):
    w=wrapper+44*i
    self.calls=[];self.err=err;self.pos=play;self.write(w,active,4);self.write(w+4,ds if has_ds else 0,4);self.write(w+22,bits,2);self.write(w+26,minimum,2);self.write(w+32,channels,4);self.write(ds+116,(play+gap)&65535,4);self.write(out,0xffffeeee,4)
    status=self.call(0x98494,w,0,out,stack=stack,limit=150)
    return status,self.read(out,4),self.calls
old,new=VM(x),VM(y)
for i in range(8):
 w=wrapper+44*i
 for cb in (0,1,0x7fff,0x8181,0xffff):
    for m in (old,new):
        m.slots[:]=bytes([0x55])*352;m.r[1]=w+24;m.r[4]=stack-16;m.write(m.r[4],cb,2);m.pc=0x9832a
        for _ in range(5):m.step()
        assert m.pc==0x98334 and m.read(w+24,2)==cb
    assert new.read(w+26,2)==0x3100
    new.write(w+26,0x5555,2);assert new.slots==old.slots
print('PASS all eight aligned wrapper slots, cbSize and sentinel, no adjacent writes')
n=0
for i in range(8):
 for active,hd,err in [(0,1,0),(1,0,0),(1,1,0x88780032),(1,1,0)]:
    for play in (0,64,0x1234,0xff80,65535):
     for gap in (0,64,512,2048,4096,11072,12288,16384,65535):
      for minimum in (0x3100,2048,64):
        args=(i,active,hd,err,play,gap,minimum)
        a=old.run(*args);c=new.run(*args)
        assert a==c,(args,a,c)
        expected=minimum if a[0] or not gap else min(minimum,gap)
        assert new.read(wrapper+i*44+26,2)==expected,(args,a,expected)
        n+=1
print('PASS',n,'comparisons against original routine including errors, wraps, unchanged calls and returned position')
