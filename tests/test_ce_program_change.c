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
#undef KUI_CE_PROGRAM_SEED_P2
#define KUI_CE_PROGRAM_SEED_P2 ((uintptr_t)gap)
static uint32_t word(const uint8_t *p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4u;i++) p[i]=(uint8_t)(v>>(8u*i));}
enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *s) {assert(s==&card && !owned);owned=true;return KUI_LOADER_SD_OK;}
enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *s,uint32_t lba,uint32_t n,uint8_t out[512]) {
    assert(s==&card && owned && n==1u && lba<BLOCKS);
    if(fail_proof) {fail_proof--;return KUI_LOADER_SD_TIMEOUT;}
    memcpy(out,disk+(size_t)lba*512u,512u);return KUI_LOADER_SD_OK;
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
#include "../src/loader/armada_ce_program_stage.inc"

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
int main(int argc,char **argv) {
    assert(argc==2);
    disk=malloc((size_t)BLOCKS*512u);assert(disk);
    uint8_t *pvd=sector(BASE+16u);
    pvd[0]=1;memcpy(pvd+1,"CD001",5);put(pvd+158,BASE+20u);put(pvd+166,4096u);
    uint32_t at=entry(BASE+20u,0u,"\0",BASE+20u,4096u,true);
    at=entry(BASE+20u,at,"\1",BASE+20u,4096u,true);
    for(unsigned i=0;i<50u;i++) {char name[24];snprintf(name,sizeof(name),"FILLER%02u.DAT;1",i);at=entry(BASE+20u,at,name,BASE+500u,90000u,false);}
    assert(at>2048u); /* what matters stands in the directory's second sector */
    at=entry(BASE+20u,at,"APPS",BASE+30u,2048u,true);
    at=entry(BASE+20u,at,"GAME.EXE;1",BASE+100u,300001u,false);
    at=entry(BASE+20u,at,"SMALL.DLL;1",BASE+400u,9000u,false);
    at=entry(BASE+20u,at,"OUT.DLL;1",BASE+SECTORS-2u,90000u,false);
    at=entry(BASE+20u,at,"COPY.BIN;1",BASE+600u,90000u,false);
    (void)entry(BASE+30u,0u,"movie.dll;1",BASE+700u,70000u,false);
    code_at(BASE+400u,64u);code_at(BASE+600u,64u);code_at(BASE+500u,64u); /* not searched */
    /* One whose changed bytes are a sector's, and a chunk's, last; and a plain
     * one. Their places in the disc as the game reads it: */
    uint8_t *game=sector(BASE+100u);
    const struct kui_ce_program_change *const a=change_of[0],*const b=change_of[1];
    uint8_t *const place[2]={game+8u*2048u-2u*a->changed,sector(BASE+700u)+0x1fbau+2u*b->first};
    code_to(place[0]-2u*a->first,0u);code_to(place[1]-2u*b->first,1u);
    code_to(game+300001u+1u,0u); /* past the file's end */
    memcpy(game+50000u,a->code,a->halfwords*2u-2u); /* not all of it */
    const struct kui_ce_program_seed *s=(const void *)gap;
    for(unsigned cooked=0;cooked<2u;cooked++) {
        press(cooked!=0u);
        program_stage_prepare();
        assert(s->magic[0]==KUI_CE_PROGRAM_MAGIC0 && s->crc32==kui_retail_crc32(0u,s,60u));
        assert(s->count==2u && s->found==2u && s->files==2u && s->kib==(300001u+70000u+1023u)/1024u);
        assert(s->place[0].change==0u && s->place[1].change==KUI_CE_PROGRAM_CHANGES-1u);
        assert(!strcmp(shown[1],KUI_CE_PROGRAM_NAME ": ON"));
        FILE *f=fopen(argv[1],"wb");assert(f && fwrite(gap,64u,1u,f)==1u);
        for(unsigned i=0;i<2u;i++) assert(fwrite(disk+(size_t)s->place[i].card_lba*512u,512u,1u,f)==1u);
        assert(!fclose(f));
        /* Changing those card bytes changes those bytes of the disc, no others. */
        for(unsigned i=0;i<2u;i++) {
            uint8_t *c=disk+(size_t)s->place[i].card_lba*512u+s->place[i].at;
            assert(!memcmp(c,change_of[i]->code+change_of[i]->first,change_of[i]->changed*2u));
            memcpy(c,change_of[i]->now,change_of[i]->changed*2u);
        }
        assert(kui_retail_image_init(&image,&manifest,block_read,NULL)==KUI_GAME_OK);
        static uint8_t now[2048];
        for(unsigned i=0;i<2u;i++) memcpy(place[i],change_of[i]->now,change_of[i]->changed*2u);
        for(uint32_t l=BASE;l<BASE+SECTORS;l++) {load_sectors(l,1u,2048u,now);assert(!memcmp(now,sector(l),2048u));}
        for(unsigned i=0;i<2u;i++) memcpy(place[i],change_of[i]->code+change_of[i]->first,change_of[i]->changed*2u);
        /* Changed bytes in two card blocks, or in two sectors: that place is left out. */
        unsigned split=0;
        for(unsigned i=0;i<2u;i++) {
            const struct kui_ce_program_change *const c=change_of[i];
            uint32_t bytes=c->changed*2u,card_lba,byte;
            for(uint32_t at=32u;at+bytes<=2048u;at+=2u) {
                assert(program_place(BASE+130u,at,&card_lba,&byte));
                if(byte+bytes<=512u) continue;
                code_to(sector(BASE+130u)+at-2u*c->first,i);split++;break;
            }
            if(c->changed>1u) {code_to(sector(BASE+140u)-2u*c->first-2u,i);split++;}
        }
        press(cooked!=0u);program_stage_prepare();
        assert(s->count==2u && s->found==2u && (split || (cooked && a->changed==1u && b->changed==1u)));
        memset(sector(BASE+130u),0,2048u);memset(sector(BASE+139u),0,4096u);press(cooked!=0u);
        /* A place that does not read back is left alone. */
        fail_proof=1u;program_stage_prepare();assert(s->count==1u && s->found==1u);
        /* A file's sector that the card does not give: that file is left out. */
        uint32_t card_lba,byte;assert(program_place(BASE+104u,0u,&card_lba,&byte));
        bad_block=card_lba;program_stage_prepare();assert(bad_reads && s->count==1u && s->found==1u && s->files==2u);bad_block=bad_reads=0u;
        /* Nor one that is no sector of that place: its address is wrong. */
        if(!cooked) {
            uint32_t at=(103u*2352u+77u+13u);assert(program_track(BASE+103u,1u));
            for(uint32_t i=0;i<manifest.extent_count;i++) {
                const struct kui_retail_extent *e=&manifest.slots[1u+i].extent;
                if(at/512u>=e->file_block && at/512u-e->file_block<e->blocks) {
                    uint8_t *c=disk+(size_t)(e->card_lba+at/512u-e->file_block)*512u+at%512u;
                    *c^=1u;program_stage_prepare();assert(s->count==1u && s->found==1u);*c^=1u;
                }
            }
        }
    }
    /* Too many: none. */
    for(unsigned i=0;i<4u;i++) code_at(BASE+110u+i,0u);
    press(false);program_stage_prepare();
    assert(s->count==0u && s->found==6u);
    assert(!strcmp(shown[1],KUI_CE_PROGRAM_NAME ": NOTHING TO CHANGE"));
    /* No file system: nothing, and no stop. */
    pvd[1]='X';press(false);program_stage_prepare();
    assert(s->files==0u);
    /* Broken directory numbers stay inside the disc. */
    pvd[1]='C';srand(7);
    for(unsigned n=0;n<300u;n++) {
        for(unsigned i=0;i<40u;i++) sector(BASE+20u)[(unsigned)rand()%4096u]=(uint8_t)rand();
        if(n%16u==0u) press(false);
        program_stage_prepare();
    }
    printf("PASS program changes (%u): the stage's search\n",(unsigned)KUI_CE_PROGRAM_CHANGES);return 0;
}
#else
#include "../src/loader/armada_ce_stream_transport.c"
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
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f && fread(&seed,64u,1u,f)==1u && fread(original,1024u,1u,f)==1u && !fclose(f));
    attach();
    uint32_t c[5];uint8_t want[512];
    for(unsigned i=0;i<2u;i++) {
        uint32_t lba=seed.place[i].card_lba,at=seed.place[i].at,bytes=change_of[i]->changed*2u;
        assert(!memcmp(original[i]+at,change_of[i]->code+change_of[i]->first,bytes));
        memcpy(want,original[i],512u);memcpy(want+at,change_of[i]->now,bytes);
        memcpy(area,original[i],512u);answer=KUI_SCI_STREAM_OK;
        struct kui_armada_ce_stream_data_take q=visit(lba);
        assert(q.copied && q.result==KUI_SCI_STREAM_OK && !memcmp(q.block,want,512u) && !memcmp(area,original[i],512u));
        /* The visits before the take find it in, or not yet. */
        for(unsigned late=0;late<2u;late++) {
            reading(lba);answer=late?KUI_SCI_STREAM_PENDING:KUI_SCI_STREAM_OK;
            (void)kui_armada_ce_stream_transport_event(KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH,0u);
            unsigned before=takes;answer=KUI_SCI_STREAM_OK;q=visit(lba);
            assert(q.copied && !memcmp(q.block,want,512u) && takes==before+late);
        }
        /* One not in yet at the take itself: the reader's own take says so too. */
        answer=KUI_SCI_STREAM_PENDING;q=visit(lba);assert(!q.copied && !t.held[0].used && !t.held[1].used);
        /* A block that failed its checksum is the reader's to read again. */
        answer=KUI_SCI_STREAM_CRC;q=visit(lba);assert(q.copied && !q.block && q.result==KUI_SCI_STREAM_CRC);
        /* Other contents in its place: untouched. */
        answer=KUI_SCI_STREAM_OK;memset(area,0x77,512u);q=visit(lba);
        for(unsigned k=0;k<512u;k++) assert(q.block[k]==0x77u);
        /* Nor when only the last of those bytes differs: all of them, or none. */
        memcpy(area,original[i],512u);area[at+bytes-1u]^=0x40u;q=visit(lba);assert(q.copied && !memcmp(q.block,area,512u));
        /* A block the music's worker kept for the game. */
        memcpy(t.held[1].bytes,original[i],512u);t.held[1].used=1u;t.held[1].lba=lba;t.held[1].result=KUI_SCI_STREAM_OK;
        unsigned before=takes;q=visit(lba);assert(q.block==t.held[1].bytes && !memcmp(q.block,want,512u) && takes==before);
        /* Both places taken: the worker's two blocks go first. */
        t.held[0].used=t.held[1].used=1u;t.held[0].lba=t.held[1].lba=lba+50u;
        before=takes;q=visit(lba);assert(!q.copied && takes==before);t.held[0].used=t.held[1].used=0u;
        /* Another request: what was held for the last is gone. */
        memcpy(area,original[i],512u);reading(lba);
        (void)kui_armada_ce_stream_transport_event(KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH,0u);assert(t.held[0].used+t.held[1].used==1u);
        region.engine.token=10u;region.engine.cursor.block=1u;
        (void)kui_armada_ce_stream_transport_event(KUI_ARMADA_CE_STREAM_BUS_IDLE,0u);assert(!t.held[0].used && !t.held[1].used);
    }
    kui_armada_ce_stream_transport_program(c);
    assert(c[0]==2u && c[1]==10u && c[2] && c[3]==2u && c[4]);
    /* Every other block: the reader's own take, as before. */
    unsigned before=takes;struct kui_armada_ce_stream_data_take q=visit(seed.place[0].card_lba+1u);
    assert(!q.copied && !q.block && takes==before);
    /* Two places in one block. */
    const struct kui_ce_program_seed kept=seed;
    memset(area,0,512u);memset(want,0,512u);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_ce_program_change *const k=change_of[i];
        uint32_t at=40u+200u*i,first=at+2u*k->first;
        memcpy(area+at,k->code,k->halfwords*2u);memcpy(want+at,k->code,k->halfwords*2u);memcpy(want+first,k->now,k->changed*2u);
        seed.place[i].card_lba=77u;seed.place[i].at=(uint16_t)first;
    }
    seed.crc32=kui_retail_crc32(0u,&seed,60u);attach();answer=KUI_SCI_STREAM_OK;
    q=visit(77u);assert(q.copied && !memcmp(q.block,want,512u) && takes==1u);
    /* A seed that names what this controller does not know, or runs past a block. */
    seed.place[1].change=KUI_CE_PROGRAM_CHANGES;seed.crc32=kui_retail_crc32(0u,&seed,60u);attach();assert(!visit(77u).copied);
    seed.place[1].change=0u;seed.place[1].at=511u;seed.crc32=kui_retail_crc32(0u,&seed,60u);attach();assert(!visit(77u).copied);
    /* A seed that did not survive, or none: nothing is changed. */
    seed=kept;seed.place[0].at^=4u;attach();assert(!visit(seed.place[1].card_lba).copied);kui_armada_ce_stream_transport_program(c);assert(!c[0] && !takes);
    memset(&seed,0,sizeof(seed));attach();assert(!visit(0u).copied && !takes);
    printf("PASS program changes (%u): the received blocks\n",(unsigned)KUI_CE_PROGRAM_CHANGES);return 0;
}
#endif
