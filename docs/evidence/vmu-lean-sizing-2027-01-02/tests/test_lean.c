/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the sizing prototype. The SD card is an authored byte-level
 * model; recovery after a cut is K-UI's own accepted vmu_store.c. Not a
 * console result. */
#include "lean.h"
#include "kui/vmu_store.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

uint8_t lean_host_ram[0x1000000] __attribute__((aligned(32)));
uint32_t lean_host_mdst,lean_host_mdstar;
static unsigned long checks;
#define CHECK(x) do {checks++;if(!(x)) {printf("line %d: %s\n",__LINE__,#x);return 1;}} while(0)
#define MUST(x) do {checks++;if(!(x)) {printf("line %d: %s\n",__LINE__,#x);_Exit(1);}} while(0)

/* ---- SD card ---- */
#define SECTORS 512u
static uint8_t durable[SECTORS][512],volatile_[SECTORS][512],dirty[SECTORS];
static const uint8_t cid[16]={3,'S','D','K','U','I','T',1,2,3,4,5,6,7,8,0x55};
static uint8_t card_cid[16];
static struct {
    uint8_t cmd[6],out[600],in[514];unsigned have,out_at,out_n,taking,in_n,lba,busy;
    bool selected,off;uint32_t clock;
    unsigned events,cut_at,tear,cut_mode,writes,reject_write,bad_read,lie;
} sd;
static uint16_t crc16(const uint8_t *p,unsigned n) {
    uint16_t c=0;while(n--) {c^=(uint16_t)(*p++<<8);for(int b=0;b<8;b++) c=(uint16_t)(c&0x8000?(c<<1)^0x1021:c<<1);}return c;
}
static uint8_t crc7(const uint8_t *p) {
    uint8_t c=0;for(int i=0;i<5;i++) for(int b=7;b>=0;b--) {int x=((c>>6)^(p[i]>>b))&1;c=(uint8_t)((c<<1)&0x7f);if(x) c^=9;}
    return (uint8_t)(c<<1|1);
}
static void persist(unsigned n) {
    for(unsigned i=0;i<SECTORS;i++) if(dirty[i]) memcpy(durable[i],volatile_[i],n);
}
static bool cut(void) { /* one power event per data write and per status */
    if(!sd.cut_at || ++sd.events!=sd.cut_at) return false;
    persist(sd.cut_mode==0?0:sd.cut_mode==1?512:sd.tear);sd.off=true;return true;
}
static void answer_bytes(const uint8_t *p,unsigned n) {
    sd.out[0]=0xff;memcpy(sd.out+1,p,n);sd.out_at=0;sd.out_n=n+1;
}
static void data_reply(const uint8_t *p,unsigned n,bool bad) {
    uint8_t b[530];b[0]=0;b[1]=0xff;b[2]=0xfe;memcpy(b+3,p,n);uint16_t c=crc16(p,n);
    b[3+n]=(uint8_t)(c>>8);b[4+n]=(uint8_t)c;if(bad) b[3+n/2]^=4;
    answer_bytes(b,n+5);
}
static uint8_t transfer(void *x,uint8_t v,bool slow) {
    (void)x;MUST(!slow);sd.clock+=100;
    if(sd.off) {sd.clock+=100000;return 0xff;}
    if(!sd.selected) return 0xff;
    if(sd.busy) {sd.busy--;return 0;}
    if(sd.taking && sd.out_at>=sd.out_n) {
        if(sd.taking==1) {if(v==0xfe) {sd.taking=2;sd.in_n=0;} return 0xff;}
        sd.in[sd.in_n++]=v;
        if(sd.in_n<514) return 0xff;
        sd.taking=0;sd.writes++;
        bool good=crc16(sd.in,512)==(uint16_t)(sd.in[512]<<8|sd.in[513]);MUST(good);
        if(sd.reject_write==sd.writes) {uint8_t r=0xed;answer_bytes(&r,1);return 0xff;}
        memcpy(volatile_[sd.lba],sd.in,512);dirty[sd.lba]=1;
        if(cut()) return 0xff;
        uint8_t r=0xe5;answer_bytes(&r,1);sd.busy=0;return 0xff;
    }
    if(sd.out_at<sd.out_n) return sd.out[sd.out_at++];
    if(!sd.have && (v&0xc0)!=0x40) return 0xff;
    sd.cmd[sd.have++]=v;
    if(sd.have<6) return 0xff;
    sd.have=0;MUST(crc7(sd.cmd)==sd.cmd[5]);
    unsigned c=sd.cmd[0]&63u;uint32_t arg=(uint32_t)sd.cmd[1]<<24|(uint32_t)sd.cmd[2]<<16|(uint32_t)sd.cmd[3]<<8|sd.cmd[4];
    if(c==10) data_reply(card_cid,16,false);
    else if(c==13) {
        if(cut()) return 0xff;
        persist(512);memset(dirty,0,sizeof(dirty));uint8_t r[2]={0,0};answer_bytes(r,2);
    } else if(c==17) {
        MUST(arg<SECTORS);uint8_t t[512];memcpy(t,volatile_[arg],512);if(sd.lie) t[9]^=1;
        data_reply(t,512,sd.bad_read);
    } else if(c==24) {MUST(arg<SECTORS);sd.lba=arg;uint8_t r=0;answer_bytes(&r,1);sd.taking=1;}
    else MUST(0);
    return 0xff;
}
static void select_card(void *x,bool on) {(void)x;sd.selected=on;sd.have=sd.taking=sd.out_n=sd.out_at=0;}
static uint32_t ticks(void *x) {(void)x;return sd.clock;}
static struct kui_loader_sd loan;
static int lease_mode;
int kui_vmu_observe_sd_lease(kui_vmu_sd_transaction t,void *c) {
    if(lease_mode==1) return KUI_VMU_SD_LEASE_BUSY;
    if(!loan.ready) return KUI_VMU_SD_LEASE_FAULT;
    return t(c,&loan)?KUI_VMU_SD_LEASE_FAULT:KUI_VMU_SD_LEASE_OK;
}
static jmp_buf stopped;
void lean_reader_stop(uint32_t reason) {longjmp(stopped,(int)reason);}

/* ---- K-UI's accepted store over the same sectors: what the stage does ---- */
static const struct kui_vmu_store_extent image_map[]={{30,77},{300,99},{160,80}},journal_map[]={{7,1},{501,1}};
static int s_read(void *c,uint64_t l,void *p) {(void)c;memcpy(p,durable[l],512);return 0;}
static int s_write(void *c,uint64_t l,const void *p) {(void)c;memcpy(durable[l],p,512);return 0;}
static int s_sync(void *c) {(void)c;return 0;}
static struct kui_vmu_store store;
static int stage_open(void) {
    struct kui_vmu_store_io io={0,s_read,s_write,s_sync};
    struct kui_vmu_store_config c={.card_sectors=SECTORS,.image_extents=image_map,.image_extent_count=3,
        .journal_extents=journal_map,.journal_extent_count=2};
    memset(c.image_id,0x5a,16);return kui_vmu_store_open(&store,&io,&c);
}
static unsigned lba_of(unsigned b) {return b<77?30+b:b<176?300+b-77:160+b-176;}
static void fill(uint8_t *p,unsigned b,unsigned g) {for(unsigned i=0;i<512;i++) p[i]=(uint8_t)(b*37+i*19+g*71+(i>>7));}
static void power_on(void) {memset(&sd,0,sizeof(sd));memcpy(volatile_,durable,sizeof(durable));memset(dirty,0,sizeof(dirty));}
static void fresh_card(void) {
    memset(durable,0xa6,sizeof(durable));memset(durable[7],0,512);memset(durable[501],0,512);
    for(unsigned b=0;b<256;b++) fill(durable[lba_of(b)],b,0);
    memcpy(card_cid,cid,16);power_on();
}
static void launch(uint8_t address) {
    MUST(!stage_open());MUST(!kui_vmu_store_checkpoint(&store));power_on();
    memset(&lean_card,0,sizeof(lean_card));memset(&lean_list,0,sizeof(lean_list));
    struct kui_vmu_emulation_io io={&lean_card,lean_read,lean_commit};
    MUST(!kui_vmu_emulation_init(&lean_card.protocol,address,&io));
    for(int i=0;i<3;i++) lean_card.map[i]=(struct lean_extent){(uint32_t)image_map[i].first_lba,image_map[i].sectors};
    for(int i=0;i<2;i++) lean_card.map[3+i]=(struct lean_extent){(uint32_t)journal_map[i].first_lba,journal_map[i].sectors};
    lean_card.image_count=3;lean_card.card_sectors=SECTORS;lean_card.high_capacity=1;
    lean_card.sequence=store.sequence;lean_card.mapping_crc=store.mapping_crc;
    memcpy(lean_card.cid,cid,16);memset(lean_card.image_id,0x5a,16);
    for(unsigned b=0;b<256;b++) lean_card.check[b]=(__typeof__(lean_card.check[0]))kui_retail_crc32(0,durable[lba_of(b)],512);
    loan=(struct kui_loader_sd){.bus={.select=select_card,.transfer=transfer,.ticks=ticks},
        .blocks=SECTORS,.high_capacity=true,.ready=true};
    lease_mode=0;
}
/* ---- request lists ---- */
#define LIST 0x0c200000u
#define RX 0x0c210000u
static uint32_t *ram32(uint32_t p) {return (uint32_t *)(void *)(lean_host_ram+(p-0x0c000000u));}
static uint32_t at;static unsigned frames,last_at;
static void begin(void) {memset(ram32(LIST),0xee,0x20000);at=LIST;frames=0;lean_host_mdst=0;lean_host_mdstar=LIST;}
static uint32_t add(unsigned port,unsigned to,unsigned cmd,const void *data,unsigned words) {
    uint32_t rx=RX+frames++*1024;last_at=at;
    *ram32(at)=port<<16|words;*ram32(at+4)=rx;*ram32(at+8)=cmd|(to|port<<6)<<8|port<<22|words<<24;
    if(words) memcpy(ram32(at+12),data,words*4);
    at+=12+words*4;*ram32(rx)=0xffffffffu;return rx;
}
static void nop(void) {*ram32(at)=0x700;last_at=at;at+=4;}
static void end(void) {*ram32(last_at)|=0x80000000u;}
static uint8_t before_copy[0x3000];
static int stop_code;
static int run(unsigned controller_bits,uint32_t rx0) { /* one DMA with a controller that answers */
    memcpy(before_copy,ram32(LIST),sizeof(before_copy));
    if((stop_code=setjmp(stopped))) return 2;
    int r=lean_before();if(r) return r;
    if(rx0) *ram32(rx0)=8u|(0x20u|controller_bits)<<16|3u<<24;
    return lean_after();
}
static int exchange(unsigned cmd,const void *data,unsigned words,uint8_t *reply) {
    begin();uint32_t c=add(0,0x20,9,"\0\0\0\1",1),r=add(0,lean_card.protocol.address,cmd,data,words);end();
    int x=run(0,c);if(x) return -1;
    MUST(!memcmp(before_copy,ram32(LIST),sizeof(before_copy)));
    MUST((*ram32(c)>>16&0xff)==(0x20u|lean_card.protocol.address));
    memcpy(reply,ram32(r),524);return reply[0];
}
static int stuck;
static int save(unsigned b,const uint8_t *data) {
    uint8_t reply[524],q[136]={0,0,0,2};q[7]=(uint8_t)b;
    for(unsigned p=0;p<4;p++) {q[5]=(uint8_t)p;memcpy(q+8,data+p*128,128);if((stuck=exchange(12,q,34,reply))!=7) return -1;}
    q[5]=4;return exchange(13,q,2,reply);
}
static int load(unsigned b,uint8_t *out) {
    uint8_t reply[524],q[8]={0,0,0,2};q[7]=(uint8_t)b;int r=exchange(11,q,2,reply);memcpy(out,reply+12,512);return r;
}
static int test_lists(void) {
    uint8_t info[524];
    for(volatile unsigned address=1;address<=2;address++) {
        fresh_card();launch((uint8_t)address);
        CHECK(exchange(1,NULL,0,info)==5 && info[2]==address && !memcmp(info+4,"\0\0\0\2",4));
        /* the wire never sees the card's slot */
        begin();uint32_t c=add(0,0x20,9,"\0\0\0\1",1);nop();add(1,0x20,1,NULL,0);
        uint32_t other=add(0,address^3u,1,NULL,0);uint32_t mine_at=at;uint32_t mine=add(0,address,1,NULL,0);
        uint32_t b2=add(1,address,1,NULL,0);nop();end();
        memcpy(before_copy,ram32(LIST),sizeof(before_copy));
        CHECK(!lean_before());CHECK((*ram32(mine_at+8)>>8&0xff)==0x10);
        *ram32(mine_at+8)^=(0x10u^address)<<8;CHECK(!memcmp(before_copy,ram32(LIST),sizeof(before_copy)));
        *ram32(mine_at+8)^=(0x10u^address)<<8;
        *ram32(c)=8u|0x20u<<16|3u<<24;lean_host_mdst=1;CHECK(lean_after()==-1);lean_host_mdst=0;
        *ram32(other)=5u|(address^3u)<<16|28u<<24;
        if(setjmp(stopped)) return 1;
        CHECK(!lean_after());CHECK(!memcmp(before_copy,ram32(LIST),sizeof(before_copy)));
        CHECK((*ram32(mine)&0xff)==5 && *ram32(b2)==0xffffffffu && *ram32(other)==(5u|(address^3u)<<16|28u<<24));
        CHECK(lean_after()==-1); /* once per list */
        /* a real device in the slot; a real reply; an unplugged controller; noise */
        begin();c=add(0,0x20,9,"\0\0\0\1",1);mine=add(0,address,1,NULL,0);end();
        CHECK(run(address,c)==2 && stop_code==LEAN_STOP_REAL_DEVICE);
        begin();c=add(0,0x20,9,"\0\0\0\1",1);mine=add(0,address,1,NULL,0);end();*ram32(mine)=5u|address<<16;
        CHECK(run(0,c)==2 && stop_code==LEAN_STOP_REAL_REPLY);
        begin();mine=add(0,address,1,NULL,0);add(0,0x20,9,"\0\0\0\1",1);end();
        CHECK(run(0,0)==0 && *ram32(mine)==0xffffffffu && !memcmp(before_copy,ram32(LIST),sizeof(before_copy)));
        begin();c=add(0,0x20,9,"\0\0\0\1",1);mine=add(0,address,1,NULL,0);end();*ram32(mine)=0xffffff00u;
        CHECK(run(0,c)==0 && *ram32(mine)==0xffffff00u);
        /* lists that are left alone */
        for(int bad=0;bad<6;bad++) {
            begin();add(0,0x20,9,"\0\0\0\1",1);uint32_t f=at;add(0,address,1,NULL,0);
            if(bad!=0) end();
            if(bad==1) *ram32(f)|=0x200;
            if(bad==2) *ram32(f+4)+=4;
            if(bad==3) *ram32(f+8)|=5u<<24;
            if(bad==4) *ram32(f+8)=1u|0x10u<<8;
            if(bad==5) *ram32(f+4)=0x0cffff00u;
            CHECK(run(0,0)==-1 && !memcmp(before_copy,ram32(LIST),sizeof(before_copy)));
        }
        lean_host_mdstar=0x0e000000;CHECK(lean_before()==-1);
        /* the list changes while the chip works */
        begin();add(0,0x20,9,"\0\0\0\1",1);add(0,address,1,NULL,0);end();
        if(!setjmp(stopped)) {CHECK(!lean_before());lean_host_mdstar+=32;(void)lean_after();CHECK(0);}
    }
    return 0;
}
static int test_card(void) {
    uint8_t d[512],e[512];
    fresh_card();launch(2);
    for(unsigned b=0;b<256;b++) {fill(e,b,0);CHECK(load(b,d)==8 && !memcmp(d,e,512));}
    for(unsigned b=0;b<256;b++) {fill(e,b,1);CHECK(save(b,e)==7);CHECK(!memcmp(durable[lba_of(b)],e,512));CHECK(load(b,d)==8 && !memcmp(d,e,512));}
    CHECK(!stage_open());
    for(unsigned l=0;l<SECTORS;l++) if(l!=7 && l!=501 && !(l>=30&&l<107) && !(l>=300&&l<399) && !(l>=160&&l<240))
        for(unsigned i=0;i<512;i++) CHECK(durable[l][i]==0xa6);
    /* busy is retried, not lost */
    fresh_card();launch(2);fill(e,9,3);lease_mode=1;CHECK(save(9,e)==0xfc);lease_mode=0;
    {uint8_t r[524],q[8]={0,0,0,2,0,4,0,9};CHECK(exchange(13,q,2,r)==7);}CHECK(!memcmp(durable[lba_of(9)],e,512));
    /* faults reach the game as errors and nothing is written afterwards */
    for(int f=0;f<6;f++) {
        fresh_card();launch(2);
        if(f==0) card_cid[4]^=1;
        if(f==1) sd.bad_read=1;
        if(f==2) sd.lie=1;
        if(f==3) durable[lba_of(5)][3]^=1,volatile_[lba_of(5)][3]^=1;
        if(f==4) sd.reject_write=1;
        if(f==5) volatile_[501][100]=1;          /* the journal is not where the stage left it */
        if(f<4) CHECK(load(5,d)==0xfb); else {fill(e,5,2);CHECK(save(5,e)==0xfb);}
        unsigned w=sd.writes;sd.lie=sd.bad_read=0;CHECK(load(6,d)==0xfb);fill(e,6,2);CHECK(save(6,e)==-1 && stuck==0xfb);CHECK(sd.writes==w);
        if(f==0 || f==5) CHECK(w==0);
    }
    /* a bad end of a save: the image on the card lies back */
    fresh_card();launch(2);fill(e,5,2);sd.lie=1;CHECK(save(5,e)==0xfb);
    return 0;
}
static int test_power(void) {
    uint8_t first[512],next[512],old[512];unsigned cases=0,kept=0;
    for(unsigned at_event=1;at_event<=8;at_event++) for(unsigned mode=0;mode<3;mode++)
        for(unsigned tear=mode==2?1:0;tear<(mode==2?512u:1u);tear++) {
            fresh_card();launch(2);fill(first,37,1);MUST(save(37,first)==7);
            fill(next,200,1);fill(old,200,0);
            sd.events=0;sd.cut_at=at_event;sd.cut_mode=mode;sd.tear=tear;
            int acked=save(200,next);CHECK(acked==0xfb);
            CHECK(stage_open()==0);          /* next launch, accepted code */
            CHECK(!memcmp(durable[lba_of(37)],first,512));
            bool is_new=!memcmp(durable[lba_of(200)],next,512);
            CHECK(is_new || !memcmp(durable[lba_of(200)],old,512));kept+=is_new;
            for(unsigned b=0;b<256;b++) if(b!=37&&b!=200) {uint8_t x[512];fill(x,b,0);CHECK(!memcmp(durable[lba_of(b)],x,512));}
            cases++;
        }
    printf("power cuts: %u, saved block whole in all (old %u, new %u)\n",cases,cases-kept,kept);
    return 0;
}
int main(int argc,char **argv) {
    (void)argv;if(argc>1) return test_power();
    if(test_lists() || test_card() || test_power()) return 1;
    printf("lean prototype: %lu checks passed\n",checks);return 0;
}
