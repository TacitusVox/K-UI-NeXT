/* SPDX-License-Identifier: GPL-3.0-only */
/* Stage only. Use the existing mapped reader before CE owns the card. */
#include "kui/hash.h"
#include "qvu_profiles.h"
static const struct qvu_profile *qvu_selected;
static bool qvu_media(const struct qvu_file *file) {
    if(!file->bytes)return true;
    uint32_t left=file->bytes,lba=file->lba;
    struct kui_sha256 hash;
    uint8_t sum[32];
    kui_sha256_init(&hash);
    while(left) {
        uint32_t count=(left+2047u)/2048u;
        if(count>BOOT_CHUNK_SECTORS)count=BOOT_CHUNK_SECTORS;
        last_card_result=kui_retail_storage_acquire(&card);
        if(last_card_result!=KUI_LOADER_SD_OK)return false;
        enum kui_game_result read=kui_retail_image_read(&image,lba,count,KUI_GAME_SECTOR_MODE1,
            raw_boot,(size_t)count*2048u);
        enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
        kui_retail_storage_release(&card);
        if(read!=KUI_GAME_OK || last_card_result!=KUI_LOADER_SD_OK || stop!=KUI_LOADER_SD_OK) {
            image.cache_valid=0;
            return false;
        }
        uint32_t bytes=count*2048u;
        if(bytes>left)bytes=left;
        kui_sha256_update(&hash,raw_boot,bytes);
        left-=bytes;
        lba+=count;
    }
    kui_sha256_digest(&hash,sum);
    return !memcmp(file->sha,sum,32);
}
static __attribute__((noinline,noclone)) const struct qvu_profile *qvu_admit(const uint8_t *ip,const uint8_t *body,
        uint32_t bytes,uint32_t body_crc,uint32_t prefix_crc) {
    for(unsigned i=0;i<sizeof(qvu_profiles)/sizeof(qvu_profiles[0]);++i) {
        const struct qvu_profile *p=qvu_profiles+i;
        if(memcmp(ip+64,p->product,16u) || manifest.track_count!=p->tracks ||
           manifest.boot_lba!=p->boot.lba || manifest.boot_bytes!=p->boot.bytes ||
           bytes+sizeof(ce_prefix)!=p->boot.bytes || p->body_crc!=body_crc ||
           p->head_crc!=prefix_crc || ce_kernel[2]!=p->table+0x84u ||
           ce_kernel[3]!=p->table+0x404u || probe_word(body+0x74c8u)!=p->table)continue;
        retail_display_line("QVU3 VERIFYING GAME FILES");
        struct kui_sha256 hash;
        uint8_t sum[32];
        kui_sha256_init(&hash);
        kui_sha256_update(&hash,ce_prefix,sizeof(ce_prefix));
        kui_sha256_update(&hash,body,bytes);
        kui_sha256_digest(&hash,sum);
        if(!memcmp(p->boot.sha,sum,32) && qvu_media(&p->quartz) &&
           qvu_media(&p->amstream) && qvu_media(&p->player) && qvu_media(&p->extra))
            return p;
        break;
    }
    retail_display_line("QVU3 OFF PROFILE MISMATCH");
    return NULL;
}
