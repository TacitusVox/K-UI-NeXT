/* SPDX-License-Identifier: GPL-3.0-only */
/* The compressed sector timing job on the PC: real job, codecs, FatFs and
 * volume scan. This file plays the card's bus and the clock. */
#define _POSIX_C_SOURCE 200809L
#include "../src/bootmeasure/boot_measure.h"
#include "platform.h"
#include "boot_storage.h"
#include "kui/media.h"
#include "kui/shell_font.h"
#include "kui/storage.h"
#include "ff.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t us=2000,stop_at;
static FILE *card;
static uint64_t card_blocks;
static const char *fault="";
static char lines[400][256];
static unsigned line_count,open_now,reports,reads;
static bool is(const char *name) {return !strcmp(fault,name);}

uint64_t timer_us_gettime64(void) {return ++us;}
uint64_t timer_ms_gettime64(void) {return ++us/1000u;}
void thd_sleep(unsigned ms) {us+=ms*1000u;}
uint32_t kui_clock_fattime(void) {return 0;}
bool kui_cancelled(void) {return stop_at && us>=stop_at;}
void kui_log(const char *format,...) {
    va_list args;va_start(args,format);
    assert(line_count<sizeof(lines)/sizeof(lines[0]));
    int n=vsnprintf(lines[line_count++],sizeof(lines[0]),format,args);va_end(args);
    assert(n>=0 && (size_t)n<sizeof(lines[0]));
}
void *__real_aligned_alloc(size_t alignment,size_t bytes);
void *__wrap_aligned_alloc(size_t alignment,size_t bytes) {
    assert(bytes%alignment==0);
    return is("room")?NULL:__real_aligned_alloc(alignment,bytes);
}
static uint64_t blocks(void *ctx) {(void)ctx;return card_blocks;}
static int card_read(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;assert(open_now && block<card_blocks && count<=card_blocks-block);
    us+=350u*count;
    if(++reads>400u && is("cardread")) return -1;
    return fseeko(card,(off_t)block*512,SEEK_SET) || fread(data,512,count,card)!=count?-1:0;
}
bool kui_boot_read_open(unsigned transport,struct kui_media_ops *raw) {
    assert(transport==KUI_STORAGE_SCI && !open_now);
    if(is("cardopen")) return false;
    open_now=1;
    *raw=(struct kui_media_ops){.blocks=blocks,.read=card_read};   /* no write at all */
    return true;
}
void kui_sd_disconnect(void) {assert(open_now);open_now=0;}
bool kui_boot_storage_halted(void) {return false;}
unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
void kui_sd_set_params(unsigned transport,bool crc) {assert(transport==KUI_STORAGE_SCI && crc && !open_now);}
static void save_report(const char *trigger,const char *outcome,bool automatic) {
    assert(automatic && !open_now && !kui_measure_quiet);
    if(kui_cancelled() || is("nosave")) return;
    ++reports;
    kui_measure_saved("/KUI/probes/p0001/diagnostics.txt");
    kui_log("Report saved (%s: %s)",trigger,outcome);
}
#include "measure_operation.inc"

int main(int argc,char **argv) {
    assert(argc==4);
    card=fopen(argv[1],"rb");fault=argv[2];
    assert(card && !fseeko(card,0,SEEK_END));
    card_blocks=(uint64_t)ftello(card)/512u;
    if(is("stop")) stop_at=us+(uint64_t)atoll(argv[3]);
    measure_operation();
    const unsigned page=line_count;
    kui_measure_finish();
    assert(!kui_measure_quiet && !open_now && line_count-page<=12u);
    for(unsigned i=page;i<line_count;i++)
        if(strlen(lines[i])>76u || kui_shell_font_width(lines[i],false)>598u-42u) fprintf(stderr,"too wide: %s\n",lines[i]);
    for(unsigned i=page;i<line_count;i++)
        assert(strlen(lines[i])<=76u && kui_shell_font_width(lines[i],false)<=598u-42u);
    for(unsigned i=0;i<line_count;i++) printf("%s%s\n",i==page?"--- closing page ---\n":"",lines[i]);
    printf("--- %u reports, %llu us\n",reports,(unsigned long long)us);
    return 0;
}
