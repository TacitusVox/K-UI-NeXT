/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the card reads of Smash Pack's Genesis start
 * (src/loader/smash_genesis/card_io.c) over a model of the streams below
 * them, which loses, damages and refuses blocks. Not a console result. */
#include "smash_genesis/card_io.h"
#include "sci_sd_bus.h"
#include "sci_stream.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define START 45000u
#define SECTORS 900u
#define BLOCKS ((SECTORS*2352u+511u)/512u)
#define NONE UINT32_MAX
static uint8_t disc[BLOCKS*512u];
static struct kui_retail_manifest map;
static struct {
    uint8_t *area[2],where,held;
    uint32_t flying,ready,kept;              /* blocks */
    unsigned chance,faults,calls;uint32_t dead;
    bool open,lent,reset;
} s;
static uint32_t dice(void) {static uint32_t x=0x2545f491u;x^=x<<13;x^=x>>17;x^=x<<5;return x>>8;}
static bool unlucky(void) {s.calls++;if(dice()%1000u<s.chance) {s.faults++;return true;} return false;}
static void block(uint32_t lba,uint8_t *out) {
    for(unsigned i=1u;i<=map.extent_count;i++) {
        const struct kui_retail_extent *e=&map.slots[i].extent;
        if(lba-e->card_lba<e->blocks) {memcpy(out,disc+(e->file_block+lba-e->card_lba)*512u,512u);return;}
    }
    memset(out,0x99,512u);
}
enum kui_loader_sd_result kui_sci_sd_acquire(void) {assert(!s.lent);s.lent=true;return KUI_LOADER_SD_OK;}
void kui_sci_sd_release(void) {assert(s.lent && !s.open);s.lent=false;}
bool kui_sci_sd_faulted(void) {return false;}
bool kui_sci_sd_healthy(void) {return s.lent;}
const struct kui_loader_sd_bus *kui_sci_sd_bus(void) {return NULL;}
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,uint8_t *a,uint8_t *b,bool unknown) {
    assert(card && s.lent && !s.open && !unknown && !(((uintptr_t)a|(uintptr_t)b)&31u));
    s.open=true;s.area[0]=a;s.area[1]=b;s.where=0;s.flying=s.ready=s.kept=NONE;return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba,uint32_t limit,bool polled) {
    assert(s.open && s.flying==NONE && limit);
    if(s.reset) return KUI_SCI_STREAM_RESET;
    if(lba==s.dead) return KUI_SCI_STREAM_TOKEN;
    if(unlucky()) return dice()&1u?KUI_SCI_STREAM_TOKEN:KUI_SCI_STREAM_COMMAND;
    /* The area beside the block that still waits to be taken. */
    s.where=s.ready!=NONE?s.held^1u:s.where^1u;
    if(s.ready==NONE) s.kept=NONE;
    memset(s.area[s.where],0xee,KUI_SCI_STREAM_AREA_BYTES);
    s.flying=lba;
    if(polled) {block(lba,s.area[s.where]);s.ready=lba;s.held=s.where;s.flying=NONE;}
    return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_sci_stream_wait(void) {
    assert(s.open);
    if(s.flying==NONE) return KUI_SCI_STREAM_OK;
    uint32_t lba=s.flying;s.flying=NONE;
    if(unlucky()) return KUI_SCI_STREAM_OVERRUN;
    block(lba,s.area[s.where]);s.ready=lba;s.held=s.where;return KUI_SCI_STREAM_OK;
}
const uint8_t *kui_sci_stream_take(uint32_t lba,enum kui_sci_stream_result *result) {
    assert(s.open);
    if(s.ready!=lba) {*result=KUI_SCI_STREAM_PENDING;return NULL;}
    s.ready=NONE;
    if(unlucky()) {*result=KUI_SCI_STREAM_CRC;return NULL;}
    s.kept=lba;*result=KUI_SCI_STREAM_OK;return s.area[s.held];
}
enum kui_sci_stream_result kui_sci_stream_stop(void) {
    assert(s.open);s.open=false;s.flying=NONE;return s.reset?KUI_SCI_STREAM_RESET:KUI_SCI_STREAM_OK;
}
static void make(void) {
    for(size_t i=0u;i<sizeof(disc);i++) disc[i]=(uint8_t)dice();
    for(uint32_t n=0u;n<SECTORS;n++) {
        uint8_t *p=disc+n*2352u;uint32_t fad=START+n+150u,t[3]={fad/4500u,fad/75u%60u,fad%75u};
        memset(p,0xff,12u);p[0]=p[11]=0u;
        for(unsigned i=0u;i<3u;i++) p[12u+i]=(uint8_t)(t[i]/10u<<4|t[i]%10u);
        p[15]=1u;
    }
    map.card_sectors=map.partition_end=500000u;map.track_count=1u;map.extent_count=6u;
    map.session_lba=map.boot_lba=START;map.boot_bytes=2048u;
    map.slots[0].track=(struct kui_retail_track){START,START+SECTORS,1u,6u,4u};
    uint32_t at=0u;
    for(unsigned i=0u;i<6u;i++) {
        uint32_t n=i==5u?BLOCKS-at:i==2u?1u:300u+i*111u;
        map.slots[1u+i].extent=(struct kui_retail_extent){at,1000u+(i*7u%6u)*50000u+(5u-i)*40u,n};at+=n;
    }
}
int main(void) {
    static uint8_t out[140u*2048u+64u];
    make();
    struct kui_loader_sd sd={.blocks=500000u,.high_capacity=true,.ready=true};
    unsigned good=0u,lost=0u,repaired=0u;
    static const unsigned chances[]={0u,5u,60u,300u};
    for(unsigned c=0u;c<4u;c++) for(unsigned turn=0u;turn<400u;turn++) {
        uint32_t lba=dice()%SECTORS,count=1u+dice()%(turn&1u?16u:140u);
        if(count>SECTORS-lba) count=SECTORS-lba;
        unsigned shift=turn%7u?0u:1u+turn%3u;
        s.chance=chances[c];s.faults=0u;s.dead=NONE;s.reset=false;
        memset(out,0x5c,sizeof(out));assert(genesis_io_open(&sd));
        int result=genesis_io_sectors(&sd,&map,START+lba,count,out+shift);
        assert(genesis_io_close());
        if(!s.faults) assert(!result);
        if(result) {lost++;continue;}
        for(uint32_t n=0u;n<count;n++) assert(!memcmp(out+shift+n*2048u,disc+(lba+n)*2352u+16u,2048u));
        assert(out[shift+count*2048u]==0x5c && (!shift || out[shift-1u]==0x5c));
        good++;repaired+=s.faults!=0u;
    }
    assert(lost && repaired>500u);
    /* A few faults never cost a read: seven in a row on one block do. */
    s.chance=0u;
    for(unsigned way=0u;way<2u;way++) {
        s.dead=way?NONE:map.slots[2].extent.card_lba+5u;s.reset=way;s.calls=0u;
        assert(genesis_io_open(&sd));
        assert(genesis_io_sectors(&sd,&map,START,200u,out)==-1);
        assert(genesis_io_close());assert(s.calls<5000u);
    }
    s.reset=false;s.dead=NONE;
    /* Blocks as they lie on the card; and what is refused before any access. */
    assert(genesis_io_open(&sd));
    for(uint32_t count=1u;count<=64u;count+=21u) {
        uint8_t want[512];assert(!genesis_io_blocks(&sd,map.slots[2].extent.card_lba-3u,count,out));
        for(uint32_t i=0u;i<count;i++) {block(map.slots[2].extent.card_lba-3u+i,want);assert(!memcmp(want,out+i*512u,512u));}
    }
    s.calls=0u;
    assert(genesis_io_blocks(&sd,499999u,2u,out)==-1 && genesis_io_blocks(&sd,500000u,1u,out)==-1 &&
        genesis_io_blocks(&sd,0u,0u,out)==-1 && genesis_io_sectors(&sd,&map,START+SECTORS-1u,2u,out)==-1 &&
        genesis_io_sectors(&sd,&map,START-1u,1u,out)==-1 && genesis_io_sectors(&sd,&map,START,0u,out)==-1 && !s.calls);
    /* A sector with another mode is refused, as by K-UI's other readers. */
    disc[20u*2352u+15u]=2u;
    assert(genesis_io_sectors(&sd,&map,START,20u,out)==0 && genesis_io_sectors(&sd,&map,START+19u,2u,out)==-1);
    assert(genesis_io_close());
    printf("the card reads: %u right, %u of them after faults; %u given up\n",good,repaired,lost);
    return 0;
}
