/* SPDX-License-Identifier: GPL-3.0-only */
/* The pack-disc hand-over hook in a launch with a reviewed disc's row
 * (docs/pack-quake3-background-spec.md, 4.3 to 4.5). Every decision is in
 * src/core/pack_hook.c; this file reads and writes files, and logs. */
#include "kui/pack_hook.h"
#include "diskio.h"
#include "pack_hook_stub.inc"
#ifdef KUI_SH_COMPILER
#include <arch/timer.h>
#endif

/* With this file on the card the launch goes on without the hook. */
#define PACK_HOOK_OFF "0:/KUI/apps/games/pack-hook-off.txt"
/* A generated file: update packages leave *-session.bin to the owner. */
#define PACK_HOOK_FILE "0:/KUI/apps/games/pack-hook-session.bin"

struct pack_hook_launch {
    struct files *files;
    const struct kui_game_image *image;
    FATFS *fs;
    const struct kui_volume *volume;
    struct kui_vmu_persist_profile no_card; /* All zero: no virtual card. */
    struct kui_pack_hook hook;
    uint8_t code[2048],sector[2048]; /* The transfer file's fifth sector, and ours. */
};

static uint64_t pack_hook_now(void) {
#ifdef KUI_SH_COMPILER
    return timer_ms_gettime64();
#else
    return 0u;
#endif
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
/* Everything up to the changed map. `map` is replaced only when all of it is
 * done and checked; any other result leaves it as it was. */
static enum kui_pack_hook_result pack_hook_run(struct pack_hook_launch *p,const struct kui_pack_disc *disc,
    const struct kui_game_metadata_ops *metadata_ops,struct kui_game_metadata *metadata,
    struct kui_retail_manifest *map,uint32_t slots,uint32_t *at,kui_log_fn log) {
    const struct kui_pack_hook_ops ops={.context=p,.read_sector=pack_hook_sector,.read_blocks=pack_hook_blocks,
        .publish=pack_hook_publish,.read_card=pack_hook_card};
    uint32_t lba=0u,bytes=0u;
    const enum kui_game_metadata_status found=kui_game_metadata_find(metadata_ops,metadata,"GINXFER.BIN",
        UINT32_MAX,&lba,&bytes);
    if(found!=KUI_GAME_METADATA_OK) {
        log("Pack hook: GINXFER.BIN in the root directory: %s",kui_game_metadata_status_text(found));
        return stopped(p->files)?KUI_PACK_HOOK_CANCELLED:
            found==KUI_GAME_METADATA_IO?KUI_PACK_HOOK_READ:KUI_PACK_HOOK_UNKNOWN;
    }
    log("Pack hook: GINXFER.BIN at LBA %u, %u bytes",(unsigned)lba,(unsigned)bytes);
    enum kui_pack_hook_result r=kui_pack_hook_transfer(&ops,disc,lba,bytes,p->code,at);
    if(r!=KUI_PACK_HOOK_OK)return r;
    if(!kui_pack_hook_sector(p->code,disc,kui_pack_hook_stub,sizeof(kui_pack_hook_stub),p->sector))
        return KUI_PACK_HOOK_ARGUMENT;
    r=kui_pack_hook_read(&p->hook,&ops,map,lba+KUI_PACK_HOOK_CODE_SECTOR,p->sector);
    /* The image reader is done; the hook file is written with it shut. */
    if(!close_reader(p->files) && r==KUI_PACK_HOOK_OK)r=KUI_PACK_HOOK_READ;
    if(r==KUI_PACK_HOOK_OK)r=kui_pack_hook_apply(&p->hook,&ops,map,slots);
    *at=p->hook.at;
    return r;
}
/* Prepares the hook for a launch on the standalone New reader, or says why
 * the launch goes on without it. `reader` is the launch report's text. */
static void pack_hook_prepare(struct files *files,const struct kui_game_image *image,
    const struct kui_pack_disc *disc,const struct kui_game_metadata_ops *metadata_ops,
    struct kui_game_metadata *metadata,struct kui_retail_manifest *map,uint32_t slots,FATFS *fs,
    const struct kui_volume *volume,char reader[KUI_PACK_HOOK_TEXT],kui_log_fn log) {
    const uint64_t begun=pack_hook_now();
    const char *why=NULL;FILINFO off;
    log("Pack hook: %s %s %s, %u programs",disc->product,disc->version,disc->region,(unsigned)disc->program_count);
    if(f_stat(PACK_HOOK_OFF,&off)==FR_OK) {
        why="pack-hook-off.txt";log("Pack hook: not applied: %s",why);
    } else {
        struct pack_hook_launch *p=calloc(1u,sizeof(*p));
        uint32_t at=0u;
        enum kui_pack_hook_result r=KUI_PACK_HOOK_MEMORY;
        if(p) {
            p->files=files;p->image=image;p->fs=fs;p->volume=volume;
            r=pack_hook_run(p,disc,metadata_ops,metadata,map,slots,&at,log);
        }
        if(r==KUI_PACK_HOOK_OK) {
            log("Pack hook: file of %u blocks at card block %u; map slots %u, were %u of %u",
                (unsigned)p->hook.blocks,(unsigned)p->hook.card_lba,(unsigned)p->hook.slots_after,
                (unsigned)p->hook.slots_before,(unsigned)slots);
            log("Pack hook: applied in %u ms",(unsigned)(pack_hook_now()-begun));
        } else {
            (void)close_reader(files); /* The launch goes on; it was only read. */
            why=kui_pack_hook_result_text(r);
            log("Pack hook: not applied: %s (at %u)",why,(unsigned)at);
        }
        free(p);
    }
    if(why)snprintf(reader,KUI_PACK_HOOK_TEXT,"New (X), hook off: %s",why);
    else snprintf(reader,KUI_PACK_HOOK_TEXT,"New (X), hook on: %u programs",(unsigned)disc->program_count);
}
