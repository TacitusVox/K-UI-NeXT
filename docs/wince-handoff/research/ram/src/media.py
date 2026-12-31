# SPDX-License-Identifier: GPL-3.0-only
"""In-memory disc read overlay. Never writes an input CHD."""
import sys,zlib,struct,json,os
from pathlib import Path as P
from family import stream,compile_plan,sectorize,sha
from scan_quartz import inventory
from chd_reader import Disc
key,disc,amt=sys.argv[1:4];amt=int(amt);assert __debug__ and key in ('evo','taxi') and amt in (0,64,192,320,384,448,512,640,896,960,1024)
ref={'evo':'782a5d7b737db549000a9eb3f6b00136a1e65391f89d9adc7018bf7efd2339f5','taxi':'79974e5ffa0c3bb511634b08b3f0106922fc338adb7e44c697def43cf5f9c51f'}[key]
with Disc(P(disc)) as d:
 files={};inventory(d.read,files)
 bl,bn=files['/0WINCEOS.BIN'];boot=d.read(bl,bn)
 q,qn=files['/WINCE/QUARTZ.DLL'];raw=d.read(q,qn)
 expected,edits,_=compile_plan(raw,*stream(d,files))
 toc=lambda i:i-0x8c010000+2048
 word=lambda x:struct.unpack_from('<I',boot,x)[0]
 hdr=toc(word(2048+68));assert word(hdr+28)==0x8cfd0000
 def sectors(b):
    return b''.join(struct.pack('<III2048s',bl+150+i//2048,zlib.crc32(boot[i:i+2048]),zlib.crc32(b[i:i+2048]),b[i:i+2048]) for i in range(0,len(boot),2048) if boot[i:i+2048]!=b[i:i+2048])
 new=bytearray(boot)
 if key=='taxi':
    table=hdr+84
    t,=[t for t in range(table,table+32*word(hdr+16),32)if boot[toc(word(t+16)):toc(word(t+16))+11].lower()==b'quartz.dll\0']
    text=toc(word(toc(word(t+24))+12))
    for off,n in edits:
        at=text+off-1024
        assert new[at:at+n]==raw[off:off+n]
        new[at:at+n]=expected[off:off+n]
    fix=sectors(new);external=b''
 else:
    fix=external=sectorize(q,raw,expected)
 assert sha(fix)==ref,(sha(fix),ref)
 top=0x8cfd0000-amt*1024
 struct.pack_into('<I',new,hdr+28,top)
 combined=external+sectors(new)
 assert len(combined)-len(fix)==2060*int(amt>0)
 P('local.bin').write_bytes(combined)
 P('media.json').write_text(json.dumps(dict(game=key,kib=amt,header=hex(hdr+0x8c010000-2048),
    top=top,quartz=ref,combined=sha(combined),boot=sha(boot),expected=sha(new),
    tracks=[(i+1,a+150,b+150)for i,(a,b,off,k) in enumerate(d.tracks)if k=='AUDIO' and a>=45000]),indent=2))
