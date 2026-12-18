# SPDX-License-Identifier: GPL-3.0-only
"""Run the linked Reader A compact after resolving each owner's executable separately.
See README.md. Run inside the scratch directory prepared by replay.sh.
"""
from pathlib import Path
import hashlib
import json
import os
import re
import struct
import subprocess as sp
import sys

assert __debug__
linked=Path(sys.argv[1])
stage=(linked/'stage.bin').read_bytes()
module=(linked/'retail-native-dual.kui').read_bytes()
resident=(linked/'resident-sci.bin').read_bytes()
assert hashlib.sha256(module).hexdigest()=='4d968122785d7e9dcb1dbb3bc36e2e8c4fb03e208448e55360f0b9471ec53c36'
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
assert symbols('native-worker.elf')['_kui_toy_cdda_drive']==0xac10f390
assert sym['__kui_native_isolation_lease_bytes']==0x37000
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
static unsigned tmu=0xffffffffu;
static unsigned cable,pctra,pdtra,flash_mask,pctra_reads,pdtra_reads,config_writes;
static unsigned char config[8];
static uint32_t mmio_value(uint32_t a){
    if(a==0xffc00000u)return 0xe0au;
    if(a==0xffd80008u)return 0xffffffffu;
    if(a==0xffd8000cu)return tmu;
    if(a==0xffd80010u)return 2;
    if(a==0xffd80004u)return 1;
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
            memset(r,0,sizeof(r));memset(t,1,sizeof(t));t[15]=0;
            pr=0;pc=0x8c010000u;r[15]=0x8c00f400u;sr=0x700000f0u;
            vbr=0x8c00f400u;fpscr=0x00040001u;steps=0;
            continue;
        }
        if(pc==_retail_display_line||pc==_retail_display_values||pc==_retail_display_pause||
           pc==_retail_display_hex||pc==_retail_display_restore){pc=pr;continue;}
        if(pc==_native_report||pc==_stopped||pc==_failure||pc==_kui_vmu_observe_low_failure){
            fprintf(stderr,"refusal pc=%08x pr=%08x phase=%08x detail=%08x\n",pc,pr,r[4],r[5]);stop=1;why="loader refusal";break;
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
        static unsigned playing, sequence, token, track=4u, drive, scratch, repeat;
        if(pc==0x8c00180cu){
            static uint32_t alloc,release,results[80],sizes[80],count,idx,stack,minroom=0xffffffffu,freeidx;
            if(!count){
                stack=r[15];alloc=VAL(_native_heap+36u);release=VAL(_native_heap+40u);
                FILE *seq=fopen("requests.bin","rb");
                if(!seq || (count=fread(sizes,4,80,seq))!=60) return 45;
                fclose(seq);
            } else {
                if(r[15]!=stack)return 46;
                if(sizes[idx]&0x80000000u){
                   if(r[0]!=0u)return 52;
                } else if(sizes[idx]){
                   uint32_t start=r[0]&0xffffffu;
                   if(r[0]<0x8c000000u || start<lease+lease_bytes+32u || (r[0]&31u) ||
                      (r[0]+sizes[idx])>0x8d000000u){
                      fprintf(stderr,"  allocator request %u (%u) result %08x\n",idx,sizes[idx],r[0]);
                      why="allocation failure";stop=1;break;
                   }
                   for(unsigned j=0;j<idx;j++)if(results[j]){
                      if(results[j]<r[0]+sizes[idx] && results[j]+sizes[j]>r[0])return 47;
                   }
                   results[idx]=r[0];
                   memset(ram+start,0xa5^idx,sizes[idx]);
                   if(start-(lease+lease_bytes)<minroom)minroom=start-(lease+lease_bytes);
                } else results[freeidx]=0;
                idx++;
            }
            if(idx==53){
                fprintf(stderr,"  Live allocations 53 calls, gap from lease to lowest payload %u bytes, game stores low=%u header=%u payload=%u magic=%08x\n",minroom,low,header,foreign,VAL(lease));
            }
            if(idx==count){
                fprintf(stderr,"  Extra 7 pressure calls, 12 KiB refused, 10 KiB granted, min payload gap %u bytes, largest retry passed\n",minroom);
                for(unsigned j=0;j<idx;j++)if(results[j]){
                   uint8_t *p=ram+(results[j]&0xffffffu);
                   for(uint32_t y=0;y<sizes[j];y++)if(p[y]!=(0xa5^j))return 48;
                }
                if(!low&&!header&&!foreign&&VAL(lease)==0x4b4e5031u){
                    if(VAL(0x8c0000bcu)!=_kui_retail_resident_hook)return 50;
                    repeat=1;playing=1;sequence=0;track=4u;
                    pc=_kui_retail_resident_hook;continue;
                }
                else why="ownership lost";
                stop=1;break;
            }
            if(!sizes[idx]){
               if(!idx)return 53;
               freeidx=idx-1;
               while(freeidx&&!results[freeidx])freeidx--;
               if(!results[freeidx])return 54;
            }
            r[4]=sizes[idx]?sizes[idx]&0x7fffffffu:results[freeidx];
            pc=sizes[idx]?alloc:release;
            pr=0x8c00180cu;
            continue;
        }
        if(pc==0x8c001808u&&playing){
           uint32_t state=VAL(drive);
           if(sequence%3==1) {
             if(!(token=r[0])||token>5000){stop=1;why="no token";break;}
           } else if(sequence%3==0) {
             unsigned expected=(sequence/3-1)%3 ==1?2:1;
             if(state!=expected || r[0]!=2u) {
               fprintf(stderr,"  bad check %u ret %u state %u track %u drive=%08x plays %u lost %u\n",sequence,r[0],state,track,drive,VAL(drive+64),VAL(drive+92));
               stop=1;why="state";break;
             }
             if(VAL(drive+48)!=track){stop=1;why="track";break;}
             if(sequence%9==0) track++;
           }
           if(track==28u){
              fprintf(stderr,"  GD checks %u cumulative plays %u pauses %u releases %u rejected %u lost %u total tracks %u\n",
                 sequence/3,VAL(drive+64),VAL(drive+72),VAL(drive+76),VAL(drive+88),VAL(drive+92),VAL(drive+132));
              unsigned expected_count=repeat?48u:24u;
              if(sequence!=216u||VAL(drive+64)!=expected_count||VAL(drive+72)!=expected_count||
                 VAL(drive+76)!=expected_count||VAL(drive+88)||VAL(drive+92)||VAL(drive+132)!=28)return 49;
              if(repeat){
                if(VAL(0x8c0000bcu)!=_kui_retail_resident_hook||VAL(lease)!=0x4b4e5031u||header||low||foreign)return 51;
                why="all tracks and allocations";stop=1;break;
              }
              playing=0; pc=0x8c00180cu;continue;
           }
           pc=_kui_retail_resident_hook;p=phys(pc);
        }
        if(pc==_kui_retail_resident_hook&&playing){
           unsigned cmd=sequence/3%3;
           r[6]=0; r[5]=scratch;
           if(sequence%3==0) {
              r[7]=0; r[4]=cmd==0?20u:cmd==1?22u:23u;
              VAL(r[5])=track;VAL(r[5]+4u)=track;VAL(r[5]+8u)=15;
           } else if(sequence%3==1) {
              r[7]=2;r[4]=0;r[5]=0;
           } else {
              r[7]=1;r[4]=token;
           }
           pr=0x8c001808u;
           ++sequence;
           tmu-=1000;
        }
        if(lease&&!playing){
            if(pc==_kui_retail_resident_hook){
                gd++;
                if(gd==1000u||(r[7]==0u&&(r[4]==16u||r[4]==17u||r[4]==28u||r[4]==29u))){
                    fprintf(stderr,"  game stores low=%u header=%u payload=%u firstPC=%08x lastPC=%08x magic=%08x\n",
                            low,header,foreign,first,last,VAL(lease));
                    stop=1;
                    if(gd==1000u){why="GD call limit";break;}
                    uint32_t dst=VAL(r[5]+8u)&0xffffffu;
                    fprintf(stderr,"  read command %u FAD %u sectors %u destination %08x\n",
                            r[4],VAL(r[5]),VAL(r[5]+4u),VAL(r[5]+8u));
                    why="unexpected read";
                    if(!header&&!foreign&&!low&&VAL(lease)==0x4b4e5031u&&
                       r[4]==17u&&VAL(r[5])==45166u&&VAL(r[5]+4u)==1u&&
                       (dst==0x157760u||dst==0x157740u)) {
                        stop=0; playing=1; drive=lease+0xf390u; scratch=dst|0x8c000000u; continue;
                    }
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

pins={'424': ('6a738b140e145d4b8720da33bccc22f76d8c9455ffa89df7c6b4906879d8d56b', 'ee709ef91bf7569159dcdf4d143f1fe691369480eebecaa7d00417839ccd6d93', '08589f9dc83dd6e12214e7f73a75684cc205fc7be7798c035378cba74fafcd2c'), '742': ('2544b702190b2c3ca405ef6a07cf7398609809e462eeb902dbfa8f203d801b4d', '8e6c987b57e15ed14001a16f80407371ce246e6e27ecb78bce2fefdbac2d9f96', 'cc67e64b8ae6a6c31e3c362310c12b1ad042c97916e291758705847698248c33')}

def run(k,flash,cable,fragment):
    rec=Path('records',k+'.bin').read_bytes()
    game=Path(k+'.bin').read_bytes()
    ip=Path(k+'.ip').read_bytes()
    assert tuple(hashlib.sha256(data).hexdigest() for data in (ip,game,rec))==pins[k]
    assert len(rec)==1056 and hashlib.sha256(rec[:992]).digest()==rec[992:1024]==rec[1024:]
    assert hashlib.sha256(game[:-6]).digest()==rec[136:168]
    init,slot,target,alloc,release=struct.unpack_from('<5I',rec,632)
    assert init==target and struct.unpack_from('<I',game,slot-0x8c010000)[0]==target
    print('Case',k,'flash',flash,'cable',cable,'GUI record and game digests verified')
    mem=bytearray(1<<24)
    def store(a,d):
        a&=0xffffff
        mem[a:a+len(d)]=d
    def put(a,*words):
        store(a,struct.pack('<'+'I'*len(words),*words))
    store(0xe00000,stage)
    store(0x4000,resident)
    from mapper import layout
    inventory=json.loads(Path(k+'-info.json').read_text())['inventory']
    f={r['path'].upper():r['bytes'] for r in inventory}
    def rounded(n):return 1+2048*(1+n//2048)
    levels=sorted(rounded(n) for path,n in f.items() if path.endswith('/DATA.DTA'))
    assert len(levels)==21 and max(levels)==65537
    requests=[0x258000,rounded(f['Z_FONT.PVR']),0,0x4000,rounded(f['MANATEE.DRV']),0,0x895440,rounded(f['PCX/POLYFONT.PVR']),0]
    for amount in levels: requests.extend([amount,0])
    requests.extend([max(levels),0])
    assert len(requests)==53
    # Additional headroom probe. Hold the largest transient, expect a 12 KiB
    # request to fail, verify that 10 KiB fits and can be freed. Retest largest.
    requests.extend([max(levels), 0x80003000, 10240, 0, 0, max(levels), 0])
    assert len(requests)==60
    Path('requests.bin').write_bytes(struct.pack('<60I',*requests))
    slots=layout(k,put,store,sym['_manifest'],fragment)
    print('  28 tracks',slots,'slots')
    put(sym['_card'],1)
    put(sym['_card']+32,16000000,0,0x0101)
    put(sym['_toy_suite_source'],1)
    put(sym['_leftover_clear_begin'],0x8c010000+len(game))
    put(sym['_leftover_clear_end'],0x8ce00000)
    put(sym['_exec_bytes'],len(game)-6)
    put(sym['__native_runtime_mode_start']+16,7)
    for name,a,b in [('native_driver',64,168),('passive_layout',168,608),('native_heap',608,680),
                     ('native_call',680,700),('native_exits',700,752)]:
        store(sym['_'+name],rec[a:b])
    def original(address,count):
        return game[address-0x8c010000:][:count]
    store(sym['_readonly_init_window'],original(init,12))
    store(sym['_readonly_release_window'],original(release,20))
    store(sym['_native_heap_code_sha'],hashlib.sha256(original(init,0x268)).digest())
    for i,e in enumerate(struct.unpack_from('<4I',rec,724)):
        if e:store(sym['_persistent_exit_windows']+i*12,original(e,12))
    put(sym['_resident_bytes'],len(resident))
    put(sym['_resident_limit'],0x8c007e80)
    put(sym['_resident_blob'],sym['__retail_resident_sci_blob_start'])
    Path('overlay.bin').write_bytes(mem[0x4000:0x7e90]+mem[0xe00000:])
    env={key:val for key,val in os.environ.items() if not key.startswith(('EMU_','MODEL_'))}
    env.update(MODEL_FLASH=flash,MODEL_CABLE=str(cable))
    out=sp.run(['./model',k+'.ip',k+'.bin','60000000','%x'%sym['_kui_native_hook_putback'],
                '250000000'],capture_output=True,text=True,env=env)
    if out.returncode:
        print(out.stderr)
        out.check_returncode()
    trace=json.loads(out.stdout)
    print(out.stderr,end='')
    print('  stop',trace['end'],'model steps',trace['steps'],'unknown instructions',trace['unknown'])
    assert {'424':'0c157760','742':'0c157740'}[k] in out.stderr
    assert trace["unknown"]==0
    assert trace["end"]=="all tracks and allocations"
for case in sys.argv[3:]:
    for flash,cable,fragment in [('00110',3,False),('00110',0,True),('00211',3,True)]:run(case,flash,cable,fragment)
