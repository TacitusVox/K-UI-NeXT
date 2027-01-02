/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtua Cop 2's CD music (docs/smash-vc2-music-spec.md): its child module
 * carries the player behind a blank seed. Here the player and a table of the
 * disc's audio tracks go to one file of the card, and the seed names it. */
#include "kui/vc2_music.h"
/* For the launch report: audio tracks and pieces of the card, or how far the
 * preparation came when there is no music. Empty: not prepared. */
static char smash_vc2_music_note[28];
/* The blank seed of a module and the code right behind it; SIZE_MAX: none. */
static size_t smash_vc2_music_find(const uint8_t *data,size_t bytes,struct kui_vc2_music_seed *seed) {
    size_t found=SIZE_MAX;
    for(size_t at=0u;at+sizeof(*seed)<=bytes;at+=4u) {
        struct kui_vc2_music_seed s;
        memcpy(&s,data+at,sizeof(s));
        if(!kui_vc2_music_seed_blank(&s) || s.code_bytes>bytes-at-sizeof(s))continue;
        struct kui_vc2_music_header h;
        memcpy(&h,data+at+sizeof(s),sizeof(h));
        if(h.magic!=KUI_VC2_MUSIC_MAGIC || h.bytes!=s.code_bytes || (h.table&3u) || h.table<sizeof(h) ||
           h.table>h.bytes-sizeof(struct kui_vc2_music_table))continue;
        if(found!=SIZE_MAX)return SIZE_MAX;
        found=at;*seed=s;
    }
    return found;
}
/* Every audio track of plain 2,352-byte sectors, and where the card has it. */
static const char *smash_vc2_music_table(struct files *files,const struct kui_game_image *image,FATFS *fs,
    const struct kui_volume *volume,struct kui_vc2_music_table *table) {
    struct kui_retail_manifest *map=malloc(sizeof(*map));
    const char *why=map?NULL:"not enough memory";
    memset(table,0,sizeof(*table));
    for(unsigned i=0u;!why && i<image->count;i++) {
        const struct kui_game_image_track *track=&image->tracks[i];
        if(track->control || track->sector_bytes!=2352u || track->file_offset || track->end_lba<=track->start_lba)continue;
        if(table->tracks==KUI_VC2_MUSIC_TRACKS) {why="more audio tracks than it has places for";break;}
        memset(map,0,sizeof(*map));map->track_count=1u;
        if(map_track(files,fs,volume,track,map,0u,KUI_RETAIL_MANIFEST_SLOTS,true,NULL)!=MAP_OK) {
            why="an audio track's file is missing, changed or in too many pieces";break;
        }
        if(map->extent_count>KUI_VC2_MUSIC_EXTENTS-table->extents) {
            why="the audio tracks are in too many pieces on the card";break;
        }
        table->track[table->tracks++]=(struct kui_vc2_music_track){track->start_lba+150u,
            track->end_lba-track->start_lba,table->extents,map->extent_count};
        for(uint32_t e=0u;e<map->extent_count;e++)
            table->extent[table->extents++]=(struct kui_vc2_music_extent){map->slots[1u+e].extent.card_lba,
                map->slots[1u+e].extent.blocks};
    }
    free(map);
    return why?why:table->tracks?NULL:"the disc has no audio track";
}
/* Never a reason not to start the game: without it there is no music. */
static void smash_vc2_music_prepare(struct files *files,const struct kui_game_image *image,
    struct smash_collection_files *capsules,struct kui_runtime_image *child,kui_log_fn log,kui_cancel_fn cancel) {
    struct kui_vc2_music_seed seed;
    smash_vc2_music_note[0]=0;
    const size_t at=smash_vc2_music_find(child->data,child->info.payload_bytes,&seed);
    if(at==SIZE_MAX) {log("Virtua Cop 2: this module has no CD music");return;}
    uint8_t *file=malloc(seed.code_bytes);
    struct kui_vc2_music_table *table=malloc(sizeof(*table));
    const char *why=file && table?smash_vc2_music_table(files,image,capsules->fs,capsules->volume,table):"not enough memory";
    if(!why) {
        const uint8_t *code=(const uint8_t *)child->data+at+sizeof(seed);
        struct kui_vc2_music_header h;
        struct kui_smash_menu_capsule_prepared prepared={0};
        memcpy(file,code,seed.code_bytes);memcpy(&h,code,sizeof(h));
        memcpy(file+h.table,table,sizeof(*table));
        if(smash_collection_file_publish(capsules,SMASH_CAP_VC2_MUSIC,file,seed.code_bytes,seed.code_bytes,
            &prepared,&why,log,cancel)) {
            why=NULL;
            seed.first_lba=prepared.runs.first_lba;seed.first_blocks=prepared.runs.first_blocks;
            seed.second_lba=prepared.runs.second_lba;
            seed.head_crc32=kui_retail_crc32(0u,file,512u);
            seed.file_crc32=kui_retail_crc32(0u,file,seed.code_bytes);
            if(kui_vc2_music_seed_filled(&seed))memcpy((uint8_t *)child->data+at,&seed,sizeof(seed));
            else why="its file is not where it should be";
        }
    }
    if(why)log("Virtua Cop 2: starts without its CD music: %s",why);
    else log("Virtua Cop 2: CD music, %u audio tracks in %u pieces",(unsigned)table->tracks,(unsigned)table->extents);
    snprintf(smash_vc2_music_note,sizeof(smash_vc2_music_note),"; VC2 %s%u in %u",why?"none at ":"",
        table?(unsigned)table->tracks:0u,table?(unsigned)table->extents:0u);
    free(table);free(file);
}
