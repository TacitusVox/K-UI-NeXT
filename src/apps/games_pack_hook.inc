/* SPDX-License-Identifier: GPL-3.0-only */
/* The pack-disc hand-over hook's file access
 * (docs/pack-quake3-background-spec.md, 4.3). Every decision is in
 * src/core/pack_hook.c; this file reads and writes files. Nothing includes
 * it yet. */
#include "kui/pack_hook.h"
#include "diskio.h"

/* A generated file: update packages leave *-session.bin to the owner. */
#define PACK_HOOK_FILE "0:/KUI/apps/games/pack-hook-session.bin"

struct pack_hook_launch {
    struct files *files;
    const struct kui_game_image *image;
    FATFS *fs;
    const struct kui_volume *volume;
    struct kui_vmu_persist_profile no_card; /* All zero: no virtual card. */
    struct kui_pack_hook hook;
};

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
