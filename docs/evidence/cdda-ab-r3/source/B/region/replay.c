/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only replay of the two Rush startup programs. See README.md.
 * Keep the game buffers in the caller's temporary directory. */
#include "sh4.inc"
#include "kui/retail_gd.h"
#include "kui/retail_image.h"
#include <assert.h>

static int beta, armed;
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
    if (write && p < base+32+LEASE && p+n > base+32) worker_wr++;
}

static struct kui_retail_gd g;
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
    uint32_t lba[5], count, control[5], id;
    f = fopen("disc.gdi","r");
    assert(f && fscanf(f,"%u",&count)==1 && count==5);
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
    unsigned result = kui_retail_gd_dispatch(&g,r[4],r[5],r[6],r[7]);
    if ((g.command==16 || g.command==17) && g.pending && r[7]==2) {
        assert(g.lba+g.count<=550000 && g.sector_bytes==2048);
        unsigned char *out=map(NULL,g.destination,g.request_bytes,1);
        assert(out && out >= ram+0x8000 && out+g.request_bytes<=ram+RAMB);
        assert(out>=ram+base+32+LEASE || out+g.request_bytes<=ram+base+32);
        for (unsigned i=0;i<g.count;i++) {
            if (!page[g.lba+i]) {
                missing=g.lba+i;
                stop=1;
                return result;
            }
            memcpy(out+i*2048,page[g.lba+i],2048);
        }
        if (g.lba==(beta ? 520322u : 63001u) && g.count==10) audio_reads++;
        kui_retail_gd_progress(&g,g.count,0);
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
    uint32_t alloc = beta ? 0x8c09a994 : 0x8c09b110;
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
        pc=beta ? 0x8c09aa60 : 0x8c09b1dc;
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

static void add(uint32_t address, uint32_t value) {
    uint32_t word;
    memcpy(&word,ram+address,4);
    word+=value;
    memcpy(ram+address,&word,4);
}

/* Approximate the two timing callbacks and collapse long zero/delay loops.
 * Never supply a branch, file lookup, GD status or allocator result here. */
static void timing(void) {
    static unsigned poll, vs;
    if (pc==(beta ? 0x8c09bbcc : 0x8c09c348) && !(++poll%2000u)) {
        uint32_t flag=1;
        memcpy(ram+(beta ? 0x1a8ef8 : 0x1a6d58),&flag,4);
        ++callbacks;
    }
    if (pc==(beta ? 0x8c0f6e5a : 0x8c0f4cfa) && !(++vs%3000u)) {
        add((beta ? 0x1fa860 : 0x1f86c0)+0x940,1);
        ++vblanks;
    }
    if (pc==(beta ? 0x8c09e8c8 : 0x8c09f044) && r[4]>10u) {
        add(beta ? 0x1a91b8 : 0x1a7018,r[4]-9u);
        r[4]=9u;
    }
    if (r[14]==0xa5000000 && r[13]==0 && r[12]==0x200000) {
        uint16_t op;
        memcpy(&op,ram+(pc&0xffffff),2);
        if (op==0x65f3) { r[13]=0x1fffff; r[14]=0xa57ffffc; }
    }
}

int main(int argc, char **argv) {
    assert(argc==6);
    beta=atoi(argv[1])==1026;
    cable=atoi(argv[2]);
    country=argv[3][0];
    tv=argv[4][0];
    base=strtoul(argv[5],NULL,16);
    ram=calloc(1,RAMB); rt=calloc(1,RAMB); vr=calloc(1,VRB); ar=calloc(1,ARB);
    FILE *f=fopen("ip","rb");
    assert(f && fread(ram+0x8000,1,0x8000,f)==0x8000);
    fclose(f);
    f=fopen("program","rb");
    assert(f && fread(ram+0x10000,1,RAMB-0x10000,f)==(beta ? 1131300 : 1122692));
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
    while (!stop && steps<18000000) {
        if (pc==(beta ? 0x8c0395f6 : 0x8c03952a)) mode=r[0];
        if (pc==(beta ? 0x8c0396a8 : 0x8c0395b8) && mode!=~0u) video=r[13];
        if (pc==(beta ? 0x8c0da338 : 0x8c0d8298)) { exit_pc=pc; exit_pr=pr; break; }
        if (pc==(beta ? 0x8c09a8b0 : 0x8c09b02c)) {
            assert(r[4]==0x8c000000+base && r[5]==RAMB-base);
        }
        if (!armed && pc==(beta ? 0x8c039316 : 0x8c0392ca)) { lease(); continue; }
        uint32_t p=phys(pc);
        if (p>=0x0c001000 && p<0x0c001050) { firmware(p); continue; }
        assert(p>=0x0c008000 && p<0x0d000000 && !(pc&1) && area_ok(pc));
        timing();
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
    assert((exit_pc || missing) && !unknown_ops);
    if (armed) for (unsigned i=0;i<LEASE;i++) assert(ram[base+32+i]==0x64);
    printf("%u\t%d\t%d\t%08x\t%08x\t%u\t%u\t%u\t%u\t%u\t%u\t%08x\t%08x\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
           mode,(int)video,armed,exit_pc,exit_pr,ini,versions,audio_reads,missing,
           vblanks,callbacks,first_pc,first_dest,early,low_rd,low_wr,moved_rd,moved_wr,worker_wr,(unsigned)steps);
}
