# SPDX-License-Identifier: GPL-3.0-only
"""Run the isolated scratch writer on the in-memory Rush test image at the first read."""
from pathlib import Path
import hashlib
import shutil
import subprocess
import sys
import tempfile

here=Path(__file__).resolve().parent
src=here.parent/'replay'
model=(src/'replay.py').read_text()
assert hashlib.sha256(model.encode()).hexdigest()=='758dfc30bc525c79ac1d33f6f4edaba287ef712f4ad758d21fff21854ac82fc4'

def replace(a,b):
    global model
    assert model.count(a)==1
    model=model.replace(a,b)

replace('static uint32_t executed_at,','''static unsigned probe,stores,minaddr=~0u,maxaddr;
static uint32_t executed_at,''')
replace('if(dest+n>0x4000u&&dest<0x8000u)low++;','''
        if(dest+n>0x4000u&&dest<0x8000u)low++;
        if(probe&&dest>=0x210000u&&dest<0x214000u){
            if(dest<minaddr)minaddr=dest;
            if(dest+n>maxaddr)maxaddr=dest+n;
            stores++;
        }
        if(probe&&dest>=0x4000u&&dest<0x8000u){
            if(dest<minaddr)minaddr=dest;
            if(dest+n>maxaddr)maxaddr=dest+n;
            stores++;
        }''')
replace('if(lease){',r'''
        static unsigned char low_copy[0x4000];
        if(probe&&pc==0x8c0412bcu){
            unsigned changed=0;
            for(unsigned i=0;i<sizeof(low_copy);i++)changed+=low_copy[i]!=ram[0x4000+i];
            fprintf(stderr,"  isolated scratch stores %u range [%08x,%08x) low bytes changed %u\n",
                    stores,0x8c000000u+minaddr,0x8c000000u+maxaddr,changed);
            stop=1;why="scratch location mismatch";
            if(stores==16&&!foreign&&!header){
                if(low==16&&minaddr==0x6000u&&maxaddr==0x613cu&&changed)
                    why="original touches reader";
                if(!low&&minaddr==0x212000u&&maxaddr==0x21213cu&&!changed)
                    why="moved to scratch";
            }
            break;
        }
        if(lease){''')
replace('))why="first read";',r''')){
                        memcpy(low_copy,ram+0x4000,sizeof(low_copy));
                        probe=1;stop=0;
                        /* Isolated invocation of the title's own call instruction.
                         * Its callee sets up its own loop variables. Stop before
                         * the first nested call, without simulating any reads. */
                        pc=0x8c039740u;
                        continue;
                    }''')
replace("assert trace['end']=='first read'","assert trace['end']==('moved to scratch' if revised else 'original touches reader')")
with tempfile.TemporaryDirectory() as tmp:
    for f in ('run.sh','observe.py','both.flags.txt'):
        shutil.copy(src/f,tmp)
    (Path(tmp)/'replay.py').write_text(model)
    subprocess.run(['bash',Path(tmp)/'run.sh',*sys.argv[1:],'1026'],check=True)
