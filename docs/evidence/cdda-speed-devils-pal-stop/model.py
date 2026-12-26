# SPDX-License-Identifier: GPL-3.0-only
"""Speed Devils (Europe): a frame between the controller driver's shutdown and
its restart, in the linked model of tests/test_native_driver_restart.py.

  model.py BUILD PROGRAM

BUILD is the BUILD of `make -f Makefile.vmu-native-toy-suite
native-driver-restart-host-tests`; PROGRAM is the disc's 1ST_READ.BIN (CRC-32
18EB83DA), read in place. The addresses are this program's. A start with MDEN
clear does nothing here (the test's own model stops on one)."""
import sys,os,struct
from pathlib import Path
R=Path(__file__).resolve().parents[3]
sys.path[:0]=[str(R/'tests'),str(R/'tools')]
S,F,ft=sys.argv[1],sys.argv[2],0x8C0F463A
os.environ['KUI_DRIVER_RESTART_BUILD']=S+'/driver-restart'
import test_native_driver_restart as T
T.RESTART,T.REGISTER,T.FRAME_HANDLER,T.SHUTDOWN=0x8C0F7E38,0x8C0F7D24,0x8C0F7B58,0x8C0F8324
T.DRIVER_LOG,T.IRQ_DISPATCH,T.FRAME_TIMER=0x8C109DE4,0x8C0E17DE,ft
B=S+'/driver-restart'
_o=T.Model._dma_start
def _s(m):
    if not m.mmio[T.MAPLE[0x14]]: m.mmio[T.MAPLE[0x18]]=0; return
    return _o(m)
T.Model._dma_start=_s
def new(sw=True):
    g=T.Game(B,F,sw); r=g.restart(); return g
g=new()
print('family',g.m.family,'submit',hex(g.m.submit),'consumer',hex(g.m.consumer),'call',hex(g.m.call_site))
def go(name,f):
    for sw in (False,True):
        g=new(sw); g.log=[]
        try: f(g); r='ok'
        except T.Stop as e: r='STOP code %#x at=%#x value=%#x expect=%#x result=%#x'%(e.code,e.state['at'],e.state['value'],e.state['expect'],e.state['result'])
        except AssertionError as e: r='ASSERT '+str(e)
        st=g.state(); print(name,'fix S' if sw else 'without',r,'sub',st['submitted'],'comp',st['completed'],'pend',st['pending'],'restarts',st['restarts'],'gates',g.m.gates[-3:],'mden',g.m.mmio[T.MAPLE[0x14]],'timer',hex(g.m.frame_timer or 0),'log',g.log)
go('ordinary x8',lambda g:[g.ordinary() for _ in range(8)])
def idle_gap(g):
    for _ in range(3): g.ordinary()
    g.shutdown(); g.log.append(('after shutdown mden',g.m.mmio[T.MAPLE[0x14]]))
    g.frame(); g.log.append('one frame survived'); g.frame(); g.log.append('second frame survived'); g.restart(); g.ordinary(); g.ordinary()
go('idle, shutdown, frames',idle_gap)
def busy_gap(g):
    for _ in range(3): g.ordinary()
    g.frame(); g.shutdown(); g.frame()
go('busy, shutdown, frame',busy_gap)
def nogap(g):
    for _ in range(3): g.ordinary()
    g.shutdown(); g.restart(); g.ordinary(); g.ordinary()
go('idle, shutdown, restart',nogap)

def busy_long(g):
    for _ in range(3): g.ordinary()
    g.frame(); g.shutdown(); g.frame(); g.frame(); g.restart(); g.ordinary(); g.ordinary()
go('busy, shutdown, 2 frames, restart',busy_long)
def five(g):
    for _ in range(5):
        g.ordinary(); g.shutdown(); g.frame(); g.frame(); g.restart(); g.ordinary()
go('five idle mode changes',five)
