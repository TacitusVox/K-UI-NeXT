/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only replay of the Viva Rock Vegas startup program. See README.md.
 * Keep the game buffers in the caller's temporary directory. */
#include "sh4.inc"
#include "kui/retail_gd.h"
#include "kui/retail_image.h"
#include <assert.h>

static int armed, use_lease;
static uint32_t base, first_pc, first_dest, mode = ~0u, video = ~0u;
static unsigned early, low_rd, low_wr, moved_rd, moved_wr, worker_wr;
static unsigned audio_reads, ini, versions, missing, callbacks, vblanks;
static unsigned country, tv;
enum { LEASE=0x47000 };

static void observe(uint32_t p, unsigned n, int write) {
    if (p < 0x0c000000 || p >= 0x10000000) return;
    p &= 0xffffff;
    if (!armed) {
        if (write && p < 0x8000 && p+n > 0x4000) early++;
        return;
    }
    int low = p < 0x8000 && p+n > 0x4000;
    int moved = p < 0x214000 && p+n > 0x210000;
    if (write && !first_pc && (low || moved)) {
        first_pc = pc;
        first_dest = p | 0x8c000000;
    }
    if (low) { if (write) low_wr++; else low_rd++; }
    if (moved) { if (write) moved_wr++; else moved_rd++; }
    if (use_lease && write && p < base+32+LEASE && p+n > base+32) worker_wr++;
}

#include "kui/vmu_native_background.h"
#include "retail_async.h"
#include "kui/native_readahead.h"
#include "kui/toy_cdda_player.h"
static kui_retail_async_region_type R;
#define g (R.shared.service)
#define d (kui_toy_cdda_drive)
uint32_t kui_native_readahead_aux_test_read(uint32_t address, unsigned width) {
    switch (address) {
    case 0xffc00000: assert(width==2); return 0xe0a;
    case 0xffd80004: assert(width==1); return 1;
    case 0xffd80008: assert(width==4); return UINT32_MAX;
    case 0xffd8000c: assert(width==4); return 0x12345678u - steps/256u;
    case 0xffd80010: assert(width==2); return 2;
    default: abort();
    }
}
static void visit(void) {
    kui_toy_cdda_player_visit(KUI_NATIVE_RA_DELIVER,0u,&R,NULL);
    kui_toy_cdda_player_visit(KUI_TOY_CDDA_VISIT_END,0u,&R,NULL);
}
static int volume, phase, before, after, playing, delay, deferred;
static uint32_t target, read_return;

static struct kui_retail_manifest disc;
static unsigned char *page[550000];

static uint8_t *map(void *unused, uint32_t a, uint32_t n, int write) {
    (void)unused; (void)write;
    uint32_t off = phys(a)-0x0c000000u;
    return off >= RAMB || RAMB-off < n ? NULL : ram+off;
}

/* Supply a successful media check. Sectors actually needed must be present. */
static int check(void *unused, uint32_t lba, uint32_t n, uint32_t bytes) {
    (void)unused; (void)lba; (void)n; (void)bytes;
    return 0;
}

static void init_disc(void) {
    FILE *f = fopen("sectors","rb");
    unsigned number;
    assert(f);
    while (fread(&number,4,1,f)==1) {
        assert(number<550000 && !page[number]);
        page[number] = malloc(2048);
        assert(fread(page[number],1,2048,f)==2048);
    }
    fclose(f);
    uint32_t lba[13], count, control[13], id;
    f = fopen("disc.gdi","r");
    assert(f && fscanf(f,"%u",&count)==1 && count==13);
    for (unsigned i=0; i<count; ++i)
        assert(fscanf(f,"%u %u %u %*s %*s %*s",&id,&lba[i],&control[i])==3);
    fclose(f);
    for (unsigned i=0; i<count; ++i) {
        disc.slots[i].track.start_lba = lba[i];
        disc.slots[i].track.end_lba = i+1<count ? lba[i+1]-150 : 549150;
        disc.slots[i].track.control = control[i];
    }
    disc.track_count=count;
    disc.session_lba=45000;
    struct kui_gd_ops ops = {NULL,map,check,NULL};
    kui_retail_gd_init_prepared(&g,&disc,&ops,0x8c008000,0x8d000000);
}

static unsigned dispatch(void) {
    if (!r[7] && r[4]==24) ini++;
    if (!r[7] && r[4]==40) versions++;
    if (!r[7]) fprintf(stderr,"CMD %u steps=%lu\n",r[4],steps);
    visit();
    unsigned result = kui_retail_gd_dispatch(&g,r[4],r[5],0,r[7]);
    if (phase==8) fprintf(stderr,"CALL fn=%d arg=%08x arg2=%08x pending=%d result=%d defer=%d steps=%lu\n",r[7],r[4],r[5],g.pending,(int)result,deferred,steps);
    if (!r[7] && (int32_t)result>0 && g.pending && (g.command==16 || g.command==17)){
        R.engine.token = g.token;
        R.engine.cursor.done = 0;
        visit();
        deferred = g.lba == 500138 ? delay : 0;
    }
    if ((g.command==16 || g.command==17) && g.pending && (r[7]==1 || r[7]==2) && deferred--<=0) {
        fprintf(stderr,"READ %u %u dest=%08x\n",g.lba,g.count,g.destination);assert(g.lba+g.count<=550000 && g.sector_bytes==2048);
        if (g.lba==500138 && delay<0){kui_retail_gd_progress(&g,0,KUI_GD_ERROR_IO);kui_toy_cdda_player_visit(KUI_NATIVE_RA_MOVIE_COMPLETE,0,&R,NULL);return result;}
        unsigned char *out=map(NULL,g.destination,g.request_bytes,1);
        assert(out && out >= ram+0x8000 && out+g.request_bytes<=ram+RAMB);
        if(armed && use_lease)assert(out>=ram+base+32+LEASE || out+g.request_bytes<=ram+base+32);
        for (unsigned i=0;i<g.count;i++) {
            if (g.lba==500138 && g.count==8 && phase>=8){
                volume++;
                memset(out+i*2048,i+1,2048);
                continue;
            }
            if (!page[g.lba+i]) {
                missing=g.lba+i;
                stop=1;
                return result;
            }
            memcpy(out+i*2048,page[g.lba+i],2048);
        }
        if (g.lba==(357723u) && g.count==10) audio_reads++;
        R.engine.cursor.done = g.count;
        kui_retail_gd_progress(&g,g.count,0);
        kui_toy_cdda_player_visit(KUI_NATIVE_RA_MOVIE_COMPLETE,0,&R,NULL);
    }
    return result;
}

static void firmware(uint32_t p) {
    r[0]=0;
    if (p==0x0c001030u) r[0]=dispatch();
    if (p==0x0c001000u && r[7]==3) {
        r[0]=0x8c000068;
        ram[0x68+10]=country;
        ram[0x68+11]=country=='0' ? '0' : '1';
        ram[0x68+12]=tv;
    }
    if (p==0x0c001020u && r[7]==0 && r[4]==2) {
        uint32_t part[2]={0x1c000,0x4000};
        memcpy(map(NULL,r[5],8,1),part,8);
    }
    if (p==0x0c001020u && r[7]==1 && r[4]>=0x1c000 && r[4]<0x20000) {
        uint8_t *ptr=map(NULL,r[5],r[6],1);
        assert(ptr);
        memset(ptr,0xff,r[6]);
        if (r[4]==0x1c000 && r[6]>=18) memcpy(ptr,"KATANA_FLASH____\x02\x00",18);
    }
    for (int i=0;i<8;i++) t[i]=1;
    pc=pr;
}

/* Use this program's actual allocator. Allocate the temporary upper block,
 * allocate the permanent lower block, then release only the temporary one. */
static void lease(void) {
    static unsigned phase;
    static uint32_t saved[16], saved_sr, saved_pr;
    static uint8_t marks[16];
    uint32_t alloc = 0x8c036c2e;
    switch (phase++) {
    case 0:
        memcpy(saved,r,sizeof r);
        memcpy(marks,t,sizeof t);
        saved_sr=sr; saved_pr=pr;
        r[4]=RAMB-base-LEASE-64;
        pc=alloc;
        pr=saved_pr;
        break;
    case 1:
        assert(r[0]==0x8c000000+base+64+LEASE);
        r[4]=LEASE;
        pc=alloc;
        pr=saved_pr;
        break;
    case 2:
        assert(r[0]==0x8c000000+base+32);
        r[4]=0x8c000000+base+64+LEASE;
        pc=0x8c036cfc;
        pr=saved_pr;
        break;
    case 3:
        assert(r[15]==saved[15]);
        memcpy(r,saved,sizeof r);
        memcpy(t,marks,sizeof t);
        sr=saved_sr; pr=saved_pr;
        memset(ram+base+32,0x64,LEASE);
        armed=1;
        break;
    default: abort();
    }
}


static void transition(void) {
    static uint32_t saved[16], saved_sr, saved_pr, saved_pc;
    static uint8_t marks[16];
    if(phase) fprintf(stderr, "transition %d result=%08x status=%d cmd=%d plays=%d stops=%d lost=%d\n",phase,r[0],g.drive_status,g.command,d.plays,d.stops,d.lost);
    if(phase) assert(r[15]==saved[15]);
    switch (phase++) {
    case 0:
        memcpy(saved,r,sizeof r);
        memcpy(marks,t,sizeof t);
        saved_sr=sr; saved_pr=pr; saved_pc=pc;
        target=r[6];
        memset(map(NULL,target,16384,1),0x5a,16384);
        if (playing) {
            r[4]=r[5]=playing; r[6]=15;
            pc=0x8c033cb0;
            break;
        }
        phase=7;
        pc=0x8c033c80;
        break;
    case 1: case 2: case 3: case 4: case 5:
        pc=0x8c033c3c;
        break;
    case 6:
        pc=0x8c033c80;
        break;
    case 7:
        before=r[0];
        clock_started=1;
        memcpy(r,saved,sizeof r);
        memcpy(t,marks,sizeof t);
        sr=saved_sr; pr=saved_pr; pc=saved_pc;
        return;
    case 8:
        read_return=r[0];
        pc=0x8c033c80;
        break;
    case 9:
        after=r[0];
        pc=0x8c0d0f06; r[0]=read_return; pr=0x8c0d0f06;
        return;
    default: abort();
    }
    pr=0x8c000400;
}
int main(int argc, char **argv) {
    elapsed=atoi(argv[8]);
    assert(argc==9); playing=atoi(argv[6]); delay=atoi(argv[7]);
    use_lease=atoi(argv[1]);
    cable=atoi(argv[2]);
    country=argv[3][0];
    tv=argv[4][0];
    base=strtoul(argv[5],NULL,16);
    ram=calloc(1,RAMB); rt=calloc(1,RAMB); vr=calloc(1,VRB); ar=calloc(1,ARB);
    FILE *f=fopen("ip","rb");
    assert(f && fread(ram+0x8000,1,0x8000,f)==0x8000);
    fclose(f);
    f=fopen("program","rb");
    assert(f && fread(ram+0x10000,1,RAMB-0x10000,f)==1581356);
    fclose(f);
    init_disc();
    static const uint32_t vectors[]={0xb0,0xb4,0xb8,0xbc,0xe0};
    memset(rt,1,0x8000u);
    for(unsigned i=0;i<5;i++) {
        uint32_t a=0x8c001000u+16u*i;
        memcpy(ram+vectors[i],&a,4);
        memset(rt+vectors[i],0,4);
    }
    pc=0x8c010000u; r[15]=0x8c00f400u; sr=0x700000f0u; vbr=0x8c00f400u; fpscr=0x00040001u;
    memset(t,1,15); memset(ft,1,32); tfpul=1;
    unsigned exit_pc=0, exit_pr=0;
    while (!stop && steps<32000000) {
        if ((!phase && pc==0x8c033412 && pr==0x8c0d0f06) || pc==0x8c000400 || (phase==8 && pc==0x8c0d0f06)){transition(); continue;}
        if (phase==10 && pc==0x8c0d1a5c){fprintf(stderr,"copied=%08x\n",*(uint32_t *)(void *)(ram+(r[14]&0xffffff)+0x538));break;}
        if(pc==0x8c034f34){exit_pc=pc;exit_pr=pr;break;}
        if(pc==0x8c0e8360) {pc=pr;continue;}
        if(!armed && pc==0x8c0b14d4){
            if(use_lease){lease();continue;}
            armed=1;
        }
        if(pc==0x8c036c2e || pc==0x8c036cfc)
            fprintf(stderr,"HEAP %08x %08x %08x\n",pc,r[4],pr);
        if(pc==0x8c0eb188) {static int c0=0; if(++c0%1000==0){ram[0x1a58f8]=1; callbacks++;}}
        if(pc==0x8c0edf1e && r[4]>16){ *((uint32_t *)(void *)(ram+0x1a5bbc))+=r[4]-16; r[4]=16; }
        if(pc==0x8c0fcc3a){static unsigned seen; if(seen++<20 || seen%100000==0)fprintf(stderr,"STR %08x %08x %08x %08x %08x return %08x\n",r[0],r[1],r[4],r[5],r[6],pr);}
        if(pc==0x8c100e90){ assert(r[5]);fpul=(int32_t)((double)(int32_t)r[4]/(int32_t)r[5]);tfpul=t[4]|t[5];pc=pr;continue;}
        if(pc==0x8c0d0d00){uint32_t *q=(uint32_t *)(void *)(ram+(r[4]&0xffffff)+0xfc);fprintf(stderr,"buffer request %d at %x caller %08x size=%x handle=%x end=%x pos=%x len=%x p=%x\n",r[6],r[4],pr,q[4],q[5],q[6],q[7],q[9],q[10]);}
        if(pc==0x8c033412)fprintf(stderr,"GDREAD PARAMETERS %08x %d %08x return %08x\n",r[4],r[5],r[6],pr);
        if(steps%1000000==0)fprintf(stderr,"step %lu pc=%08x pr=%08x\n",steps,pc,pr);
        uint32_t p=phys(pc);
        if (p>=0x0c001000 && p<0x0c001050) { firmware(p); continue; }
        assert(p>=0x0c008000 && p<0x0d000000 && !(pc&1) && area_ok(pc));

        uint8_t k;uint16_t op=(uint16_t)rd(pc,2,&k);uint32_t at=pc,next=pc+2;
        int delayed=0;
        if((op&0xf000u)==0xa000u||(op&0xf000u)==0xb000u||(op&0xff00u)==0x8d00u||(op&0xff00u)==0x8f00u||
           (op&0xf0ffu)==0x400bu||(op&0xf0ffu)==0x402bu||op==0x000bu||op==0x002bu||(op&0xf0ffu)==0x0003u||(op&0xf0ffu)==0x0023u)delayed=1;
        if(delayed){
            uint32_t target=at+4;uint32_t save_pr=pr;uint8_t save_tpr=tpr;(void)save_pr;(void)save_tpr;
            /* decide first (reads the registers as they are), then run the slot */
            exec(op,at,0,&target);
            uint16_t slot=(uint16_t)rd(at+2,2,&k);uint32_t dummy=0;
            exec(slot,at+2,1,&dummy);
            ++steps;next=target;
        } else exec(op,at,0,&next);
        ++steps;pc=next;
    }
    if (!exit_pc && !missing)
        fprintf(stderr, "Stopped at PC %08x after %u instructions. %s\n",pc,(unsigned)steps,why);
    
    if (armed && use_lease) for (unsigned i=0;i<LEASE;i++) assert(ram[base+32+i]==0x64);
    printf("%u\t%d\t%d\t%08x\t%08x\t%u\t%u\t%u\t%u\t%u\t%u\t%08x\t%08x\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
           mode,(int)video,armed,exit_pc,exit_pr,ini,versions,audio_reads,missing,
           vblanks,callbacks,first_pc,first_dest,early,low_rd,low_wr,moved_rd,moved_wr,worker_wr,(unsigned)steps);
}
