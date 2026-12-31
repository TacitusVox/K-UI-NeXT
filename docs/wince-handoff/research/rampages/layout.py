#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify fixed executable sizes and CE page-count instructions on local images.
Needs the K-UI tools directory and the production Quartz qvu1 directory on PYTHONPATH.
Only reads disc metadata and boot/application files. No extracted files are retained.
"""
import hashlib,json,struct,sys,tempfile
from pathlib import Path
from chd_reader import Disc
from scan_quartz import inventory
from armada_pe_audio_audit import PE
from armada_ce_rom_audit import ROMInventory

IDENTITIES = {
    '76e49e9f4cb78c7e1bee46a2990a4ca9bcbff8e19012f2b00b29845c956c89c3':
    ('evo','/DC.EXE','0ee395402d7ba67c7cbba2b9125b25a292c406ba20860005dac74a5b3a748c43'),
    '1b480b32bcb38f47a130e9386672538da741b5124d7f5efd4403cc9e2cfa2835':
    ('taxi','/TAXI_DREAMCAST.EXE','0f43ed31051d856a2dac0b49e78c866939bfed66dda8eba15b7079057e8a2cfd')
}


def inspect(path):
    with Disc(path) as d:
        files={}
        inventory(d.read,files)
        boot=d.read(*files['/0WINCEOS.BIN'])
        digest=hashlib.sha256(boot).hexdigest()
        game,name,expected=IDENTITIES[digest]
        exe=d.read(*files[name])
        assert hashlib.sha256(exe).hexdigest()==expected
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)/'image'
        p.write_bytes(boot)
        r=ROMInventory(p)
        p.write_bytes(exe)
        pe=PE(p)
        core={x['ordinal']:x for x in r.exports(r.modules['coredll.dll'])}
        gm=core[88]
        assert gm['name']=='GlobalMemoryStatus' and gm['rom_storage_address']==0x8c0394b4
        assert hashlib.sha256(r.address_read(0x8c0394d2,0x34)).hexdigest()=='badfc8f747c8f30383f239ad86d685470e54f56de2682207b18b10ed77397762'
        assert struct.unpack('<H',r.address_read(0x8c03956c,2))[0]==0x5b10
        assert struct.unpack('<H',r.address_read(0x8c039570,2))[0]==0x5b2c
        ddhal=r.modules['ddhal.dll']
        base=ddhal['nominal_virtual_base']
        assert base==(0x1c50000 if game=='evo' else 0x1c20000)
        dll_text=ddhal['sections'][0]
        assert dll_text['data_address']==0x8c0db000 and dll_text['rva']==0x1000
        assert hashlib.sha256(r.address_read(0x8c0e1d6c,22)).hexdigest()=='79c0d2ad90be975a66d26b0ddcc155e9882df2ec6b251b4b1cab765a2e47b751'
        def romword(a):
            return struct.unpack('<I',r.address_read(a,4))[0]
        assert romword(0x8c0e1ed0)==0x40000 and romword(0x8c0e1ecc)==0x307d0
        assert romword(0x8c0e1d54)==base+0x252c8 and romword(0x8c0e1d5c)==base+0x21f4c
        assert core[1041]['name']=='malloc' and core[1041]['nominal_va']==base+0x11db80
        assert [s['iat_nominal_va'] for m in r.imports(ddhal) if m['dll'].lower()=='coredll.dll'
                for s in m['symbols'] if s['ordinal']==1041]==[romword(0x8c0e1ee8)]==[base+0x25010]
        exports={};unresolved=[]
        for mod in pe.imports():
            if mod['dll'].lower()!='coredll.dll':continue
            for x in mod['symbols']:
                n=core.get(x['ordinal'],{}).get('name') if 'ordinal' in x else x['name']
                if not n: unresolved.append(x.get('ordinal'))
                if n:exports[n]=x['iat_nominal_va']
        screened=['GlobalMemoryStatus','VirtualAlloc','GetProcAddressW','LoadLibraryW','GetSystemMemoryDivision']
        out=dict(game=game,boot_sha256=digest,executable=name,executable_sha256=expected,
                 checked_named_imports={n:n in exports for n in screened},unresolved_core_ordinals=unresolved,
                 ddhal_malloc_request_bytes=romword(0x8c0e1ed0),ddhal_malloc_site=hex(base+0x7d72),
                 application_sections={})
        for s in pe.sections:
            out['application_sections'][s['name']]=dict(start=hex(pe.image_base+s['rva']),
                raw_bytes=s['raw_bytes'],virtual_bytes=s['virtual_bytes'],
                pages=(s['virtual_bytes']+4095)//4096)
        out['total_section_pages']=sum(x['pages'] for x in out['application_sections'].values())
        if game=='taxi':
            def word(a):
                return pe.u32(pe.rva_offset(a-pe.image_base,4))
            # Reviewed load of size via r9, then LocalAlloc and area bookkeeping.
            assert word(0x137c4)==0x56740 and word(0x56740)==0x800000
            assert word(0x137dc)==0x4ede0 and word(0x4ede8)==exports['LocalAlloc']==0x5301c
            assert word(0x137f4)==0x5764c and word(0x13808)==0x575f4
            out['local_alloc_request_bytes']=word(0x56740)
        return out

if __name__=='__main__':
    if not __debug__ or len(sys.argv)<2:
        raise ValueError('Use Python assertions and supply one or more CHD paths')
    print(json.dumps([inspect(Path(f)) for f in sys.argv[1:]], indent=2))
