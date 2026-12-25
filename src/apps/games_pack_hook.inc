/* SPDX-License-Identifier: GPL-3.0-only */
/* The pack-disc hand-over hook in a foreground launch
 * (docs/pack-hook-proof-spec.md, 4.1 and 4.8). Every decision is in
 * src/core/pack_hook.c; this file reads and writes files, and logs. Without
 * a switch file on the card pack_hook_begin only looks for the two names,
 * and nothing else here runs. */
#include "kui/pack_hook.h"
#include "diskio.h"
#include "pack_hook_stub.inc"
#ifdef KUI_SH_COMPILER
#include <arch/timer.h>
#endif

#define PACK_HOOK_STOP "0:/KUI/apps/games/pack-hook-stop.txt"
#define PACK_HOOK_PASS "0:/KUI/apps/games/pack-hook-pass.txt"
/* A generated file: update packages leave *-session.bin to the owner. */
#define PACK_HOOK_FILE "0:/KUI/apps/games/pack-hook-session.bin"

static const struct kui_pack_hook_code pack_hook_code={
    .name="GINXFER.BIN",.bytes=8436u,
    .sha256={0xfa,0x12,0x19,0x69,0x93,0xa7,0xc7,0x57,0xa7,0x85,0x65,0x96,0x3e,0x25,0x7c,0xd3,
        0x34,0x43,0xf8,0x0b,0x3f,0x22,0x67,0x29,0xfd,0xc1,0xcf,0x7d,0xa5,0x1e,0xd5,0xb3},
    .stub=kui_pack_hook_stub,.stub_bytes=sizeof(kui_pack_hook_stub)};
struct pack_hook_launch {
    struct files *files;
    const struct kui_game_image *image;
    FATFS *fs;
    const struct kui_volume *volume;
    kui_log_fn log;
    enum kui_pack_hook_result result;
    uint64_t milliseconds;
    char reader[KUI_PACK_HOOK_TEXT]; /* The report's text; empty: as today. */
    struct kui_vmu_persist_profile no_card; /* All zero: no virtual card. */
    struct kui_pack_hook hook;
};

static uint64_t pack_hook_now(void) {
#ifdef KUI_SH_COMPILER
    return timer_ms_gettime64();
#else
    return 0u;
#endif
}
static bool pack_hook_present(const char *path) {
    FILINFO info;
    return f_stat(path,&info)==FR_OK && !(info.fattrib&AM_DIR);
}

static enum kui_game_metadata_io_result pack_hook_sector(void *context,uint32_t lba,uint8_t out[2048]) {
    const struct pack_hook_launch *p=context;
    return metadata_read((void *)(uintptr_t)p->image,lba,out);
}
static enum kui_game_metadata_io_result pack_hook_blocks(void *context,uint32_t track,uint32_t block,
    uint32_t count,uint8_t *out) {
    const struct pack_hook_launch *p=context;
    if(track>=p->image->count)return KUI_GAME_METADATA_IO_ERROR;
    /* map_track starts the first extent at the block that holds the track. */
    const struct kui_game_image_track *t=&p->image->tracks[track];
    enum kui_game_result r=read_file(p->files,t->name,
        (t->file_offset&~UINT64_C(511))+(uint64_t)block*512u,out,(size_t)count*512u);
    return r==KUI_GAME_OK?KUI_GAME_METADATA_IO_OK:
        r==KUI_GAME_CANCELLED?KUI_GAME_METADATA_IO_CANCELLED:KUI_GAME_METADATA_IO_ERROR;
}
/* One contiguous piece, clear of every extent of the map: its useful blocks
 * and its whole allocation. */
static bool pack_hook_placed(FIL *file,const struct pack_hook_launch *p,
    const struct kui_retail_manifest *map,uint32_t bytes,uint32_t *card_lba) {
    struct kui_smash_menu_capsule_runs useful={0},whole={0};
    if(!smash_menu_capsule_file_map(file,p->fs,p->volume,bytes,&useful) ||
       !smash_menu_capsule_allocation_safe(p->fs,p->volume,map,&p->no_card,NULL,0u,&whole) ||
       useful.first_blocks!=useful.blocks || useful.blocks!=bytes/512u)return false;
    *card_lba=useful.first_lba;
    return true;
}
/* As the Smash menu's capsule file is written: an old file's allocation is
 * checked before it is freed, the new one before its first write, and the
 * bytes and the place are read again from a fresh open. */
static enum kui_game_metadata_io_result pack_hook_publish(void *context,const struct kui_retail_manifest *map,
    const uint8_t *data,uint32_t bytes,uint32_t *card_lba) {
    struct pack_hook_launch *p=context;
    const char *unused=NULL;struct kui_smash_menu_capsule_runs old={0};
    FIL file;uint32_t first=0u,again=0u;
    if(stopped(p->files))return KUI_GAME_METADATA_IO_CANCELLED;
    if(smash_menu_capsule_file_inspect(PACK_HOOK_FILE,p->fs,p->volume,map,&p->no_card,&old,&unused,
        p->files->cancel)<0 || f_open(&file,PACK_HOOK_FILE,FA_READ|FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)goto failed;
    UINT count=0u;
    bool ok=file.obj.fs==p->fs && f_expand(&file,bytes,1u)==FR_OK && pack_hook_placed(&file,p,map,bytes,&first) &&
        f_lseek(&file,0u)==FR_OK && !f_tell(&file) && !stopped(p->files) &&
        f_write(&file,data,bytes,&count)==FR_OK && count==bytes && f_size(&file)==bytes && f_sync(&file)==FR_OK;
    if(f_close(&file)!=FR_OK || !ok || f_open(&file,PACK_HOOK_FILE,FA_READ)!=FR_OK)goto failed;
    ok=pack_hook_placed(&file,p,map,bytes,&again) && again==first && f_lseek(&file,0u)==FR_OK && !f_tell(&file);
    for(uint32_t at=0u;ok && at<bytes;) {
        uint8_t check[2048];
        const UINT take=bytes-at<sizeof(check)?bytes-at:(UINT)sizeof(check);
        ok=!stopped(p->files) && f_read(&file,check,take,&count)==FR_OK && count==take && !memcmp(check,data+at,take);
        at+=take;
    }
    if(f_close(&file)!=FR_OK || !ok)goto failed;
    *card_lba=first;
    return KUI_GAME_METADATA_IO_OK;
failed:
    return stopped(p->files)?KUI_GAME_METADATA_IO_CANCELLED:KUI_GAME_METADATA_IO_ERROR;
}
static enum kui_game_metadata_io_result pack_hook_card(void *context,uint32_t lba,uint8_t out[512]) {
    const struct pack_hook_launch *p=context;
    if(stopped(p->files))return KUI_GAME_METADATA_IO_CANCELLED;
    return lba>=p->volume->start && lba-p->volume->start<p->volume->count &&
        disk_read(0,out,(LBA_t)(lba-p->volume->start),1u)==RES_OK?
        KUI_GAME_METADATA_IO_OK:KUI_GAME_METADATA_IO_ERROR;
}
static struct kui_pack_hook_ops pack_hook_ops(struct pack_hook_launch *p) {
    return (struct kui_pack_hook_ops){.context=p,.read_sector=pack_hook_sector,.read_blocks=pack_hook_blocks,
        .publish=pack_hook_publish,.read_card=pack_hook_card};
}

static void pack_hook_failed(struct pack_hook_launch *p,enum kui_pack_hook_result result) {
    p->result=result;
    p->log("Pack hook: not applied: %s (at %u)",kui_pack_hook_result_text(result),(unsigned)p->hook.at);
    kui_pack_hook_reader_text(&p->hook,result,p->reader);
}
static void pack_hook_free(struct pack_hook_launch *p) {
    if(p) {kui_pack_hook_free(&p->hook);free(p);}
}
/* The reading part, once the foreground map is known. Returns NULL, and has
 * read nothing of the disc, unless a switch file is there and the launch and
 * the disc are ones the hook is for. */
static struct pack_hook_launch *pack_hook_begin(struct files *files,const struct kui_game_image *image,
    const struct kui_game_metadata_ops *ops,struct kui_game_metadata *metadata,
    const struct kui_retail_manifest *map,FATFS *fs,const struct kui_volume *volume,
    const struct kui_runtime_image *package,bool smash,kui_log_fn log) {
    const bool stop=pack_hook_present(PACK_HOOK_STOP);
    if(!stop && !pack_hook_present(PACK_HOOK_PASS))return NULL;
    const uint64_t begun=pack_hook_now();
    log("Pack hook: switch file found (%s)",stop?"stop":"pass");
    size_t at=0u;
    if(smash || kui_native_foreground_descriptor_find(package->data,package->info.payload_bytes,&at)!=1 ||
       le32((const uint8_t *)package->data+at+28u)) {
        log("Pack hook: not applied: a Smash launch or a reader of its own");return NULL;
    }
    uint32_t root_lba=0u,root_bytes=0u;
    enum kui_game_metadata_status found=kui_game_metadata_find(ops,metadata,pack_hook_code.name,UINT32_MAX,
        &root_lba,&root_bytes);
    if(found!=KUI_GAME_METADATA_OK) {
        log("Pack hook: not applied: no %s in the disc's root (%s)",pack_hook_code.name,
            kui_game_metadata_status_text(found));
        close_reader(files);return NULL;
    }
    struct pack_hook_launch *p=calloc(1u,sizeof(*p));
    if(!p) {log("Pack hook: not applied: not enough memory");close_reader(files);return NULL;}
    p->files=files;p->image=image;p->fs=fs;p->volume=volume;p->log=log;
    const struct kui_pack_hook_ops calls=pack_hook_ops(p);
    const enum kui_pack_hook_result result=kui_pack_hook_read(&p->hook,&calls,&pack_hook_code,map,root_lba,stop);
    const struct kui_pack_hook *h=&p->hook;
    bool known=false;
    for(uint32_t i=0;i<h->copy_count;i++)known=known || (h->copies[i].known && h->copies[i].lba==root_lba);
    log("Pack hook: root file LBA %u, %u bytes: %s",(unsigned)root_lba,(unsigned)root_bytes,
        known?"the known file":"not the known file");
    log("Pack hook: %u directories, %u records; %u copies, %u known",(unsigned)h->directories,
        (unsigned)h->records,(unsigned)h->copy_count,(unsigned)h->hooked);
    for(uint32_t i=0;i<h->copy_count;i++)
        log("Pack hook: copy at LBA %u, %u bytes: %s",(unsigned)h->copies[i].lba,(unsigned)h->copies[i].bytes,
            h->copies[i].known?"known":"left alone");
    if(h->free_sectors)
        log("Pack hook: largest free run %u sectors at LBA %u, T%02u, %u-byte sectors",(unsigned)h->free_sectors,
            (unsigned)h->free_lba,(unsigned)image->tracks[h->free_track].number,(unsigned)h->free_sector_bytes);
    if(h->spare_lba)
        log("Pack hook: spare sectors at LBA %u, %u of them",(unsigned)h->spare_lba,KUI_PACK_HOOK_SPARE);
    if(result!=KUI_PACK_HOOK_OK)pack_hook_failed(p,result);
    /* The image reader opens again on demand; the next step expects it shut. */
    if(!close_reader(files) && result==KUI_PACK_HOOK_OK)pack_hook_failed(p,KUI_PACK_HOOK_READ);
    p->milliseconds=pack_hook_now()-begun;
    return p;
}
/* The writing part, just before the map is encoded. Changes the map only
 * when all of it is done and checked. */
static void pack_hook_finish(struct pack_hook_launch *p,struct kui_retail_manifest *map,uint32_t slots) {
    if(!p || p->result!=KUI_PACK_HOOK_OK)return;
    const uint64_t begun=pack_hook_now();
    const struct kui_pack_hook_ops calls=pack_hook_ops(p);
    const enum kui_pack_hook_result result=kui_pack_hook_apply(&p->hook,&calls,map,slots);
    if(result!=KUI_PACK_HOOK_OK) {pack_hook_failed(p,result);return;}
    const struct kui_pack_hook *h=&p->hook;
    p->milliseconds+=pack_hook_now()-begun;
    p->log("Pack hook: file of %u blocks at card block %u; map slots %u, were %u of %u",(unsigned)h->blocks,
        (unsigned)h->card_lba,(unsigned)h->slots_after,(unsigned)h->slots_before,(unsigned)slots);
    p->log("Pack hook: applied (%s) in %u ms",h->stop?"stop":"pass",(unsigned)p->milliseconds);
    kui_pack_hook_reader_text(h,result,p->reader);
}
