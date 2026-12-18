# SPDX-License-Identifier: GPL-3.0-only
"""Run the linked trial reader after resolving each owner's executable separately.
See README.md. Run inside the scratch directory prepared by run.sh.
"""
from pathlib import Path
import hashlib
import json
import os
import re
import struct
import subprocess as sp
import sys,zlib

linked=Path(sys.argv[1])
stage=(linked/'stage.bin').read_bytes()
module=(linked/'retail-native-dual.kui').read_bytes()
resident=(linked/'resident-sci.bin').read_bytes()
assert stage==module[8256:]
assert resident in stage
assert len(resident)<=0x3e80

def symbols(name):
    nm=os.getenv('SH_NM','sh-elf-nm')
    labels={}
    for line in sp.check_output([nm,'-n',linked/name],text=True).splitlines():
        if re.match(r'^[0-9a-f]+ . [^ ]+$',line):
            addr,kind,label=line.split()
            labels[label]=int(addr,16)
    return labels

sym={**symbols('resident-sci.elf'),**symbols('stage.elf')}
# Begin at the inlined call to CRC-32 immediately after sector loading.
body=sp.check_output([os.getenv('SH_OBJDUMP','sh-elf-objdump'),'-d','--disassemble=_kui_retail_stage_main',linked/'stage.elf'],text=True)
loc=int(re.findall(r'^([0-9a-f]+):.*! [0-9a-f]+ <_boot_crc>',body,re.M)[0],16)-10
row=body.split('%08x:'%loc)[1].splitlines()[:9]
assert '<_exec_bytes>' in row[0] and '<_kui_stage_crc32>' in row[2] and 'jsr' in row[6],row
sym['_crc_entry']=loc
revised='_native_rush_prepare' in sym
print('Reader revision',module[40:52].decode(),'module SHA-256',hashlib.sha256(module).hexdigest())

# Adapt the project's host integer model, leaving CPU semantics untouched.
emu=Path(sys.argv[2]).read_text()
assert hashlib.sha256(emu.encode()).hexdigest()=='fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c'
def replace(old,new):
    global emu
    assert emu.count(old)==1,old
    emu=emu.replace(old,new)

replace('p<0x0c008000u||p>=','p<0x0c004000u||p>=')
replace('static uint32_t mmio_value(uint32_t a){','''
static unsigned cable,pctra,pdtra,flash_mask,pctra_reads,pdtra_reads,config_writes;
static unsigned char config[8];
static uint32_t mmio_value(uint32_t a){
    if(a==0xff80002cu){pctra_reads++;return pctra;}
    if(a==0xff800030u){pdtra_reads++;return (pdtra&~0x300u)|(cable<<8);}
    if(a==0xa05f8000u)return 0x17fd11dbu;
    if(a==0xa05f8004u)return 0x11u;
    if(a==0xa05f689cu)return 11u;
    if(a==0xa0710000u||a==0xa0710004u)return 0;
''')
replace('if(a==0xff00001cu){*mark=0;return 0x00000909u;}', 'if(a==0xff00001cu){*mark=0;return ccr;}')
replace('static unsigned cable,','static unsigned ccr=0x909u;static unsigned cable,')
replace('if(a==0xff00001cu)', '''
        if(a>=0xa021a000u&&a<0xa021a005u){
            unsigned off=a-0xa021a000u;
            for(unsigned i=0;i<n&&off+i<5;i++){
                v|=((uint32_t)config[off+i])<<(i*8u);
                flash_mask|=1u<<(off+i);
            }
            *mark=1;return v;
        }
        if(a==0xff00001cu)''')
replace('unsigned hits=0;', '''
    memcpy(config,getenv("MODEL_FLASH"),5);
    cable=(unsigned)atoi(getenv("MODEL_CABLE"));

    f=fopen("overlay.bin","rb");
    if(!f||fread(ram+0x4000,1,0x3e90,f)!=0x3e90||
       fread(ram+0xe00000,1,0x200000,f)!=0x200000)return 9;
    fclose(f);
    memset(rt+0x4000,0,0x3e90);
    pc=0x8c001804u;
    unsigned hits=0;''')

# A write by code in the game image is distinct from a write by the
# installed worker to its own data or the low resident using its own stack.
replace('static void wr(','''
static uint32_t executed_at,lease,lease_bytes,header,foreign,first,last,low,game_end;
static void wr(''')
replace('cur_am=store_amark(op);','executed_at=at;cur_am=store_amark(op);')
replace('if(!m){++mmio_writes;return;}', '''
    if(a==0xff00001cu)ccr=v&~0x808u;
    if(a==0xff80002cu)pctra=v;
    if(a==0xff800030u)pdtra=v;
    if(a>=0xa021a000u&&a<0xa021a005u)config_writes++;
    if(!m){++mmio_writes;return;}
    if(tm&&lease&&phys(executed_at)>=0x0c010000u&&phys(executed_at)<game_end){
        uint32_t dest=p&0xffffffu;
        if(dest+n>0x4000u&&dest<0x8000u)low++;
        if(dest+n>lease-32u&&dest<lease)header++;
        if(dest+n>lease&&dest<lease+lease_bytes){
            if(!foreign++)first=executed_at;
            last=executed_at;
        }
    }
''')
before=r'''
#define VAL(x) (*(uint32_t*)(ram+((x)&0xffffffu)))
        static unsigned index,gd;
        if(pc==0x8c001804u){
            if(!index){
                index=1;pc=_crc_entry;r[15]=0x8cfef100u;pr=0;
                memset(t,0,sizeof t);
                continue;
            }
        }
        if(pc==_kui_wce_probe_fat_find){r[0]=3;t[0]=0;pc=pr;continue;}
        if(index==1&&pc==_kui_retail_bootstrap_enter){
            if(VAL(0x8c010000u)!=VAL(__retail_trampoline_start)){stop=1;why="entry";break;}
            if(VAL(0x8c0000bcu)!=_kui_retail_resident_hook){stop=1;why="vector";break;}
            fprintf(stderr,"  stage selected profiles %u %u %u %u %u, initial crc %08x\n",
                !!VAL(_native_vga_profile),!!VAL(_native_tv60_profile),!!VAL(_native_memory_fit_profile),
                !!VAL(_native_low_keep_profile),!!VAL(_native_port_split_profile),VAL(_boot_crc));
            index=2;
            memset(r,0,sizeof r);memset(t,0,sizeof t);
            r[15]=0x8c00f400u;sr=0x700000f0u;pr=0;pc=0xac010000u;
            continue;
        }
        if(index==2&&pc==0xac010000u&&VAL(0xac010000)!=VAL(__retail_trampoline_start)){
            index=3;
            fprintf(stderr,"  linked relay returned, owner SP %08x, CCR %x, instructions %llu\n",r[15],ccr,(unsigned long long)steps);
            if(r[15]!=0x8c00f400u||ccr!=0x101u){stop=1;why="CPU state";break;}
            if(VAL(_boot_crc)==0xff1143d5u){
                uint16_t range,free_test;
                memcpy(&range,ram+0x4875eu,2);
                memcpy(&free_test,ram+0x48792u,2);
                fprintf(stderr,"  MagForce allocator %04x %04x\n",range,free_test);
                if(range!=0xe31e || free_test!=0xc8fe){stop=1;why="allocator check";break;}
            }
            if(VAL(_boot_crc)==0x0c19faeau){
                uint16_t split;memcpy(&split,ram+0x48684u,2);
                fprintf(stderr,"  split %04x\n",split);
                if(split!=0xe602){stop=1;why="split missing";break;}
            }
            if(VAL(0x8c0000bcu)!=_kui_retail_resident_hook){stop=1;why="vector";break;}
            if(VAL(_native_call+8u)==0x8c039316u){
                uint16_t words[4]={0};
                memcpy(words,ram+0x394a6,2);
                memcpy(words+1,ram+0x394ac,2);
                memcpy(words+2,ram+0x395f6,2);
                memcpy(words+3,ram+0x3961c,2);
                unsigned ntsc=config[4]=='0'&&getenv("MODEL_REVISED");
                unsigned tv=ntsc&&cable!=0;
                if(words[0]!=(ntsc?0x8800u|config[2]:0x8832u)||
                   words[1]!=(ntsc?0x8830u:0x8831u)||
                   words[2]!=(tv?0x8800u:0x8801u)||words[3]!=(tv?0xed38u:0xed31u)){
                    fprintf(stderr,"  Rush RAM check failed for %s cable %u\n",config,cable);
                    stop=1;why="RAM mismatch";break;
                }
                fprintf(stderr,"  Rush RAM checks passed, flash read mask %02x, port reads %u/%u\n",
                    flash_mask,pctra_reads,pdtra_reads);
                if(config_writes||pctra){stop=1;why="flash or port change";break;}
            }
            limit=steps+55000000ull;
        }
        if(pc==_retail_display_line&&phys(r[4])>=0x0c000000&&phys(r[4])<0x0cffff00){
            fprintf(stderr,"  stage %.55s\n",ram+(r[4]&0xffffff));
        }
        if(pc==_relay_stopped||pc==_native_report||pc==_stopped){
            fprintf(stderr,"  loader stopped at %08x (%08x %08x) return %08x\n",pc,r[4],r[5],pr);
            stop=1;why="loader stopped";break;
        }
        if(pc==_retail_display_line||pc==_retail_display_values||pc==_retail_display_pause||
           pc==_retail_display_hex||pc==_retail_display_restore){pc=pr;continue;}
        if(pc==_native_report||pc==_stopped||pc==_failure||pc==_kui_vmu_observe_low_failure){
            stop=1;why="loader refusal";break;
        }
        if(index==3&&pc==VAL(_native_call+8u)&&!lease){
            lease=(VAL(_native_call+12u)+32u)&0xffffffu;
            lease_bytes=__kui_native_isolation_lease_bytes;
            game_end=0x0c010000u+VAL(_exec_bytes);
            limit=steps+95000000u;
            fprintf(stderr,"  resumed at %08x, heap %08x + %08x, lease %08x + %08x\n",
                    pc,VAL(_native_call+12u),VAL(_native_call+16u),lease|0x8c000000u,lease_bytes);
        }
        /* Return the matching system information both before and after arming. */
        if(p==0x0c001000u&&r[7]==3u){
            r[0]=0x8c000068u;memcpy(ram+0x70,config,5);t[0]=1;pc=pr;continue;
        }
        if(VAL(_native_call+8u)==0x8c039316u){
                if(pc==0x8c0395f6u)fprintf(stderr,"  video input %u\n",r[0]);
                if(pc==0x8c0396a8u)fprintf(stderr,"  video selection %u\n",r[13]);
                if(pc==0x8c0394a4u)fprintf(stderr,"  system area %c broadcast %c\n",VAL(r[15]+8),VAL(r[15]+4));
                if(pc==0x8c0394b8u)fprintf(stderr,"  area check took alternate call\n");
                if(pc==0x8c0394bcu)fprintf(stderr,"  area check continued\n");
                if(pc==0x8c0da338u){fprintf(stderr,"  game exit from %08x\n",pr);stop=1;why="game exit";break;}
        }
        if(lease){
            if(VAL(_boot_crc)==0x148a42b9u && pc==0x8c100e90u){
                if(!r[5])abort();
                fpul=(int32_t)((double)(int32_t)r[4]/(int32_t)r[5]);tfpul=t[4]|t[5];pc=pr;continue;
            }
            if(pc==0x8c12f6e0u&&VAL(_native_call+8u)==0x8c10fa6au)
                fprintf(stderr,"  secondary heap %08x + %08x\n",r[4],r[5]);
            if(pc==_kui_retail_resident_hook){
                gd++;
                if(gd<=10)fprintf(stderr,"  GD %d function %u arg0 %u\n",gd,r[7],r[4]);
                if(gd==1000u||(r[7]==0u&&(r[4]==16u||r[4]==17u||r[4]==28u||r[4]==29u))){
                    fprintf(stderr,"  game stores low=%u header=%u payload=%u firstPC=%08x lastPC=%08x magic=%08x\n",
                            low,header,foreign,first,last,VAL(lease));
                    stop=1;
                    if(gd==1000u){why="GD call limit";break;}
                    uint32_t dst=VAL(r[5]+8u)&0xffffffu;
                    fprintf(stderr,"  read command %u FAD %u sectors %u destination %08x\n",
                            r[4],VAL(r[5]),VAL(r[5]+4u),VAL(r[5]+8u));
                    why="unexpected read";
                    if(!header&&!foreign&&!low&&VAL(lease)==0x4b4e5031u&&gd<1000u&&
                       r[4]==17u&&VAL(r[5])==45166u&&VAL(r[5]+4u)==1u&&
                       (dst>=lease+lease_bytes||dst+2048u<=lease-32u))why="first read";
                    break;
                }
            }
        }
'''

before=re.sub(r'\b_\w+',lambda m:'0x%xu'%sym[m.group(0)],before)
point='for(unsigned i=0;i<nb;i++)if(p==brk[i]){'
replace(point,before+point)
Path('model.c').write_text(emu)
sp.run(['cc','-O2','-fwrapv','model.c','-o','model'],check=True)

def run(k,flash,cable):
    rec=Path('records',k+'.bin').read_bytes()
    game=Path(k+'.bin').read_bytes()
    assert len(rec)==1056 and hashlib.sha256(rec[:992]).digest()==rec[992:1024]==rec[1024:]
    assert hashlib.sha256(game[:struct.unpack_from('<I',rec,24)[0]]).digest()==rec[136:168]
    init,slot,target,alloc,release=struct.unpack_from('<5I',rec,632)
    assert init==target and struct.unpack_from('<I',game,slot-0x8c010000)[0]==target
    print('Case',k,'flash',flash,'cable',cable,'verified GUI record and pin',hashlib.sha256(rec).hexdigest(),flush=True)
    mem=bytearray(1<<24)
    def store(a,d):
        a&=0xffffff
        mem[a:a+len(d)]=d
    def put(a,*words):
        store(a,struct.pack('<'+'I'*len(words),*words))
    store(0xe00000,stage)

    # Synthetic storage and a four-track manifest. No media transfers run.
    md=sym['_manifest']
    put(md,16000000,0,1,0,15999999,0,4,4,45000,45020,len(game),1,1)
    lba=2048
    for i,(lo,hi,control) in enumerate([(0,300,4),(300,450,0),(45000,200000,4),(200000,500000,0)]):
        blocks=((hi-lo)*2352+511)//512
        store(md+252+i*12,struct.pack('<IIHBB',lo,hi,i+4,1,control))
        put(md+252+(i+4)*12,0,lba,blocks)
        lba+=blocks
    put(sym['_card'],1)
    put(sym['_card']+32,16000000,0,0x0101)
    put(sym['_toy_suite_source'],1)
    put(sym['_exec_bytes'],len(game))
    put(sym['__native_runtime_mode_start']+16,7)

    put(md+52,4,zlib.crc32(game),zlib.crc32(Path(k+'.ip').read_bytes()))
    seed=sym['__native_resolution_cache_seed_start']
    assert mem[seed&0xffffff:(seed&0xffffff)+8]==b'KUINVS01'
    put(seed+16,1)
    store(seed+24,rec[1024:1056])
    store(seed+64,rec[:1024])
    put(sym['_resident_bytes'],len(resident))
    put(sym['_resident_limit'],0x8c007e80)
    put(sym['_resident_blob'],sym['__retail_resident_sci_blob_start'])
    Path('overlay.bin').write_bytes(mem[0x4000:0x7e90]+mem[0xe00000:])
    env={key:val for key,val in os.environ.items() if not key.startswith(('EMU_','MODEL_'))}
    env.update(MODEL_FLASH=flash,MODEL_CABLE=str(cable))
    if revised:env['MODEL_REVISED']='1'
    out=sp.run(['./model',k+'.ip',k+'.bin','4200000000','%x'%sym['_kui_native_hook_putback'],
                '250000000'],capture_output=True,text=True,env=env)
    trace=json.loads(out.stdout)
    print(out.stderr,end='');print('  terminal PC',trace['pc'])
    print('  stop',trace['end'],'model steps',trace['steps'],'unknown instructions',trace['unknown'])
    assert trace['unknown']==0
    assert 'initial crc %08x'%zlib.crc32(game) in out.stderr
    assert trace['end']=='first read'
    assert 'USING VERIFIED NATIVE MAPPING CACHE' in out.stderr
for case in sys.argv[3:]:
    run(case,os.getenv('ZONE','00110'),int(os.getenv('CABLE','3')))


