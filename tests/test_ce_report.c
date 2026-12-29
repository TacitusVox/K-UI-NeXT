/* SPDX-License-Identifier: GPL-3.0-only */
/* The saved report of the Windows CE CD music modules, the controller's half
 * (src/loader/armada_ce_stream_report.c) with the real card protocol
 * (sd_reader.c, sci_sd_storage.c) on a card modelled byte by byte. The
 * registers, the Maple list and Windows CE's clock are authored here; the
 * console runs the rest. */
#define KUI_CE_REPORT_HOST_TEST 1
#include "../src/loader/armada_ce_stream_report.c"
#include "sd_spi_card_model.h"
#include "kui/toy_survey.h"
#include <stdlib.h>

#define BLOCKS 4096u
#define CE1 "CE1\n"
static uint8_t disk[BLOCKS*512u],before[BLOCKS*512u];
static struct kui_ce_report_seed seed;
static struct kui_retail_async_region region;
static uint8_t scr,ssr,rdr=0x55,stbcr,sptr;static uint16_t pdtra;static uint32_t chcr;
static unsigned cycles,acquired,rejected_read;
static uint32_t ended;static bool port_bad;
static bool port_held_now,port_fault,died_in_block;static unsigned port_dies_at,port_bytes,releases;

/* main memory at the test's few addresses */
static struct {uint32_t at,value;} words[96];static unsigned word_count;
static uint32_t mdstar;
static void put(uint32_t at,uint32_t value) {
    for(unsigned i=0;i<word_count;i++) if(words[i].at==at) {words[i].value=value;return;}
    assert(word_count<96u);words[word_count].at=at;words[word_count++].value=value;
}
static uint16_t hook[2]={0x6043,0x8801};static uint32_t vector=0x8c009004u;
uint32_t kui_ce_report_test_read(uint32_t at,unsigned width) {
    if(at==0xffe00008u) return scr;
    if(at==0xffe00010u) return ssr;
    if(at==0xffe00014u) return rdr;
    if(at==0xffc00004u) return stbcr;
    if(at==0xff800030u) return pdtra;
    if(at==0xa05f6c04u) return mdstar;
    if(at==0xac0000e0u) return vector;
    if(at==vector || at==vector+2u) {assert(width==2u);return hook[(at-vector)/2u];}
    /* Everything else is main memory, uncached, whole words. */
    assert(width==4u && !(at&3u) && at>=0xac000000u && at<0xad000000u);
    for(unsigned i=0;i<word_count;i++) if(words[i].at==(at&0x1fffffffu)) return words[i].value;
    ++rejected_read;return 0xffffffffu;
}
void kui_ce_report_test_write(uint32_t at,uint32_t v,unsigned width) {
    if(at==0xffa0001cu) {assert(width==4u);chcr=v;return;}
    if(at==0xffe00008u) {scr=(uint8_t)v;return;}
    if(at==0xffe0001cu) {assert(!scr);sptr=(uint8_t)v;return;}
    if(at==0xffe00010u) {ssr&=(uint8_t)v|0x07u;return;}
    if(at==0xff800030u) {pdtra=(uint16_t)v;return;}
    assert(at==0xffc00004u && "a register the save must not write");
    /* The module's reset: only with the port and its channel off, the card deselected. */
    if((v&1u) && !(stbcr&1u)) assert(!scr && !chcr && (pdtra&0x80u));
    if(!(v&1u) && (stbcr&1u)) {++cycles;ssr=0x84;}
    stbcr=(uint8_t)v;
}
void kui_ce_report_test_delay(unsigned n) {assert(n>=64u);}
const struct kui_ce_report_seed *kui_ce_report_test_seed(void) {return &seed;}
void kui_ce_report_test_end(uint32_t at) {assert(!ended);ended=at;}
const struct kui_retail_async_region *kui_armada_ce_stream_transport_region(void) {return &region;}

/* The port as sci_sd_bus.c gives it: held once, and after a wait that ended
 * nothing more goes out until it is taken anew. Its output is the
 * transmitter's only if the pin register was given back. */
static uint8_t port_transfer(void *c,uint8_t in,bool slow) {
    assert(port_held_now && !(sptr&0x0au));
    if(port_dies_at && ++port_bytes==port_dies_at) {port_fault=true;died_in_block=sd.writing==2u;}
    if(port_fault) {sd.work+=8u;return 0xff;}
    return sd_transfer(c,in,slow);
}
static const struct kui_loader_sd_bus model={NULL,NULL,NULL,sd_select,port_transfer,sd_ticks,NULL};
bool kui_sci_sd_healthy(void) {return port_held_now && !port_fault;}
void kui_sci_sd_release(void) {assert(port_held_now);port_held_now=false;++releases;sd_select(NULL,false);}
enum kui_loader_sd_result kui_sci_sd_acquire(void) {
    ++acquired;
    assert(!port_held_now && cycles==acquired && !scr && !(ssr&0x78u) && !(stbcr&1u) && !chcr && !(sptr&0x0au));
    port_held_now=true;port_fault=false;
    sd_select(NULL,false);
    return port_bad?KUI_LOADER_SD_UNSUPPORTED:KUI_LOADER_SD_OK;
}
const struct kui_loader_sd_bus *kui_sci_sd_bus(void) {return &model;}
void kui_armada_ce_stream_underrun_snapshot_core(struct kui_armada_ce_stream_underrun_snapshot *out) {
    for(unsigned i=0;i<7u;i++) for(unsigned j=0;j<5u;j++) out->rows[i][j]=0x100u*i+j;
}

/* ---- the hold ---- */
#define LIST 0x0c200000u
#define ANSWER 0x0c201000u
static void frame(uint32_t at,bool last,unsigned port,uint32_t unit,uint32_t command,unsigned length,uint32_t answer) {
    put(at,(last?0x80000000u:0u)|port<<16|length);put(at+4u,answer);
    put(at+8u,(uint32_t)length<<24|(port<<6)<<16|(port<<6|unit)<<8|command);
    if(length) put(at+12u,0x01000000u);
}
static void answer(uint32_t controls) {put(ANSWER,0x03200008u);put(ANSWER+4u,0x01000000u);put(ANSWER+8u,controls);}
#define HELD_PAD 0xfffff9f9u
static void pad_ready(void) {
    memset(&hold,0,sizeof(hold));word_count=0;ended=0;mdstar=LIST;vector=0x8c009004u;hook[0]=0x6043;hook[1]=0x8801;
    region.shared.service.pending=0u;
    /* A list as a game leaves it: another port's request, a card's, then port A's. */
    frame(LIST,false,1u,0x20u,9u,1u,ANSWER+0x400u);
    frame(LIST+16u,false,0u,0x01u,9u,1u,ANSWER+0x800u);
    frame(LIST+32u,true,0u,0x20u,9u,1u,ANSWER);
    answer(HELD_PAD);
}
/* Visits every `step` ms from `from`; the time at which the game ended, or 0. */
static uint32_t visits(uint32_t from,uint32_t length,uint32_t step) {
    for(uint32_t t=0;t<=length;t+=step) {kui_ce_report_visit(from+t);if(ended) return t?t:1u;}
    return 0;
}
static void holds(void) {
    pad_ready();
    uint32_t at=visits(1000u,5000u,20u);assert(at>=3000u && at<=3040u && ended==0x8c009004u);
    /* Across the clock's wrap, and by visits of every millisecond. */
    pad_ready();at=visits(0xfffffa00u,5000u,1u);assert(at>=3000u && at<=3020u);
    /* Two and a half seconds, let go, two and a half more. */
    pad_ready();assert(!visits(0u,2500u,20u));answer(0xffffffffu);assert(!visits(2520u,40u,20u));
    answer(HELD_PAD);assert(!visits(2600u,2500u,20u));at=visits(5120u,1000u,20u);assert(at>=480u && at<=540u);
    /* Every single part of it missing. */
    static const uint32_t open[]={0xfffffdf9u,0xfffffbf9u,0xfffff9fdu,0xfffff9fbu,0xc7fff9f9u,0xffc7f9f9u,0xffffffffu,0u|0xffffu};
    for(unsigned i=0;i<8u;i++) {pad_ready();answer(open[i]);assert(!visits(0u,9000u,20u));}
    /* The least it takes, and Start as well. */
    pad_ready();answer(0xc8c8f9f1u);assert(visits(0u,5000u,20u));
    /* Answers missing now and then keep it; half a second without one does not. */
    pad_ready();
    for(uint32_t t=0;t<2900u;t+=20u) {if(t%400u<200u) answer(HELD_PAD);else put(ANSWER,0xffffffffu);kui_ce_report_visit(t);assert(!ended);}
    answer(HELD_PAD);assert(visits(2900u,400u,20u));
    pad_ready();assert(!visits(0u,2000u,20u));put(ANSWER,0xffffffffu);assert(!visits(2020u,600u,20u));
    answer(HELD_PAD);assert(!visits(2640u,2900u,20u));
    /* A worker that was away as long. */
    pad_ready();assert(!visits(0u,2000u,20u));kui_ce_report_visit(4000u);assert(!ended);
    /* Port B's controller, or a device in port A's slot, is not it. */
    pad_ready();answer(0xffffffffu);put(ANSWER+0x400u,0x03200008u);put(ANSWER+0x404u,0x01000000u);put(ANSWER+0x408u,HELD_PAD);
    put(ANSWER+0x800u,0x03200008u);put(ANSWER+0x804u,0x01000000u);put(ANSWER+0x808u,HELD_PAD);
    assert(!visits(0u,9000u,20u));
    /* An answer of another kind, or of no length. */
    pad_ready();put(ANSWER,0x03200007u);assert(!visits(0u,9000u,20u));
    pad_ready();put(ANSWER,0x01200008u);assert(!visits(0u,9000u,20u));
    pad_ready();put(ANSWER+4u,0x02000000u);assert(!visits(0u,9000u,20u));
    /* Lists that lead nowhere, and answers outside memory. */
    static const uint32_t lists[]={0u,0x0bffffe0u,0x0d000000u,0x005f6c00u,0x0cffffe0u};
    for(unsigned i=0;i<5u;i++) {pad_ready();mdstar=lists[i];assert(!visits(0u,4000u,20u));}
    pad_ready();put(LIST+36u,0x0d000000u);assert(!visits(0u,4000u,20u));
    pad_ready();put(LIST+36u,0x00000000u);assert(!visits(0u,4000u,20u));
    pad_ready();put(LIST+16u,0x00000002u);assert(!visits(0u,4000u,20u)); /* length differs */
    pad_ready();put(LIST+32u,0x00000001u);put(ANSWER,0u);assert(!visits(0u,4000u,20u));
    /* An endless list is left after 32 frames: frames of nothing. */
    pad_ready();for(unsigned i=0;i<32u;i++) {put(LIST+12u*i,0u);put(LIST+12u*i+8u,0u);}
    rejected_read=0;assert(pad_look()==PAD_UNKNOWN && !rejected_read);
    /* A read of the game's: waited for, a second at most. */
    pad_ready();region.shared.service.pending=1u;assert(!visits(0u,3500u,20u));
    region.shared.service.pending=0u;assert(visits(3520u,40u,20u));
    pad_ready();region.shared.service.pending=1u;at=visits(0u,6000u,20u);assert(at>=4000u && at<=4060u);
    /* The menu's vector no longer the reader's: the game goes on. */
    static const uint32_t bad[]={0x8c001000u,0x8c00d800u,0x8c009005u,0x00000000u,0x8c010000u};
    for(unsigned i=0;i<5u;i++) {pad_ready();vector=bad[i];assert(!visits(0u,9000u,20u));}
    pad_ready();hook[0]=9u;assert(!visits(0u,9000u,20u));
    pad_ready();hook[1]=9u;assert(!visits(0u,9000u,20u));
}

/* ---- the save ---- */
static void sd_start_stream(uint32_t lba,unsigned bytes) {
    sd.streaming=true;sd.stream_lba=lba;sd_clear();sd.selected=true;
    while(bytes--) (void)sd_transfer(NULL,0xff,false);
}
static const struct kui_toy_survey_file survey={{0x5a,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},3u};
static struct kui_armada_ce_excerpt_entry_snapshot shot;
static void sign(void) {seed.crc32=kui_retail_crc32(0u,&seed,60u);}
static void ready(bool high) {
    uint8_t *file=disk+512u*100u;
    memset(&sd,0,sizeof(sd));memset(disk,0xa5,sizeof(disk));
    kui_toy_survey_file_sector(&survey,file);
    for(uint32_t s=0;s<3u;s++) for(uint32_t p=0;p<3u;p++) kui_toy_survey_blank_sector(&survey,s,p,file+512u*(1u+3u*s+p));
    sd.disk=disk;sd.blocks=BLOCKS;sd.high_capacity=high;sd.crc_on=true;
    memcpy(before,disk,sizeof(disk));
    memset(&seed,0,sizeof(seed));
    seed.magic[0]=KUI_CE_REPORT_MAGIC0;seed.magic[1]=KUI_CE_REPORT_MAGIC1;seed.slot=1u;
    seed.high_capacity=high;seed.blocks=BLOCKS;seed.partition_start=63u;seed.partition_end=BLOCKS;
    for(unsigned i=0;i<2u;i++) {seed.lba[i]=100u+1u+3u+1u+i;seed.blank_crc[i]=kui_retail_crc32(0u,disk+512u*seed.lba[i],512u);}
    sign();
    verdict=0;acquired=cycles=0;scr=0x70;ssr=0xe4;stbcr=0;pdtra=0;chcr=0x4911u;port_bad=false;sptr=0x83;
    port_held_now=port_fault=false;port_dies_at=port_bytes=releases=0;
    memset(&shot,0,sizeof(shot));memset(&region,0,sizeof(region));
    for(unsigned i=0;i<5u;i++) {shot.binding[i]=i+1u;shot.trace.counts[i]=0xabc0u+i;}
}
static uint32_t changed(void) {
    uint32_t n=0;
    for(uint32_t i=0;i<BLOCKS;i++) if(memcmp(disk+512u*i,before+512u*i,512u)) {++n;assert(i==seed.lba[0] || i==seed.lba[1]);}
    return n;
}
static const char *page(void) {
    kui_armada_ce_stream_underrun_snapshot(&shot.underrun);
    assert(shot.underrun.rows[6][4]==0x604u);
    return (const char *)(uintptr_t)shot.report_labels[10];
}
static void report_good(void) {
    const char *r=(const char *)disk+512u*seed.lba[0];
    assert(!memcmp(r,KUI_CE_REPORT_HEAD,sizeof(KUI_CE_REPORT_HEAD)-1u));
    assert(!memcmp(r+1024u-(sizeof(KUI_CE_REPORT_TAIL)-1u),KUI_CE_REPORT_TAIL,sizeof(KUI_CE_REPORT_TAIL)-1u));
    for(unsigned i=0;i<1024u;i++) assert(r[i]=='\n' || (r[i]>=' ' && r[i]<0x7f));
    /* Whole rows only, then nothing but spaces to the end. */
    unsigned i=sizeof(KUI_CE_REPORT_HEAD CE1)-1u,end=1024u-(sizeof(KUI_CE_REPORT_TAIL)-1u);
    while(i<end && r[i]!=' ') {
        unsigned values=0,name=0,start=i;
        while(r[i]>='A' && r[i]<='Z') {++name;++i;}
        for(;i<end && r[i]!='\n';i++) values+=r[i]==' ';
        assert(i<end && r[i++]=='\n' && name && name<3u);
        const char *row=r+start;
        assert(values==(name==2u && row[1]=='R'?(unsigned)(sizeof(region.shared.stream.stats)/4u-11u):row[0]=='D'?6u:row[0]=='R'?11u:5u));
    }
    for(;i<end;i++) assert(r[i]==' ');
}
static void saved(void) {
    const char *said=page();
    if(strcmp(said,"REPORT SAVED TO SD - POWER OFF")) {fprintf(stderr,"FAIL %s\n",said);exit(1);}
    assert(changed()==2u);report_good();
    /* The page drawn again asks nothing more of the card. */
    unsigned commands=sd.commands;uint32_t work=sd.work;
    assert(page()==said && page()==said && sd.commands==commands && sd.work==work && acquired==1u+releases);
}
static void refused(const char *why,uint32_t changes) {
    const char *said=page();
    if(strcmp(said,why)) {fprintf(stderr,"FAIL %s, not %s\n",said,why);exit(1);}
    assert(changed()==changes && page()==said);
}
static void saves(const char *leave) {
    for(unsigned high=0;high<2u;high++) {
        /* A card at rest; then one sending a read, stopped at any point of a block. */
        ready(high);saved();assert(!sd.inits);
        for(unsigned at=0;at<1040u;at+=13u) {ready(high);sd_start_stream(700u,at);saved();assert(!sd.inits && sd.stops==1u);}
        /* A card that no longer hears its stop: once from its reset. */
        ready(high);sd_start_stream(700u,100u);sd.deaf=true;saved();assert(sd.inits==1u);
        ready(high);sd.deaf=true;saved();assert(sd.inits==1u);
        /* One write refused, or one lost: both sectors again after the reset. */
        ready(high);sd.refuse_writes=1u;saved();assert(sd.inits==1u);
        ready(high);sd.lose_writes=1u;saved();assert(sd.inits==1u);
        /* A port that stops, at any point of the save: taken anew, once. */
        ready(high);saved();
        for(unsigned at=1;at<=sd.work/8u && at<5000u;at+=7u) {
            ready(high);port_dies_at=at;
            const char *said=page();
            if(!releases) assert(!strcmp(said,verdicts[SAVED]) && port_bytes<at);
            else if(!strcmp(said,verdicts[SAVED])) {assert(releases==1u && sd.inits==1u && changed()==2u);report_good();}
            /* This card waits for the rest of a block cut short: no save, and it says so. */
            else {assert(died_in_block && !strcmp(said,verdicts[CARD]));(void)changed();}
        }
        /* Writes that never succeed, and a card that is gone. */
        ready(high);sd.refuse_writes=9u;refused("NOT SAVED - CARD ERROR",0u);
        ready(high);sd.lose_writes=9u;refused("NOT SAVED - CARD ERROR",0u);
        ready(high);sd.dead=true;refused("NOT SAVED - CARD ERROR",0u);assert(!sd.writes);
        ready(high);port_bad=true;refused("NOT SAVED - CARD ERROR",0u);assert(!sd.commands);
        /* Either sector no longer blank, by one bit: nothing is written. */
        for(unsigned i=0;i<2u;i++) {
            ready(high);disk[512u*seed.lba[i]+300u]^=1u;memcpy(before,disk,sizeof(disk));
            refused("NOT SAVED - ITS SLOT IS NOT BLANK",0u);assert(!sd.writes);
        }
    }
    /* A seed that is not whole, or names a place it may not: the card is not asked. */
    ready(true);seed.lba[0]^=1u;refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!sd.commands && !acquired);
    ready(true);seed.magic[0]=0u;sign();refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!acquired);
    ready(true);memset(&seed,0,sizeof(seed));refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!acquired);
    ready(true);seed.lba[1]=62u;sign();refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!acquired);
    ready(true);seed.partition_end=100u;sign();refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!acquired);
    ready(true);seed.lba[1]=seed.lba[0];sign();refused("NOT SAVED - ITS PLACE WAS LOST",0u);assert(!acquired);
    static const char *const why[]={"NOT SAVED - NO KUI/SURVEY/STREAM.TXT","NOT SAVED - STREAM.TXT IS FULL",
        "NOT SAVED - STREAM.TXT NOT USABLE","NOT SAVED - CARD ERROR","NOT SAVED - ITS PLACE WAS LOST"};
    for(unsigned i=0;i<5u;i++) {ready(true);seed.state=i+1u;sign();refused(why[i],0u);assert(!acquired);}
    for(unsigned i=0;i<VERDICTS;i++) assert(strlen(verdicts[i])<=38u);
    /* The longest rows there are: whole rows, and the end in its place. */
    ready(true);memset(&shot,0xff,sizeof(shot));memset(&region,0xff,sizeof(region));saved();
    /* And every length between. */
    srand(1u);
    for(unsigned n=0;n<300u;n++) {
        ready(true);
        uint32_t *w=(uint32_t *)(void *)&shot;
        for(unsigned i=0;i<sizeof(shot)/4u;i++) w[i]=(uint32_t)rand()>>(unsigned)(rand()%31);
        w=(uint32_t *)(void *)&region.shared.stream.stats;
        for(unsigned i=0;i<sizeof(region.shared.stream.stats)/4u;i++) w[i]=(uint32_t)rand()>>(unsigned)(rand()%31);
        saved();
    }
    /* The rows a usual game leaves, for the tool's own reading. */
    ready(true);
    region.shared.service.diag.read_steps=0x1a2bu;region.shared.service.diag.sectors_read=0x12345u;
    region.shared.stream.stats.blocks=0x48d15u;region.shared.stream.stats.overruns=0x17u;
    for(unsigned i=0;i<6u;i++) for(unsigned j=0;j<5u;j++) {shot.trace.events[i][j]=0x1000u*i+j;shot.trace.samples[i][j]=0x12340u+i;}
    /* The launch record, as the stage writes it. */
    struct kui_toy_survey_launch launch={.build="0123456789ab",.title="EXAMPLE",.title_bytes=7u,.product="T-1",.product_bytes=3u,
        .bootfile="0WINCEOS.BIN",.bootfile_bytes=12u,.region="U",.region_bytes=1u,.reader=1u,.transport=1u};
    kui_toy_survey_launch_sector(&survey,1u,&launch,disk+512u*(seed.lba[0]-1u));memcpy(before,disk,sizeof(disk));
    saved();
    const char *r=(const char *)disk+512u*seed.lba[0];
    static const char *const rows[]={"\nG 1 2 3 4 5\n","\nD 1A2B 12345 0 0 0 0\n","\nN ABC0 ABC1 ABC2 ABC3 ABC4\n","\nU 300 301 302 303 304\n",
        "\nE 5000 5001 5002 5003 5004\n","\nS 12345 12345 12345 12345 12345\n"};
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++) {
        bool found=false;
        for(unsigned j=0;j+strlen(rows[i])<=1024u;j++) if(!memcmp(r+j,rows[i],strlen(rows[i]))) found=true;
        if(!found) {fprintf(stderr,"FAIL row %s\n%.1024s\n",rows[i],r);exit(1);}
    }
    if(leave) {FILE *f=fopen(leave,"wb");assert(f && fwrite(disk+512u*100u,512u,10u,f)==10u && !fclose(f));}
}
int main(int argc,char **argv) {
    holds();saves(argc>1?argv[1]:NULL);
    puts("PASS WinCE CD music saved report: hold, end, save, text (host model; console tests separate)");
    return 0;
}
