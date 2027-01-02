/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/pack_hook.h"
#include "kui/hash.h"
#include <stdlib.h>
#include <string.h>

#define SECTOR 2048u
#define BLOCK 512u
#define CODE_AT (KUI_PACK_HOOK_CODE_SECTOR*SECTOR) /* The transfer file's code, */
#define CODE_BYTES 244u                 /* to the file's end. */
#define STUB_AT 0x100u                  /* In the prepared sector. */
#define PARAMETERS_AT 4u                /* In the stub, after its branch: */
#define PARAMETERS_BYTES (16u+32u*KUI_PACK_HOOK_PROGRAMS)

typedef enum kui_pack_hook_result result;

static result io(enum kui_game_metadata_io_result r,result failure) {
    return r==KUI_GAME_METADATA_IO_OK?KUI_PACK_HOOK_OK:
        r==KUI_GAME_METADATA_IO_CANCELLED?KUI_PACK_HOOK_CANCELLED:failure;
}
static void put32(uint8_t *p,uint32_t value) {
    p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);p[2]=(uint8_t)(value>>16);p[3]=(uint8_t)(value>>24);
}
static result read_sector(struct kui_pack_hook *hook,const struct kui_pack_hook_ops *ops,
    uint32_t lba,uint8_t out[SECTOR]) {
    hook->at=lba;
    return io(ops->read_sector(ops->context,lba,out),KUI_PACK_HOOK_READ);
}

/* ---- The reviewed discs (docs/pack-quake3-background-spec.md, 2 and 3.3) ---- */

static const struct kui_pack_disc discs[]={
    /* Quake III Arena (US): the launcher starts the intro or the game. */
    {"MK-51061","V0.800","U",UINT32_C(0x6fda226e),98692u,
     {0x5c,0x75,0x06,0x85,0x7f,0xde,0xa9,0x06,0x2a,0xe3,0x22,0xdd,0x20,0xbb,0x46,0x91,
      0xca,0x5b,0xce,0xe1,0xe0,0x66,0xe9,0x00,0x29,0x66,0x6e,0xb5,0xc9,0x94,0xf0,0x88},
     8436u,
     {0xfa,0x12,0x19,0x69,0x93,0xa7,0xc7,0x57,0xa7,0x85,0x65,0x96,0x3e,0x25,0x7c,0xd3,
      0x34,0x43,0xf8,0x0b,0x3f,0x22,0x67,0x29,0xfd,0xc1,0xcf,0x7d,0xa5,0x1e,0xd5,0xb3},
     2u,
     {{UINT32_C(0x8cf70000),174u,UINT32_C(0x8c04def8),UINT32_C(0x8c04df84),UINT32_C(0x8c04e0ec),
       UINT32_C(0x8c041c54),UINT32_C(0x000238d4)},          /* QUAKE3/INTRO.BIN */
      {UINT32_C(0x8ce80000),643u,UINT32_C(0x8c128054),UINT32_C(0x8c1280e0),UINT32_C(0x8c128248),
       UINT32_C(0x8c11f704),UINT32_C(0x0010dff8)}}},        /* QUAKE3/Q3_USA.BIN */
};
const struct kui_pack_disc *kui_pack_disc_candidate(const struct kui_game_metadata *m) {
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce ||
       strcmp(m->bootfile,"1ST_READ.BIN"))return NULL;
    for(size_t i=0;i<sizeof(discs)/sizeof(discs[0]);i++)
        if(!strcmp(m->product,discs[i].product) && !strcmp(m->version,discs[i].version) &&
           !strcmp(m->region,discs[i].region) && m->boot_bytes==discs[i].launcher_bytes)return &discs[i];
    return NULL;
}
bool kui_pack_disc_launcher(const struct kui_pack_disc *disc,uint32_t ip_crc32,const uint8_t sha256[32]) {
    return disc && sha256 && ip_crc32==disc->ip_crc32 && !memcmp(sha256,disc->launcher_sha256,32u);
}

/* ---- The transfer file and its prepared sector ---- */

enum kui_pack_hook_result kui_pack_hook_transfer(const struct kui_pack_hook_ops *ops,
    const struct kui_pack_disc *disc,uint32_t lba,uint32_t bytes,uint8_t code[2048],uint32_t *at) {
    if(!ops || !ops->read_sector || !disc || disc->transfer_bytes!=CODE_AT+CODE_BYTES || !code || !at)
        return KUI_PACK_HOOK_ARGUMENT;
    *at=lba;
    if(bytes!=disc->transfer_bytes)return KUI_PACK_HOOK_UNKNOWN;
    struct kui_sha256 sha;uint8_t digest[32];
    kui_sha256_init(&sha);
    for(uint32_t done=0;done<bytes;done+=SECTOR) {
        *at=lba+done/SECTOR;
        const result r=io(ops->read_sector(ops->context,*at,code),KUI_PACK_HOOK_READ);
        if(r!=KUI_PACK_HOOK_OK)return r;
        kui_sha256_update(&sha,code,bytes-done<SECTOR?bytes-done:SECTOR);
    }
    kui_sha256_digest(&sha,digest);
    return memcmp(digest,disc->transfer_sha256,sizeof(digest))?KUI_PACK_HOOK_UNKNOWN:KUI_PACK_HOOK_OK;
}
bool kui_pack_hook_sector(const uint8_t code[2048],const struct kui_pack_disc *disc,
    const uint8_t *stub,size_t stub_bytes,uint8_t out[2048]) {
    memset(out,0,SECTOR);
    if(stub_bytes<PARAMETERS_AT+PARAMETERS_BYTES || stub_bytes>KUI_PACK_HOOK_STUB_MAX ||
       !disc->program_count || disc->program_count>KUI_PACK_HOOK_PROGRAMS ||
       code[0]!=0x00u || code[1]!=0xB0u)return false;
    memcpy(out,code,CODE_BYTES);
    out[0]=0x7Eu;out[1]=0xA0u; /* bra to 100h, with the original's delay slot. */
    memcpy(out+STUB_AT,stub,stub_bytes);
    uint8_t *p=out+STUB_AT+PARAMETERS_AT;
    memset(p,0,PARAMETERS_BYTES);
    memcpy(p,"KPH2",4);put32(p+4,disc->program_count);
    for(uint32_t i=0;i<disc->program_count;i++) {
        const struct kui_pack_program *q=&disc->programs[i];
        const uint32_t row[7]={q->staged,q->sectors,q->vector,q->normal,q->fpu,q->original,q->exit_word};
        for(uint32_t w=0;w<7u;w++)put32(p+16u+32u*i+4u*w,row[w]);
    }
    return true;
}

/* ---- The prepared sector in its track file's blocks ---- */

static bool mode1(const struct kui_retail_track *t) {
    const uint32_t header=kui_retail_track_header_bytes(t);
    return kui_retail_track_control(t)==4u && t->extent_count && (!header || header==16u);
}
static uint32_t file_byte(const struct kui_retail_track *t,uint32_t lba) {
    return kui_retail_track_file_offset(t)+(lba-t->start_lba)*kui_retail_track_sector_bytes(t);
}
/* Find the sector's blocks. False if they touch the track's first or last
 * file block, or a sector of the boot file or of the session's first 16. */
static bool run_place(const struct kui_retail_manifest *map,struct kui_pack_hook *h) {
    uint32_t i=0;
    while(i<map->track_count && map->slots[i].track.end_lba<=h->lba)i++;
    if(i==map->track_count)return false;
    const struct kui_retail_track *t=&map->slots[i].track;
    if(h->lba<t->start_lba || !mode1(t))return false;
    const uint32_t end=(file_byte(t,h->lba+1u)+BLOCK-1u)/BLOCK;
    h->track=i;h->block=file_byte(t,h->lba)/BLOCK;h->blocks=end-h->block;
    if(!h->block || end>=(file_byte(t,t->end_lba)+BLOCK-1u)/BLOCK ||
       h->blocks>KUI_PACK_HOOK_FILE_BLOCKS)return false;
    /* The sectors whose bytes lie in those blocks. */
    const uint32_t stride=kui_retail_track_sector_bytes(t),offset=kui_retail_track_file_offset(t);
    const uint32_t low=t->start_lba+(h->block*BLOCK-offset)/stride;
    const uint32_t high=t->start_lba+(end*BLOCK-1u-offset)/stride+1u;
    const uint32_t boot_end=map->boot_lba+(map->boot_bytes+SECTOR-1u)/SECTOR;
    return !(low<boot_end && high>map->boot_lba) &&
        !(low<map->session_lba+16u && high>map->session_lba);
}
/* The sector's 2048 data bytes in the hook file. */
static uint8_t *run_data(struct kui_pack_hook *h,const struct kui_retail_manifest *map) {
    const struct kui_retail_track *t=&map->slots[h->track].track;
    return h->data+(file_byte(t,h->lba)-h->block*BLOCK)+kui_retail_track_header_bytes(t);
}
enum kui_pack_hook_result kui_pack_hook_read(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    const struct kui_retail_manifest *map,uint32_t lba,const uint8_t prepared[2048]) {
    if(!h)return KUI_PACK_HOOK_ARGUMENT;
    memset(h,0,sizeof(*h));
    if(!ops || !ops->read_sector || !ops->read_blocks || !map || !map->track_count || !prepared)
        return KUI_PACK_HOOK_ARGUMENT;
    h->lba=h->at=lba;
    h->slots_before=map->track_count+map->extent_count;
    result r=run_place(map,h)?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_PLACE;
    if(r==KUI_PACK_HOOK_OK)
        r=io(ops->read_blocks(ops->context,h->track,h->block,h->blocks,h->data),KUI_PACK_HOOK_BLOCKS);
    if(r==KUI_PACK_HOOK_OK)r=read_sector(h,ops,lba-1u,h->before);
    if(r==KUI_PACK_HOOK_OK)r=read_sector(h,ops,lba+1u,h->after);
    if(r==KUI_PACK_HOOK_OK)r=read_sector(h,ops,lba,h->sector);
    /* The blocks and the sector are one place in the image. */
    if(r==KUI_PACK_HOOK_OK && memcmp(run_data(h,map),h->sector,SECTOR))r=KUI_PACK_HOOK_BLOCKS;
    if(r!=KUI_PACK_HOOK_OK) {h->blocks=0u;return r;}
    memcpy(h->sector,prepared,SECTOR);
    memcpy(run_data(h,map),prepared,SECTOR);
    return KUI_PACK_HOOK_OK;
}

/* ---- The map ---- */

enum kui_pack_hook_result kui_pack_hook_map(const struct kui_pack_hook *h,const struct kui_retail_manifest *map,
    uint32_t card_lba,uint32_t slots,struct kui_retail_manifest *out) {
    if(slots>KUI_RETAIL_MANIFEST_SLOTS)slots=KUI_RETAIL_MANIFEST_SLOTS;
    *out=*map;
    uint32_t used=map->track_count;
    memset(&out->slots[used],0,(KUI_RETAIL_MANIFEST_SLOTS-used)*sizeof(out->slots[0]));
    const uint32_t after=h->block+h->blocks;
    for(uint32_t i=0;i<map->track_count;i++) {
        const struct kui_retail_track *from=&map->slots[i].track;
        struct kui_retail_track *to=&out->slots[i].track;
        const uint32_t first=used;
        for(uint32_t j=0;j<from->extent_count;j++) {
            const struct kui_retail_extent *e=&map->slots[kui_retail_track_first_extent(from)+j].extent;
            const uint32_t end=e->file_block+e->blocks;
            for(uint32_t at=e->file_block;at<end;) {
                struct kui_retail_extent piece={at,e->card_lba+(at-e->file_block),end-at};
                if(i==h->track && at>=h->block && at<after) {
                    /* One extent for the run, however many it replaces. */
                    piece=(struct kui_retail_extent){at,card_lba,h->blocks};
                    const bool begins=at==h->block;
                    at=after<end?after:end;
                    if(!begins)continue;
                } else {
                    if(i==h->track && at<h->block && h->block<end)piece.blocks=h->block-at;
                    at+=piece.blocks;
                }
                if(used==slots)return KUI_PACK_HOOK_SLOTS;
                out->slots[used++].extent=piece;
            }
        }
        if(used-first>UINT8_MAX || first>UINT8_MAX)return KUI_PACK_HOOK_SLOTS;
        to->extent_count=(uint8_t)(used-first);
        to->first_extent=(uint16_t)((from->first_extent&0xff00u)|first);
    }
    out->extent_count=used-map->track_count;
    return KUI_PACK_HOOK_OK;
}
/* What the stand-alone New module's stage asks of its map
 * (src/core/native_standalone_admission.c, the structural rule). */
static bool standalone_map(const struct kui_retail_manifest *m,uint32_t slots) {
    return m->storage_transport==KUI_STORAGE_SCI && m->reader==KUI_RETAIL_READER_ASYNC &&
        m->track_count && m->track_count<=KUI_RETAIL_IMAGE_TRACKS && m->track_count<=slots &&
        m->extent_count && m->extent_count<=slots-m->track_count &&
        !(m->flags&~KUI_RETAIL_IMAGE_BOOT_CRC);
}

/* ---- The check ---- */

static int card_read(void *context,uint32_t lba,uint8_t out[512]) {
    const struct kui_pack_hook_ops *ops=context;
    return ops->read_card(ops->context,lba,out)==KUI_GAME_METADATA_IO_OK?0:-1;
}
static bool sector_is(struct kui_pack_hook *h,struct kui_retail_image *image,uint32_t lba,
    const uint8_t want[SECTOR],uint8_t got[SECTOR]) {
    h->at=lba;
    return kui_retail_image_read(image,lba,1u,KUI_GAME_SECTOR_MODE1,got,SECTOR)==KUI_GAME_OK &&
        !memcmp(got,want,SECTOR);
}
static bool read_back(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    const struct kui_retail_manifest *map,uint8_t got[SECTOR]) {
    struct kui_retail_image image;
    return kui_retail_image_init(&image,map,card_read,(void *)(uintptr_t)ops)==KUI_GAME_OK &&
        sector_is(h,&image,h->lba-1u,h->before,got) && sector_is(h,&image,h->lba,h->sector,got) &&
        sector_is(h,&image,h->lba+1u,h->after,got);
}
enum kui_pack_hook_result kui_pack_hook_apply(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    struct kui_retail_manifest *map,uint32_t slots) {
    if(!h || !h->blocks || !ops || !ops->publish || !ops->read_card || !map)return KUI_PACK_HOOK_ARGUMENT;
    struct kui_retail_manifest *changed=malloc(sizeof(*changed));
    uint8_t *got=malloc(SECTOR);
    /* Whether it fits does not depend on the place, so ask before writing. */
    result r=changed && got?kui_pack_hook_map(h,map,0u,slots,changed):KUI_PACK_HOOK_MEMORY;
    if(r==KUI_PACK_HOOK_OK)
        r=io(ops->publish(ops->context,map,h->data,h->blocks*BLOCK,&h->card_lba),KUI_PACK_HOOK_PUBLISH);
    if(r==KUI_PACK_HOOK_OK)r=kui_pack_hook_map(h,map,h->card_lba,slots,changed);
    if(r==KUI_PACK_HOOK_OK && !standalone_map(changed,slots))r=KUI_PACK_HOOK_MAP;
    /* The map validator and the image reader hold a background map to 64
     * slots, and a Standard one to all of them. Nothing else in them looks
     * at the reader; the module's own limit was checked above. */
    if(r==KUI_PACK_HOOK_OK)changed->reader=KUI_RETAIL_READER_STANDARD;
    if(r==KUI_PACK_HOOK_OK && kui_retail_manifest_validate(changed)!=KUI_GAME_OK)r=KUI_PACK_HOOK_MAP;
    if(r==KUI_PACK_HOOK_OK && !read_back(h,ops,changed,got))r=KUI_PACK_HOOK_CHECK;
    if(r==KUI_PACK_HOOK_OK) {
        changed->reader=map->reader;
        h->slots_after=changed->track_count+changed->extent_count;
        *map=*changed;
    }
    free(changed);free(got);
    return r;
}

const char *kui_pack_hook_result_text(enum kui_pack_hook_result r) {
    /* At most 42 characters: the launch report's field. */
    static const char *const text[KUI_PACK_HOOK_RESULTS]={
        [KUI_PACK_HOOK_OK]="prepared",
        [KUI_PACK_HOOK_CANCELLED]="cancelled",
        [KUI_PACK_HOOK_ARGUMENT]="internal error",
        [KUI_PACK_HOOK_MEMORY]="not enough memory",
        [KUI_PACK_HOOK_READ]="a disc sector does not read",
        [KUI_PACK_HOOK_UNKNOWN]="unknown transfer file",
        [KUI_PACK_HOOK_PLACE]="a sector lies in a protected place",
        [KUI_PACK_HOOK_BLOCKS]="track file blocks do not match",
        [KUI_PACK_HOOK_SLOTS]="the track map is full",
        [KUI_PACK_HOOK_PUBLISH]="cannot write the hook file",
        [KUI_PACK_HOOK_MAP]="the changed map is not valid",
        [KUI_PACK_HOOK_CHECK]="read-back differs"};
    return (unsigned)r<KUI_PACK_HOOK_RESULTS?text[r]:"internal error";
}
