#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Five-track extension of the B linked replay for the 9D-0800-50 beta.

Use the supplied K-UI source, R2 replay and region scripts, unmodified private
startup ZIP, and unstripped linked build. See README.md for details.
"""
from pathlib import Path
import hashlib, tempfile, subprocess, shutil, sys, os, struct, runpy, io, json, zipfile
assert __debug__
src, replay, region, archive, linked=map(lambda x:Path(x).resolve(), sys.argv[1:6])
main=(replay/'replay.py').read_text()
assert hashlib.sha256(main.encode()).hexdigest()=='758dfc30bc525c79ac1d33f6f4edaba287ef712f4ad758d21fff21854ac82fc4'
def rep(a,b):
    global main
    assert main.count(a)==1,a
    main=main.replace(a,b)
def splice(a,b,c):
    global main
    old=main[main.index(a):main.index(b,main.index(a))]
    rep(old,c)
# Invoke the live preclear, game specialization, allocator hashing and arm
# functions in the same order as the loader once the SDK is resolved.
rep("prologue.insert(1,'_native_rush_prepare')", "prologue[1:2]=['_native_preclear_prepare','_native_rush_prepare','_code_sha','_native_arm_heap_hook','_native_preclear_arm']")
rep("static unsigned cable,pctra,", "static unsigned read_old,read_new; static unsigned cable,pctra,")
rep("replace('if(a==0xff00001cu)'", """replace('static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){',\'\'\'
static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){
    if(phys(pc)>=0xc010000u&&phys(pc)<0xc124324u&&phys(a)>=0xc000000u&&phys(a)<0x10000000u){
        uint32_t d=phys(a)&0xffffffu;
        if(d+n>0x4000u&&d<0x8000u)read_old++;
        if(d+n>0x210000u&&d<0x214000u)read_new++;
    }
\'\'\')
replace('if(a==0xff00001cu)'""".replace("\\",""))
rep('static uint32_t executed_at,' ,r'''static unsigned ready,done_return,req,accepted,audio_count,gstore,probe,ready_bss;
static unsigned pvr[256],pvr_count[256];
static unsigned char *sector[550000];
static uint32_t executed_at,''')
rep("replace('unsigned hits=0;', '''",'''replace('unsigned hits=0;', \'\'\'
    FILE *sectors=fopen(getenv("RUSH_SECTORS"),"rb");
    unsigned page;
    if(!sectors)return 11;
    while(fread(&page,4,1,sectors)==1){
        if(page>=550000||sector[page])return 12;
        sector[page]=malloc(2048);
        if(fread(sector[page],1,2048,sectors)!=2048)return 13;
    }
    fclose(sectors);
    memset(ram+0x20cea0,0xa5,0x214020-0x20cea0);
    static unsigned char original[1131300];
    memcpy(original,ram+0x10000,sizeof original);
''')
rep('if(a==0xff80002cu)pctra=v;',r'''
    if(phys(a)>=0x005f8000u&&phys(a)<0x005f8400u){pvr[(phys(a)&1023)>>2]=v;pvr_count[(phys(a)&1023)>>2]++;}
    if(a==0xff80002cu)pctra=v;''')
rep('if(dest+n>0x4000u&&dest<0x8000u)low++;',r'''
        if(dest+n>0x4000u&&dest<0x8000u)low++;
        if(dest+n>0x210000u&&dest<0x214000u)gstore++;''')
# Inspect the whole game buffer immediately after the final linked Rush
# specialization. Other hooks are armed in subsequent calls.
rep('if(index==1u&&r[0])',r'''
            if(index==3){
               unsigned nlit=0;
               for(uint32_t i=0;i<sizeof original;i+=4){
                   uint32_t v;
                   memcpy(&v,original+i,4);
                   if(v>=0x8c004000u&&v<0x8c008000u&&i<0x90000u){
                       v=v-0x8c004000u+0x8c210000u;
                       memcpy(original+i,&v,4);
                       nlit++;
                   }
               }
               uint32_t end=0x8c214000u;
               memcpy(original+0x107050,&end,4);
               if(config[4]=='0'){
                   original[0x294a6]=config[2];
                   original[0x294ac]=0x30;
                   if(cable==2||cable==3){
                       original[0x295f6]=0x00;
                       original[0x2961c]=0x38;
                   }
               }
               if(nlit!=307||memcmp(original,ram+0x10000,sizeof original)){
                    stop=1;why="extra or missing changes";break;
               }
               fprintf(stderr,"  full program comparison PASS literals=%u\n",nlit);
            }
            if(index==1u&&r[0])''')
rep('if(index==1u){','if(index==4u)r[4]=_native_heap_code_sha; if(index==1u){')
rep('if(pc==VAL(_native_call+8u)&&!lease){',r'''
        if(pc==0x8c010278u){
            for(unsigned i=0x20cea0;i<0x214000;i++)if(ram[i]){stop=1;why="BSS was not cleared";break;}
            for(unsigned i=0x214000;i<0x214020;i++)if(ram[i]!=0xa5){stop=1;why="BSS end exceeded";break;}
            if(stop)break;
            ready_bss=1;
            fprintf(stderr,"  BSS extension cleared and 32-byte upper guard unchanged\n");
        }
        if(pc==VAL(_native_call+8u)&&!lease){''')
splice('        if(lease){\n            if(pc==0x8c12f6e0u', "'''\nbefore=before.replace",r'''
        if(p==0x0c001020&&r[7]==0&&r[4]==2){
            VAL(r[5])=0x1c000u;
            VAL(r[5]+4)=0x4000u;
            r[0]=0;pc=pr;continue;
        }
        if(p==0x0c001020&&r[7]==1&&r[4]>=0x1c000&&r[4]+r[6]<=0x20000){
            unsigned char* dst=ram+(r[5]&0xffffff);
            if(dst+r[6] > ram+RAMB)abort();
            memset(dst,255,r[6]);
            if(r[4]==0x1c000&&r[6]>=18)memcpy(dst,"KATANA_FLASH____\x02\x00",18);
            r[0]=0;pc=pr;continue;
        }
        if(lease){
            static unsigned poll,vs;
            if(pc==0x8c09bbccu && !(++poll%2000u))VAL(0x1a8ef8)=1;
            if(pc==0x8c0f6e5au && !(++vs%3000u))VAL(0x1fa860+0x940)++;
            if(pc==0x8c09e8c8u && r[4]>10u){ VAL(0x1a91b8)+=r[4]-9u;r[4]=9; }
            /* After the missing read, exercise two isolated blocks with
             * synthetic index fields. Do not resume startup with fake data. */
            if(probe>=1&&probe<=8&&pc==0x8c01909cu){
                unsigned off=0x210374+(probe-1u)*0x3cc;
                if(ram[off]!=0xff||gstore!=36+probe){stop=1;why="indexed write";break;}
                probe++;
                if(probe==9u) {pc=0x8c08c788u;continue;}
                ram[0x213e94]=probe-1u;
                pc=0x8c019086u;
                continue;
            }
            if(probe==9u&&pc==0x8c08c7a6u){
                stop=1;why="second bank write";
                if(VAL(lease)!=0x4b4e5031u||low||header||foreign||gstore!=48||read_old)break;
                if(ram[0x212001]!=0||ram[0x212051]!=5||ram[0x2120a1]!=5||ram[0x2120f1]!=5)break;
                fprintf(stderr,"  isolated indexed writes=8 second-bank writes=4 reader stores=0\n");
                why="first missing asset";break;
            }
            if(pc==_kui_retail_resident_hook){
                ++gd;
                if(gd>=2000u){stop=1;why="GD call limit";break;}
                if(r[7]==0u&&(r[4]==16u||r[4]==17u)){
                    if(done_return)abort();
                    req++;
                }
            }
            if(pc==_kui_retail_gd_dispatch&&VAL(r[15])==0&&(r[5]==16||r[5]==17)){
                done_return=pr;ready=r[4];
            }
            if(done_return&&pc==done_return){
                done_return=0;
                uint32_t* s=&VAL(ready);
                uint32_t lba=s[13],count=s[14],dst=s[15]&0xffffff;
                if(!r[0]||r[0]>0x7fffffffu||r[0]!=s[11]||s[5]!=5||s[10]!=2048||s[12]!=17||
                   s[17]!=2048*count||s[18]||s[19]||s[20]!=1||s[21]||s[22]!=1||s[34]!=1||
                   !count||count>128||lba+count>=550000||dst+count*2048>RAMB||dst<0x8000||
                   !(dst+count*2048<=lease-32||dst>=lease+lease_bytes)){
                    fprintf(stderr,"GD check token=%u\n",r[0]);for(int i=0;i<35;i++)fprintf(stderr,"s[%d] %08x\n",i,s[i]);
                    stop=1;why="invalid transfer";break;
                }
                ++accepted;
                fprintf(stderr,"  DMA %u sectors %u to %08x\n",lba,count,dst);
                for(unsigned i=0;i<count;i++){
                    if(!sector[lba+i]){
                        fprintf(stderr,"  sync ctrl=%08x load=%08x vblank=%08x start=%08x/%08x fb=%08x size=%08x writes=%u\n",
                            pvr[0xd0/4],pvr[0xd8/4],pvr[0xdc/4],pvr[0xec/4],pvr[0xf0/4],pvr[0x44/4],pvr[0x5c/4],pvr_count[0xd8/4]);
                        fprintf(stderr,"  GD=%u queued=%u accepted=%u drv=%u low_stores=%u header=%u payload=%u scratch_stores=%u magic=%08x\n",
                            gd,req,accepted,audio_count,low,header,foreign,gstore,VAL(lease));
                        unsigned pal=config[4]=='1'&&cable!=0;
                        unsigned vg=cable==0;
                        unsigned expected=vg?0x100:pal?0x190:0x150;
                        fprintf(stderr,"  scratch_reads=%u old_scratch_reads=%u\n",read_new,read_old);
                        stop=1;why="unexpected endpoint";
                        if(lba==546875&&count==4&&audio_count==2&&accepted==8&&req==8&&
                           !low&&!foreign&&!header&&gstore==36&&VAL(lease)==0x4b4e5031u&&ready_bss&&
                           !read_old&&read_new==4&&pvr[0xd0/4]==expected&&pvr[0xd8/4]==(pal?0x0270035f:0x020c0359)&&
                           pvr[0x44/4]==(vg?0x00800005:0x00000005)) {
                            stop=0;probe=1;
                            break;
                        }
                        break;
                    }
                    memcpy(ram+dst+i*2048,sector[lba+i],2048);
                }
                if(stop)break;
                if(probe){
                    memset(ram+0x210000,0x59,0x4000);
                    ram[0x213e94]=0;
                    r[10]=0x8c213e00;
                    pc=0x8c019086u;
                    continue;
                }
                if(lba==520322&&count==10)audio_count++;
                /* Synthetic device completion mirrors the functional state fields
                 * in kui_retail_gd_progress, before the async transport enters. */
                s[18]=s[17];s[23]=lba+count-1;s[24]=1;s[34]=2;s[20]=0;
            }
        }
''')
splice('    # Synthetic storage', "    put(sym['_card'],1)", '''    # Real five-track start and end LBAs and a single synthetic contiguous extent per track.
    md=sym['_manifest']
    put(md,16000000,0,1,0,15999999,0,5,5,45000,548447,len(game),1,1)
    lba=2048
    for i,(lo,hi,control) in enumerate([(0,607,4),(757,6707,0),(45000,513738,4),(513888,519763,0),(519913,549150,4)]):
        blocks=((hi-lo)*2352+511)//512
        store(md+252+i*12,struct.pack('<IIHBB',lo,hi,i+5,1,control))
        put(md+252+(i+5)*12,0,lba,blocks)
        lba+=blocks
''')
rep("env.update(MODEL_FLASH=flash,MODEL_CABLE=str(cable))", "env.update(MODEL_FLASH=flash,MODEL_CABLE=str(cable),RUSH_SECTORS=os.environ['RUSH_SECTORS'])")
rep('stop=1;why="loader refusal";break;',r'''fprintf(stderr,"REFUSED pr=%08x r4-7=%08x %08x %08x %08x count=%d\n",pr,r[4],r[5],r[6],r[7],gd);stop=1;why="loader refusal";break;''')

rep("assert trace['end']=='first read'", "assert trace['end']=='first missing asset',trace['pc']")
assert "_native_rush_prepare" in main
main=main[:main.index('for case in sys.argv[3:]:')]+"""
for flash in os.environ['RUSH_REG'].split():
    for cable in map(int,os.environ['RUSH_AV'].split()):
        run('1026',flash,cable)
"""
with tempfile.TemporaryDirectory() as out:
    t=Path(out)
    for f in ('run.sh','observe.py','both.flags.txt'):
        shutil.copy(replay/f,t)
    (t/'replay.py').write_text(main)
    helpers=runpy.run_path(str(region/'replay.py'))
    image=helpers['load'](t,1026,archive)
    with zipfile.ZipFile(archive) as z:
        if "startup-info.json" in z.namelist():
            info=json.loads(z.read("startup-info.json"))
        else:
            member,=(n for n in z.namelist() if n.startswith('games/1026-'))
            with zipfile.ZipFile(io.BytesIO(z.read(member))) as inner:
                info=json.loads(inner.read("startup-info.json"))
    assert [(m['start_lba'],m['end_lba'],m['control']) for m in info['tracks']]==[
        (0,607,4),(757,6707,0),(45000,513738,4),(513888,519763,0),(519913,549150,4)]
    assert next(r['lba'] for r in info['inventory'] if r['path']=='1ST_READ.BIN')==548447
    literal={j for j,(v,) in enumerate(struct.iter_unpack('<I',image))
             if j<0x90000//4 and 0x8c004000<=v<0x8c008000}
    # Count candidate PC-relative loads by instruction encoding. Some can
    # occur inside non-executed code or literal pools.
    refs=[(j+2)//2+(v&255) for j,(v,) in enumerate(struct.iter_unpack('<H',image))
          if v>>12==13 and (j+2)//2+(v&255) in literal]
    assert len(literal)==307 and literal==set(refs)
    print("Static check",len(literal),"scratch literals,",len(refs),"possible direct loads, all referenced",flush=True)
    (t/'1026.bin').write_bytes(image)
    (t/'1026.ip').write_bytes((t/'ip').read_bytes())
    env=dict(os.environ,RUSH_SECTORS=str(t/'sectors'),RUSH_REG='00110 00000 00211',RUSH_AV='3 2 0')
    subprocess.run(['bash',t/'run.sh',src,t,linked,'1026'],env=env,check=True)
