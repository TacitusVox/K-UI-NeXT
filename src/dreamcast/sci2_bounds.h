/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_BOUNDS_H
#define KUI_SCI2_BOUNDS_H
#include "kui/core.h"
#include "ff.h"
#include "sci2_check.h"

/* FatFs can mount a truncated volume if the first few sectors survive.
 * Check the BPB and the end of the cluster heap against our selected view.
 * diskio already mapped the partition, so reject a nested partition here. */
static inline uint32_t kui_sci2_le32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static inline bool kui_sci2_fits_volume(const FATFS *fs,const uint8_t *boot,uint32_t extent) {
    if(fs->volbase || fs->n_fatent<3 || !fs->csize) return false;
    uint64_t total;
    if(fs->fs_type==FS_EXFAT) total=kui_sci2_le32(boot+72) | (uint64_t)kui_sci2_le32(boot+76)<<32;
    else {
        total=boot[19] | (uint32_t)boot[20]<<8;
        if(!total) total=kui_sci2_le32(boot+32);
    }
    return total>=KUI_SCI2_CHECK_SECTORS && total<=extent &&
        kui_block_range(fs->database,(uint64_t)(fs->n_fatent-2)*fs->csize,total);
}

#endif
