/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's part for tests/test_vc2_music_start.py: its own code gives a built
 * child module the music, and a launch record as the stage makes it.
 * Usage: MODULE.kui TEMPLATE OUTPUT-FOLDER */
#include "ff.h"
#include "kui/core.h"
#include "kui/game_image.h"
#include "kui/media.h"
#include "kui/retail_image.h"
#include "kui/runtime.h"
#include "kui/smash_menu_capsule.h"
#define KUI_VC2_MUSIC 1
#include "kui/vc2_ce_vmu_persist.h"
#include "kui/vmu_persist_profile.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct files {int unused;};
struct smash_collection_files {FATFS *fs;const struct kui_volume *volume;};
enum {SMASH_CAP_VC2_MUSIC=6};
enum map_result {MAP_OK,MAP_FULL,MAP_FAILED};
struct map_stats;
static const char *folder;
static FILE *out(const char *name) {
    char path[512];
    assert(snprintf(path,sizeof(path),"%s/%s",folder,name)<(int)sizeof(path));
    FILE *f=fopen(path,"wb");assert(f);return f;
}
static void save(const char *name,const void *data,size_t bytes) {
    FILE *f=out(name);assert(fwrite(data,1u,bytes,f)==bytes && !fclose(f));
}
/* Runs of 97 blocks, each somewhere else. */
static enum map_result map_track(struct files *files,FATFS *fs,const struct kui_volume *volume,
    const struct kui_game_image_track *track,struct kui_retail_manifest *map,unsigned index,
    uint32_t capacity,bool mapped,struct map_stats *stats) {
    (void)files;(void)fs;(void)volume;(void)index;(void)stats;assert(mapped && capacity>=8u);
    uint32_t left=((track->end_lba-track->start_lba)*2352u+511u)/512u;
    for(uint32_t i=0u,at=0u;left;i++) {
        const uint32_t some=left<97u || i==3u?left:97u;
        map->slots[1u+map->extent_count++].extent=(struct kui_retail_extent){.file_block=at,
            .card_lba=1000000u+track->start_lba*8u+(3u-i)*4000u,.blocks=some};
        at+=some;left-=some;
    }
    return MAP_OK;
}
static bool smash_collection_file_publish(struct smash_collection_files *files,unsigned which,
    const uint8_t *payload,uint32_t bytes,uint32_t immutable,struct kui_smash_menu_capsule_prepared *prepared,
    const char **problem,kui_log_fn log,kui_cancel_fn cancel) {
    (void)files;(void)problem;(void)log;(void)cancel;assert(which==SMASH_CAP_VC2_MUSIC && immutable==bytes);
    save("music.bin",payload,bytes);
    prepared->runs=(struct kui_smash_menu_capsule_runs){.first_lba=700000u,.first_blocks=7u,
        .second_lba=800000u,.blocks=bytes/512u};
    return true;
}
#include "../src/apps/smash_vc2_music_prepare.inc"
static void say(const char *format,...) {va_list a;va_start(a,format);vprintf(format,a);va_end(a);putchar('\n');}
static bool cancel(void) {return false;}
static uint8_t *load(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");assert(f && !fseek(f,0,SEEK_END));*bytes=(size_t)ftell(f);rewind(f);
    uint8_t *data=malloc(*bytes);assert(data && fread(data,1u,*bytes,f)==*bytes && !fclose(f));return data;
}
int main(int argc,char **argv) {
    assert(argc==4);folder=argv[3];
    size_t bytes;uint8_t *module=load(argv[1],&bytes);
    struct kui_runtime_image child={0};
    assert(kui_runtime_header(module,bytes,&child.info)==KUI_RUNTIME_OK);
    child.data=module+(bytes-child.info.payload_bytes);
    static struct kui_game_image image;image.count=38u;
    image.tracks[0]=(struct kui_game_image_track){.start_lba=45000u,.end_lba=48000u,.sector_bytes=2048u,.control=4u};
    for(unsigned i=1u;i<image.count;i++)image.tracks[i]=(struct kui_game_image_track){
        .start_lba=325501u+i*400u,.end_lba=325501u+i*400u+80u,.sector_bytes=2352u};
    struct files files={0};struct smash_collection_files capsules={0};
    smash_vc2_music_prepare(&files,&image,&capsules,&child,say,cancel);
    save("payload.bin",child.data,child.info.payload_bytes);
    /* src/loader/vc2_ce_vmu_persist_stage.inc: the card's state, and the seed
     * of its own payload copied whole. */
    size_t wire_bytes;uint8_t *wire=load(argv[2],&wire_bytes);
    static struct kui_vmu_persist_profile profile;
    assert(!kui_vmu_persist_profile_decode(&profile,wire,wire_bytes));
    memset(profile.cid,0x27,16u);
    static struct kui_vc2_ce_vmu_persist_config c;
    struct kui_vmu_durable_handoff *h=&c.handoff;
    h->card_sectors=profile.card_sectors;h->high_capacity=profile.high_capacity;
    memcpy(h->cid,profile.cid,16u);memcpy(h->image_id,profile.image_id,16u);
    memcpy(h->base_sha256,profile.base_sha256,32u);memcpy(h->block_crc,profile.block_crc,sizeof(h->block_crc));
    h->base_count=profile.files[0].useful_count;h->journal_count=profile.files[1].useful_count;
    for(unsigned role=0u;role<2u;role++)for(unsigned i=0u;i<profile.files[role].useful_count;i++)
        (role?h->journal:h->base)[i]=(struct kui_vmu_durable_extent){profile.files[role].useful[i].lba,
            profile.files[role].useful[i].blocks};
    assert(!kui_vmu_durable_handoff_seal(h));
    c.magic=KUI_VC2_PERSIST_CONFIG_MAGIC;c.version=KUI_VC2_PERSIST_CONFIG_VERSION;
    c.bytes=sizeof(c);c.handoff_bytes=sizeof(c.handoff);
    c.crc32=kui_vc2_ce_vmu_persist_config_crc(&c);
    assert(kui_vc2_ce_vmu_persist_config_valid(&c));save("config-silent.bin",&c,sizeof(c));
    struct kui_vc2_music_seed seed;unsigned seeds=0u;
    for(size_t at=0u;at+sizeof(seed)<=child.info.payload_bytes;at+=4u) {
        memcpy(&seed,(uint8_t *)child.data+at,sizeof(seed));
        if(!kui_vc2_music_seed_filled(&seed))continue;
        memcpy(c.reserved,&seed,sizeof(seed));seeds++;
    }
    assert(seeds==1u);
    c.crc32=kui_vc2_ce_vmu_persist_config_crc(&c);
    assert(kui_vc2_ce_vmu_persist_config_valid(&c));save("config.bin",&c,sizeof(c));
    return 0;
}
