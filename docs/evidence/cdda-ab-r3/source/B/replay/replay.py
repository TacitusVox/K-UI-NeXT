# SPDX-License-Identifier: GPL-3.0-only
"""Run the linked Reader B after resolving each owner's executable separately.
See README.md. Run inside the scratch directory prepared by run.sh.
"""
from pathlib import Path
import hashlib
import json
import os
import re
import struct
import subprocess as sp
import sys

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
prologue=['_kui_vmu_native_background_init','_native_arm_heap_hook','_hook_putback_take']
revised='_native_rush_prepare' in sym
if revised:
    prologue.insert(1,'_native_rush_prepare')
assert ('_native_uefa_prepare' in sym)==revised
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
            const uint32_t start[]={__START__};
            if(index==1u&&r[0]){stop=1;why="resident init refused";break;}
            if(index<sizeof(start)/sizeof(start[0])){
                pc=start[index++];r[15]=0x8cffd800u;r[4]=0x8cffe000u;pr=0x8c001804u;
                if(index==1u){
                    r[4]=_manifest;r[5]=_card;r[6]=0x8c001030u;r[7]=_display;
                    VAL(r[15])=_native_background_boot_region;
                }
                continue;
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
            memset(r,0,sizeof(r));memset(t,1,sizeof(t));t[15]=0;
            pr=0;pc=0x8c010000u;r[15]=0x8c00f400u;sr=0x700000f0u;
            vbr=0x8c00f400u;fpscr=0x00040001u;steps=0;
            continue;
        }
        if(pc==_retail_display_line||pc==_retail_display_values||pc==_retail_display_pause||
           pc==_retail_display_hex||pc==_retail_display_restore){pc=pr;continue;}
        if(pc==_native_report||pc==_stopped||pc==_failure||pc==_kui_vmu_observe_low_failure){
            stop=1;why="loader refusal";break;
        }
        if(pc==VAL(_native_call+8u)&&!lease){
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
                    if(!header&&!foreign&&!low&&VAL(lease)==0x4b4e5031u&&gd==9u&&
                       r[4]==17u&&VAL(r[5])==45166u&&VAL(r[5]+4u)==1u&&
                       (dst>=lease+lease_bytes||dst+2048u<=lease-32u))why="first read";
                    break;
                }
            }
        }
'''
before=before.replace('__START__',','.join(prologue))
before=re.sub(r'\b_\w+',lambda m:'0x%xu'%sym[m.group(0)],before)
point='for(unsigned i=0;i<nb;i++)if(p==brk[i]){'
replace(point,before+point)
Path('model.c').write_text(emu)
sp.run(['cc','-O2','-fwrapv','model.c','-o','model'],check=True)

launches={d['id']:d for d in map(json.loads,Path('launches.jsonl').read_text().splitlines())}
def run(k,flash,cable):
    rec=Path('records',k+'.bin').read_bytes()
    assert rec==Path('repeat',k+'.bin').read_bytes()
    for attempt in ('first','repeat'):
        item=launches[k][attempt]
        assert item['result']=='READY' and item['record']==hashlib.sha256(rec[:1024]).hexdigest()
    game=Path(k+'.bin').read_bytes()
    assert len(rec)==1056 and hashlib.sha256(rec[:992]).digest()==rec[992:1024]==rec[1024:]
    assert hashlib.sha256(game).digest()==rec[136:168]
    init,slot,target,alloc,release=struct.unpack_from('<5I',rec,632)
    assert init==target and struct.unpack_from('<I',game,slot-0x8c010000)[0]==target
    print('Case',k,'flash',flash,'cable',cable,'first and repeat READY, matching record and pin')
    mem=bytearray(1<<24)
    def store(a,d):
        a&=0xffffff
        mem[a:a+len(d)]=d
    def put(a,*words):
        store(a,struct.pack('<'+'I'*len(words),*words))
    store(0xe00000,stage)
    store(0x4000,resident)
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
    put(sym['_leftover_clear_begin'],0x8c010000+len(game))
    put(sym['_leftover_clear_end'],0x8ce00000)
    put(sym['_exec_bytes'],len(game))
    put(sym['__native_runtime_mode_start']+16,7)
    for name,a,b in [('native_driver',64,168),('passive_layout',168,608),('native_heap',608,680),
                     ('native_call',680,700),('native_exits',700,752)]:
        store(sym['_'+name],rec[a:b])
    def original(address,count):
        return game[address-0x8c010000:][:count]
    store(sym['_readonly_init_window'],original(init,12))
    store(sym['_readonly_release_window'],original(release,20))
    store(sym['_native_heap_code_sha'],hashlib.sha256(original(init,0x1d0 if k=='425' else 0x270)).digest())
    for i,e in enumerate(struct.unpack_from('<4I',rec,724)):
        if e:store(sym['_persistent_exit_windows']+i*12,original(e,12))
    put(sym['_resident_bytes'],len(resident))
    put(sym['_resident_limit'],0x8c007e80)
    put(sym['_resident_blob'],sym['__retail_resident_sci_blob_start'])
    Path('overlay.bin').write_bytes(mem[0x4000:0x7e90]+mem[0xe00000:])
    env={key:val for key,val in os.environ.items() if not key.startswith(('EMU_','MODEL_'))}
    env.update(MODEL_FLASH=flash,MODEL_CABLE=str(cable))
    if revised:env['MODEL_REVISED']='1'
    out=sp.run(['./model',k+'.ip',k+'.bin','9000000','%x'%sym['_kui_native_hook_putback'],
                '250000000'],capture_output=True,text=True,env=env)
    trace=json.loads(out.stdout)
    print(out.stderr,end='')
    print('  stop',trace['end'],'model steps',trace['steps'],'unknown instructions',trace['unknown'])
    assert trace['unknown']==0
    if k=='1026':
        if revised:
            assert 'flash read mask 1f' in out.stderr
            if flash!='00211':
                assert 'port reads 0/0' not in out.stderr
        video=1 if cable==0 else 2 if flash=='00211' else 0
        assert '  video input %d\n'%video in out.stderr
        if not revised and flash!='00211' and cable==3:
            assert trace['end']=='game exit' and not trace['hits']
            assert 'game exit from 8c039692' in out.stderr
            return
        if not revised and flash!='00211':
            assert 'area check took alternate call' in out.stderr
        else:
            assert 'area check took alternate call' not in out.stderr
            assert 'area check continued' in out.stderr
        selection={0:56,1:49,2:122}[video]
        assert '  video selection %d\n'%selection in out.stderr
        assert '  system area %s broadcast %s'%(flash[2],flash[4]) in out.stderr
    assert trace['hits']
    if k=='1370' and not revised:
        assert trace['end']=='GD call limit' and 'magic=00000000' in out.stderr
    else:
        assert trace['end']=='first read'

for case in sys.argv[3:]:
    run(case,'00211',3)
    if case=='1026':
        run(case,'00110',3)
        run(case,'00110',0)

