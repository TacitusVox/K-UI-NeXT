/* SPDX-License-Identifier: GPL-3.0-only */
/* Card reads that take one block while the next one arrives: about twice the
 * menu's raw read. Every block keeps its CRC16, every sector its header. */
#include "card_io.h"
#include "kui/retail_cursor.h"
#include "../sci_sd_bus.h"
#include "../sci_stream.h"
#define TOKEN_BYTES 300000u             /* about 190 ms of an unanswering card */
#define TRIES 6u
static uint8_t area[2][KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint32_t work;
/* The bus without its block transfers has no clock: count what is sent. */
static uint8_t transfer(void *c,uint8_t data,bool slow) {
    work+=slow?256u:8u;
    return kui_sci_sd_bus()->transfer(c,data,slow);
}
static void select(void *c,bool selected) {kui_sci_sd_bus()->select(c,selected);}
static uint32_t ticks(void *c) {(void)c;return work;}
bool genesis_io_open(struct kui_loader_sd *sd) {
    sd->bus=(struct kui_loader_sd_bus){.select=select,.transfer=transfer,.ticks=ticks};
    return kui_sci_sd_acquire()==KUI_LOADER_SD_OK;
}
bool genesis_io_close(void) {
    kui_sci_sd_release();
    return !kui_sci_sd_faulted();
}
static void store(void *context,uint32_t offset,const uint8_t *from,uint32_t count) {
    uint8_t *to=(uint8_t *)context+offset;
    if(!(((uintptr_t)to|(uintptr_t)from|count)&3u)) {
        uint32_t *t=(void *)to;const uint32_t *f=(const void *)from;
        for(uint32_t n=count/4u;n;n--)*t++=*f++;
    } else while(count--)*to++=*from++;
}
/* feed: what to do with the block wanted now. It names the next one, and how
 * many follow each other from there; zero when there are none. */
struct plan {uint32_t block,run;struct kui_retail_cursor cursor;uint8_t *to;};
static bool feed(struct plan *p,const uint8_t *data) {
    if(p->to) {
        store(p->to,0u,data,512u);p->to+=512u;p->block++;p->run--;return true;
    }
    if(kui_retail_cursor_feed(&p->cursor,data)!=KUI_GAME_OK)return false;
    p->block=p->cursor.block;p->run=p->cursor.done==p->cursor.count?0u:p->cursor.run;
    return true;
}
static int run(const struct kui_loader_sd *sd,struct plan *p) {
    unsigned bad=0u;
    enum kui_sci_stream_result now=kui_sci_stream_open(sd,area[0],area[1],false);
    if(now!=KUI_SCI_STREAM_OK)return -1;
    now=kui_sci_stream_fetch(p->block,TOKEN_BYTES,false);
    while(p->run) {
        const uint32_t block=p->block;
        bool ahead=false;enum kui_sci_stream_result next=KUI_SCI_STREAM_OK;
        const uint8_t *data=NULL;
        if(now==KUI_SCI_STREAM_OK)now=kui_sci_stream_wait();
        if(now==KUI_SCI_STREAM_OK && p->run>1u) {
            ahead=true;next=kui_sci_stream_fetch(block+1u,TOKEN_BYTES,false);
        }
        if(now==KUI_SCI_STREAM_OK)data=kui_sci_stream_take(block,&now);
        if(data) {
            if(!feed(p,data))break;
            bad=0u;
            if(ahead && next==KUI_SCI_STREAM_OK && p->run && p->block==block+1u)continue;
            if(ahead)(void)kui_sci_stream_wait();
            if(p->run)now=kui_sci_stream_fetch(p->block,TOKEN_BYTES,false);
            continue;
        }
        if(ahead)(void)kui_sci_stream_wait();
        if(now==KUI_SCI_STREAM_RESET || ++bad>TRIES)break;
        /* Once more by DMA, then without it. */
        now=kui_sci_stream_fetch(block,TOKEN_BYTES,bad>1u);
    }
    enum kui_sci_stream_result end=kui_sci_stream_stop();
    return p->run || end!=KUI_SCI_STREAM_OK || !kui_sci_sd_healthy()?-1:0;
}
int genesis_io_blocks(const struct kui_loader_sd *sd,uint32_t lba,uint32_t count,uint8_t *to) {
    if(!count || lba>=sd->blocks || count>sd->blocks-lba)return -1;
    struct plan p={.block=lba,.run=count,.to=to};
    return run(sd,&p);
}
int genesis_io_sectors(const struct kui_loader_sd *sd,const struct kui_retail_manifest *m,
    uint32_t lba,uint32_t count,uint8_t *to) {
    for(uint32_t at=0u;at<count;at+=KUI_RETAIL_IMAGE_MAX_SECTORS) {
        uint32_t n=count-at<KUI_RETAIL_IMAGE_MAX_SECTORS?count-at:KUI_RETAIL_IMAGE_MAX_SECTORS;
        if(kui_retail_image_check_validated(m,lba+at,n,KUI_GAME_SECTOR_MODE1)!=KUI_GAME_OK)return -1;
    }
    struct plan p={0};
    if(!count || kui_retail_cursor_begin(&p.cursor,m,lba,count,KUI_GAME_SECTOR_MODE1,store,to)!=KUI_GAME_OK)
        return -1;
    p.block=p.cursor.block;p.run=p.cursor.run;
    return run(sd,&p);
}
