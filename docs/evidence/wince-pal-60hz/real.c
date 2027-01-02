/* SPDX-License-Identifier: GPL-3.0-only */
/* Changes in a game's own program (include/kui/armada_ce_program_change.h),
 * both halves, for the changes of the switches it is built with.
 * PROGRAM_STAGE: the cold stage's search on an authored ISO 9660 image in
 * scattered extents; its seed goes to a file. Otherwise: the controller's
 * transport takes that seed over and changes the received blocks. */
#include "kui/retail_image.h"
#include "retail_storage.h"
#include "retail_boot.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/armada_ce_program_change.h"

/* The authored programs hold the first change's code and the last one's. */
static const struct kui_ce_program_change *const change_of[2]={
    &kui_ce_program_changes[0],&kui_ce_program_changes[KUI_CE_PROGRAM_CHANGES-1u]};

#ifdef PROGRAM_STAGE
#define SECTORS 2600u
#define BLOCKS (SECTORS*2352u/512u*2u+4000u)
static uint8_t disc[SECTORS*2048u],*disk;
static struct kui_retail_manifest manifest;
static struct kui_retail_image image;
static struct kui_retail_storage card;
static bool owned;static unsigned fail_proof,bad_block,bad_reads;
static uint8_t raw_boot[16u*2352u];
static uint32_t gap[16];
static int real_block(uint32_t lba,uint8_t out[512]);
#undef KUI_CE_PROGRAM_SEED_P2
#define KUI_CE_PROGRAM_SEED_P2 ((uintptr_t)gap)
static uint32_t word(const uint8_t *p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4u;i++) p[i]=(uint8_t)(v>>(8u*i));}
enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *s) {assert(s==&card && !owned);owned=true;return KUI_LOADER_SD_OK;}
enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *s,uint32_t lba,uint32_t n,uint8_t out[512]) {
    assert(s==&card && owned && n==1u);
    if(fail_proof) {fail_proof--;return KUI_LOADER_SD_TIMEOUT;}
    return real_block(lba,out)?KUI_LOADER_SD_TIMEOUT:KUI_LOADER_SD_OK;
}
enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *s) {assert(s==&card);return KUI_LOADER_SD_OK;}
void kui_retail_storage_release(struct kui_retail_storage *s) {assert(s==&card && owned);owned=false;}
static char shown[2][64];static unsigned lines;
void retail_display_line(const char *text) {snprintf(shown[lines++&1u],64u,"%s",text);}
static int block_read(void *c,uint32_t lba,uint8_t out[512]) {
    (void)c;assert(lba<BLOCKS);
    if(bad_block && lba==bad_block) {bad_reads++;return -1;}
    memcpy(out,disk+(size_t)lba*512u,512u);return 0;
}
static void load_sectors(uint32_t lba,uint32_t sectors,uint32_t file_bytes,uint8_t *out) {
    (void)file_bytes;
    assert(sectors && sectors<=16u && kui_retail_image_read(&image,lba,sectors,KUI_GAME_SECTOR_MODE1,out,sectors*2048u)==KUI_GAME_OK);
}
#include "/home/user/K-UI-NeXT/src/loader/armada_ce_program_stage.inc"

#define BASE 45000u
static uint8_t *sector(uint32_t lba) {assert(lba>=BASE && lba<BASE+SECTORS);return disc+(size_t)(lba-BASE)*2048u;}
static uint32_t entry(uint32_t dir,uint32_t at,const char *name,uint32_t lba,uint32_t bytes,bool folder) {
    uint32_t length=(uint32_t)strlen(name),size=(33u+length+1u)&~1u;
    if(at%2048u+size>2048u) at=(at+2047u)&~2047u;
    uint8_t *r=sector(dir)+at;
    r[0]=(uint8_t)size;put(r+2,lba);put(r+10,bytes);r[25]=folder?2u:0u;r[32]=(uint8_t)length;memcpy(r+33,name,length);
    return at+size;
}
static void code_to(uint8_t *to,unsigned which) {memcpy(to,change_of[which]->code,change_of[which]->halfwords*2u);}
static void code_at(uint32_t lba,uint32_t at) {code_to(sector(lba)+at,0u);}
/* The disc on the card, its one raw data track in pieces out of order. */
static void press(bool cooked) {
    static uint8_t *file;
    uint32_t stride=cooked?2048u:2352u,bytes=SECTORS*stride,lead=cooked?0u:77u,blocks=(bytes+lead+511u)/512u;
    free(file);file=calloc(blocks,512u);assert(file);
    for(uint32_t s=0;s<SECTORS;s++) {
        uint8_t *p=file+lead+s*stride;
        if(!cooked) {
            memset(p+1,255,10);p[15]=1u;
            uint32_t a=BASE+s+150u;p[12]=(uint8_t)(a/4500u/10u<<4|a/4500u%10u);p[13]=(uint8_t)(a/75u%60u/10u<<4|a/75u%60u%10u);p[14]=(uint8_t)(a%75u/10u<<4|a%75u%10u);
            p+=16;
        }
        memcpy(p,disc+s*2048u,2048u);
    }
    memset(&manifest,0,sizeof(manifest));memset(disk,0xee,(size_t)BLOCKS*512u);
    manifest.card_sectors=BLOCKS;manifest.partition_start=10u;manifest.partition_end=BLOCKS;
    manifest.storage_transport=KUI_STORAGE_SCI;manifest.reader=KUI_RETAIL_READER_ASYNC;
    manifest.track_count=1u;manifest.session_lba=BASE;manifest.boot_lba=BASE+40u;manifest.boot_bytes=2048u;
    strcpy(manifest.title,"Program");strcpy(manifest.bootfile,"0WINCEOS.BIN");
    struct kui_retail_track *t=&manifest.slots[0].track;
    *t=(struct kui_retail_track){.start_lba=BASE,.end_lba=BASE+SECTORS,.first_extent=(uint16_t)(1u|lead<<8),
        .control=(uint8_t)(4u|(cooked?KUI_RETAIL_TRACK_COOKED:0u))};
    for(uint32_t n=0;n<blocks;) {
        uint32_t take=blocks-n>701u?701u:blocks-n,i=t->extent_count++,at=100u+(i&1u?BLOCKS/2u:0u)+(i>>1)*701u;
        assert(1u+i<KUI_RETAIL_MANIFEST_SLOTS && at+take<=BLOCKS);
        manifest.slots[1u+i].extent=(struct kui_retail_extent){n,at,take};
        memcpy(disk+(size_t)at*512u,file+(size_t)n*512u,(size_t)take*512u);n+=take;
    }
    manifest.extent_count=t->extent_count;
    assert(kui_retail_image_init(&image,&manifest,block_read,NULL)==KUI_GAME_OK);
}
#include <unistd.h>
#include <fcntl.h>
/* real OUT track3.iso start end track6.iso start end : raw sectors made from the cooked tracks as they are asked for */
static int fd[2];static uint32_t from[2],to[2],card_at[2];
static int real_block(uint32_t lba,uint8_t out[512]) {
    for(unsigned k=0;k<2u;k++) {
        uint64_t size=(uint64_t)(to[k]-from[k])*2352u;
        if(lba<card_at[k] || (uint64_t)(lba-card_at[k])*512u>=size) continue;
        uint64_t at=(uint64_t)(lba-card_at[k])*512u;
        for(unsigned n=0;n<512u;) {
            uint32_t s=(uint32_t)((at+n)/2352u),p=(uint32_t)((at+n)%2352u);static uint8_t raw[2352];static uint32_t have=~0u;static unsigned which=9u;
            if(have!=s || which!=k) {
                memset(raw,0,sizeof(raw));memset(raw+1,255,10);raw[15]=1u;
                uint32_t a=from[k]+s+150u;raw[12]=(uint8_t)(a/4500u/10u<<4|a/4500u%10u);raw[13]=(uint8_t)(a/75u%60u/10u<<4|a/75u%60u%10u);raw[14]=(uint8_t)(a%75u/10u<<4|a%75u%10u);
                if(s<to[k]-from[k]) assert(pread(fd[k],raw+16,2048u,(off_t)s*2048)>=0);
                have=s;which=k;
            }
            unsigned take=2352u-p<512u-n?2352u-p:512u-n;memcpy(out+n,raw+p,take);n+=take;
        }
        return 0;
    }
    return -1;
}
static int real_read(void *c,uint32_t lba,uint8_t out[512]) {(void)c;return real_block(lba,out);}
int main(int argc,char **argv) {
    assert(argc==8);
    memset(&manifest,0,sizeof(manifest));
    manifest.partition_start=10u;manifest.storage_transport=KUI_STORAGE_SCI;manifest.reader=KUI_RETAIL_READER_ASYNC;
    manifest.track_count=2u;manifest.session_lba=45000u;strcpy(manifest.title,"Real");strcpy(manifest.bootfile,"0WINCEOS.BIN");
    uint32_t at=5000u;
    for(unsigned k=0;k<2u;k++) {
        fd[k]=open(argv[2+3*k],O_RDONLY);assert(fd[k]>=0);from[k]=(uint32_t)atoi(argv[3+3*k]);to[k]=(uint32_t)atoi(argv[4+3*k]);
        uint32_t blocks=(uint32_t)(((uint64_t)(to[k]-from[k])*2352u+511u)/512u);card_at[k]=at;
        manifest.slots[k].track=(struct kui_retail_track){.start_lba=from[k],.end_lba=to[k],.first_extent=(uint16_t)(2u+k),.extent_count=1u,.control=4u};
        manifest.slots[2u+k].extent=(struct kui_retail_extent){0u,at,blocks};at+=blocks+333u;
    }
    manifest.extent_count=2u;manifest.card_sectors=manifest.partition_end=at;manifest.boot_lba=from[1];manifest.boot_bytes=2048u;
    enum kui_game_result r=kui_retail_image_init(&image,&manifest,real_read,NULL);
    if(r!=KUI_GAME_OK) {printf("image %d\n",(int)r);return 1;}
    program_stage_prepare();const struct kui_ce_program_seed *s=(const void *)gap;
    printf("places %u, found %u, files %u, KiB %u: %s\n",s->count,s->found,s->files,s->kib,shown[1]);
    FILE *f=fopen(argv[1],"wb");assert(f);assert(fwrite(gap,64u,1u,f)==1u);
    for(unsigned i=0;i<s->count;i++) {
        uint8_t b[512];assert(!real_block(s->place[i].card_lba,b));assert(fwrite(b,512u,1u,f)==1u);
        unsigned k=s->place[i].card_lba>=card_at[1];
        printf("  change %u at card block %u byte %u: track %u, its block %u\n",s->place[i].change,s->place[i].card_lba,s->place[i].at,k?6u:3u,s->place[i].card_lba-card_at[k]);
    }
    fclose(f);return 0;
}
#else
#include "/home/user/K-UI-NeXT/src/loader/armada_ce_stream_transport.c"
static struct kui_ce_program_seed seed;
const struct kui_ce_program_seed *kui_ce_program_test_seed(void) {return &seed;}
static struct kui_retail_async_region region;
static uint8_t original[2][512],area[520];
static enum kui_sci_stream_result answer;static unsigned takes;
static const uint8_t *take(uint32_t lba,enum kui_sci_stream_result *r) {
    assert(lba==region.engine.cursor.block);
    ++takes;*r=answer;
    return answer==KUI_SCI_STREAM_OK?area:NULL;
}
static bool yes(void) {return true;}
static bool no(void) {return false;}
static bool ready(uint32_t l) {(void)l;return false;}
static void nothing(void) {}
static void budget(bool b) {(void)b;}
static enum kui_sci_stream_result poll(bool b) {(void)b;return KUI_SCI_STREAM_OK;}
static enum kui_sci_stream_result wait_(void) {return KUI_SCI_STREAM_OK;}
static enum kui_sci_stream_result fetch(uint32_t a,uint32_t b,bool c) {(void)a;(void)b;(void)c;return KUI_SCI_STREAM_OK;}
static void reading(uint32_t lba) {
    region.engine.active=1u;region.engine.failed=0u;region.shared.service.pending=1u;
    region.engine.token=region.shared.service.token=9u;region.engine.cursor.block=lba;region.engine.cursor.run=1u;
}
static struct kui_armada_ce_stream_data_take visit(uint32_t lba) {
    struct kui_armada_ce_stream_data_take q={lba,KUI_SCI_STREAM_PENDING,0u,NULL};
    reading(lba);
    uint32_t r=kui_armada_ce_stream_transport_event(KUI_ARMADA_CE_STREAM_BUS_DATA_TAKE,(uintptr_t)&q);
    assert(r==q.copied);return q;
}
static void attach(void) {
    struct kui_armada_ce_stream_bus bus={.version=KUI_ARMADA_CE_STREAM_BUS_VERSION,.bytes=sizeof(bus),.region=&region,
        .open=yes,.hook=nothing,.unhook=nothing,.wake=nothing,.busy=no,.ready=ready,.poll=poll,.wait=wait_,.fetch=fetch,
        .take=take,.discard=nothing,.token_budget=budget};
    kui_armada_ce_stream_transport_test_reset();memset(&program,0,sizeof(program));takes=0u;
    region.engine.token=9u;
    assert(kui_armada_ce_stream_transport_event(KUI_ARMADA_CE_STREAM_BUS_ATTACH,(uintptr_t)&bus)==1u);
}
int main(int argc,char **argv) {
    assert(argc==3);uint8_t block[3][512];memset(block,0,sizeof(block));
    FILE *f=fopen(argv[1],"rb");assert(f && fread(&seed,64u,1u,f)==1u && fread(block,512u,3u,f)>=seed.count && !fclose(f));
    attach();f=fopen(argv[2],"wb");assert(f);
    for(unsigned i=0;i<seed.count;i++) {
        memcpy(area,block[i],512u);answer=KUI_SCI_STREAM_OK;
        struct kui_armada_ce_stream_data_take q=visit(seed.place[i].card_lba);assert(q.copied && q.result==KUI_SCI_STREAM_OK);
        assert(fwrite(q.block,512u,1u,f)==1u);
    }
    uint32_t c[5];kui_armada_ce_stream_transport_program(c);printf("controller: known %u changed %u refused %u\n",c[0],c[1],c[2]);
    return fclose(f);
}
#endif
