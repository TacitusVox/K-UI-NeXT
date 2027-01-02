#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which CD driver requests the programs of an unpacked Windows CE disc send (static reading).

A control code counts when a PC-relative mov.l puts it in r5 (DeviceIoControl's second
argument) and a call to DeviceIoControl, through its import slot or the program's thunk,
follows within 24 instructions. PLAY marks CD audio play requests, TRAY the three codes that
lead to the refused command 26. "unresolved" lists codes of the same programs without such a
call in reach. Codes: docs/evidence/wince-cd-audio-requests-2026-12-25.md.

Programs are the disc's .EXE, .DLL and .DRV files and the modules in 0WINCEOS.BIN, which
must be in the directory. Private inputs: only names, addresses and codes are printed.
Usage: wince_cd_audio_requests.py DISC_DIRECTORY ..."""
import glob
import os
import struct
import sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from armada_ce_rom_audit import ROMInventory
from pathlib import Path
PLAY={0x25020,0x24014,0x24018}; TRAY={0x24808,0x2501c,0x2d4808}
CODES={0x24000,0x24004,0x24008,0x2400c,0x24010,0x24014,0x24018,0x24028,0x24800,0x24808,0x24c04,0x25000,0x25008,0x2501c,0x25020,0x25034,0x25038,0x2503c,0x25040,0x2d00c,0x2d4800,0x2d4808}
u16=lambda b,o:struct.unpack_from('<H',b,o)[0]; u32=lambda b,o:struct.unpack_from('<I',b,o)[0]
def pe(d):
    if d[:2]!=b'MZ' or len(d)<0x40: return None
    p=u32(d,0x3c)
    if p+0x80>len(d) or d[p:p+4]!=b'PE\0\0': return None
    o=u16(d,p+20); base=u32(d,p+24+28); imp=u32(d,p+24+104)
    S=[]
    for i in range(u16(d,p+6)):
        q=p+24+o+40*i; S.append((u32(d,q+12),d[u32(d,q+20):u32(d,q+20)+u32(d,q+16)],u32(d,q+36)))
    return u16(d,p+4),base,imp,S
def at(S,rva):
    for va,b,_ in S:
        if va<=rva<va+len(b): return b,rva-va
def slot(S,imp):
    """RVA of DeviceIoControl's import slot (coredll ordinal 179 or its name)"""
    if not imp: return None
    i=imp; out=None
    while True:
        r=at(S,i)
        if not r or r[1]+20>len(r[0]): return out
        b,o=r; ilt,_,_,nm,iat=struct.unpack_from('<5I',b,o)
        if not nm: return out
        n=at(S,nm); name=n[0][n[1]:n[1]+32].split(b'\0')[0].lower() if n else b''
        if name.startswith(b'coredll'):
            k=0
            while True:
                r=at(S,(ilt or iat)+4*k)
                if not r or r[1]+4>len(r[0]): break
                v=u32(*r)
                if not v: break
                if v&0x80000000:
                    if v&0xffff==179: out=iat+4*k
                else:
                    h=at(S,v)
                    if h and h[0][h[1]+2:h[1]+18].split(b'\0')[0]==b'DeviceIoControl': out=iat+4*k
                k+=1
        i+=20
def scan(text,va,base,iat):
    n=len(text)&~1; W=struct.unpack('<%dH'%(n//2),text[:n])
    def lit(i):
        a=((va+2*i+4)&~3)+(W[i]&0xff)*4-va
        return u32(text,a) if a+4<=len(text) else None
    target=base+iat if iat else None; thunks=set()
    if target:
        for i in range(len(W)-3):
            if W[i]>>12==0xd and lit(i)==target and any(W[j]&0xf0ff==0x402b for j in range(i+1,i+4)): thunks.add(va+2*i)
    hits=[]; other=[]
    for i,w in enumerate(W):
        if w>>12!=0xd: continue
        v=lit(i)
        if v not in CODES: continue
        reg=(w>>8)&15; called=None
        vals={}
        for j in range(max(0,i-24),min(len(W),i+24)):
            x=W[j]
            if x>>12==0xd: vals[(x>>8)&15]=lit(j)
            elif x&0xf00f==0x6002: 
                m=(x>>4)&15
                if vals.get(m)==target and target: vals[(x>>8)&15]='IAT'
            elif x&0xf00f==0x6003: vals[(x>>8)&15]=vals.get((x>>4)&15)
            if j<=i-0 : continue
            t=None
            if x&0xf0ff==0x400b:
                t=vals.get((x>>8)&15)
                if t=='IAT' or (isinstance(t,int) and t-base in thunks): called=True
                break_=True
            elif x>>12==0xb:
                d=x&0xfff; d=d-4096 if d&2048 else d
                if va+2*j+4+2*d in thunks: called=True
            elif x&0xf0ff==0x0003 and isinstance(vals.get((x>>8)&15),int):
                if (va+2*j+4+vals[(x>>8)&15])&0xffffffff in thunks: called=True
            if called: break
        (hits if called else other).append((v,reg,va+2*i))
    return hits,other,len(thunks)
def programs(base):
    for p in sorted(glob.glob(base+'/**/*',recursive=True)):
        if p.upper().endswith(('.EXE','.DLL','.DRV')):
            r=pe(open(p,'rb').read())
            if r and 0x1a2<=r[0]<=0x1a8: yield os.path.relpath(p,base),r[1],r[3],slot(r[3],r[2])
def rom_programs(rom):
    for name,m in rom.modules.items():
        if not name.endswith('.exe') and not name.endswith('.dll') and not name.endswith('.drv'): continue
        S=[(s['rva'],rom.address_read(s['data_address'],s['stored_bytes']),0x20 if k==0 else 0) for k,s in enumerate(m['sections'])]
        iat=None
        for d in rom.imports(m):
            if d['dll'].lower()=='coredll.dll':
                for s in d['symbols']:
                    if s.get('ordinal')==179 or s.get('name')=='DeviceIoControl': iat=s['iat_rva']
        yield 'ROM:'+name,m['nominal_virtual_base'],S,iat
def rom_open(path):
    try: return ROMInventory(Path(path))
    except Exception:
        from wince_cdda_worms_kernels import inventory
        return inventory(Path(path),open(path,'rb').read())
def study(base):
    out={}
    src=list(programs(base)); rom=rom_open(base+'/0WINCEOS.BIN'); src+=list(rom_programs(rom))
    for n,b,S,iat in src:
        h=[];o=[];th=0
        for k,(va,t,fl) in enumerate(S):
            if fl&0x20:
                a,c,x=scan(t,va,b,iat); h+=a;o+=c;th+=x
        out[n]=dict(ioctl=bool(iat),thunks=th,hits=h,other=o)
    return out
if __name__=='__main__':
    for b in sys.argv[1:]:
        r=study(b); print('==',os.path.basename(b),len(r),'programs,',sum(v['ioctl'] for v in r.values()),'import DeviceIoControl')
        for f,v in r.items():
            if f.lower().endswith(('wsegacd.dll','cemon.exe','ddraw.dll','gwes.exe','maple.dll')): continue
            h=sorted({hex(x[0]) for x in v['hits']}); o=sorted({(hex(x[0]),'r%d'%x[1]) for x in v['other'] if v['ioctl'] or x[1]==5})
            if h or (o and v['ioctl']): print('   ',f,'PLAY' if {x[0] for x in v['hits']}&PLAY else '','TRAY' if {x[0] for x in v['hits']}&TRAY else '',h,'| unresolved',o,'thunks',v['thunks'])
            elif o: print('   ',f,'(no import) r5',o)
