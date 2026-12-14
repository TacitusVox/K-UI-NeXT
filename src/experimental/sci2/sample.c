/* SPDX-License-Identifier: GPL-3.0-only
 * Resolve the packaged fixture through the same read-only allocation
 * walker used by the K-UI stream survey. No filesystem I/O in timed runs.
 */
#include "sample.h"
#include "kui/boot_volume.h"

#define KUI_TOY_WIRE_SAVE_PATH \
    {"KUI",        {'K','U','I',' ',' ',' ',' ',' ',' ',' ',' '}}, \
    {"SCI2",       {'S','C','I','2',' ',' ',' ',' ',' ',' ',' '}}, \
    {"SAMPLE.BIN", {'S','A','M','P','L','E',' ',' ','B','I','N'}}
#include "../../core/wce_probe_fat.c"

static int sector(void *ctx, uint32_t lba, uint8_t out[512]) {
    const struct kui_media_ops *media = ctx;
    return media->read(media->ctx, lba, 1, out);
}

const char *sci2_sample_lba(const struct kui_media_ops *media, uint32_t *lba) {
    struct kui_boot_layout volumes;
    if (!lba || kui_boot_volume_scan(media, &volumes) != KUI_BOOT_VOLUME_OK)
        return "Cannot read partition layout";
    struct kui_media_ops reader = *media;
    for (unsigned i = 0; i < volumes.count; ++i) {
        const struct kui_boot_candidate *part = &volumes.candidates[i];
        if (part->kind == KUI_BOOT_VOLUME_LINUX_CANDIDATE) continue;
        struct kui_wce_probe_volume volume = {
            part->volume.start, part->volume.start + part->volume.count, sector, &reader
        };
        struct kui_wce_probe_layout file;
        _Alignas(32) uint8_t work[512];
        enum kui_wce_probe_fat_result rc = kui_wce_probe_fat_find(&volume, &file, work);
        if (rc == KUI_WCE_PROBE_FAT_MISSING) return "Missing /KUI/SCI2/SAMPLE.BIN";
        if (rc == KUI_WCE_PROBE_FAT_FRAGMENTED) return "Fragmented sample";
        if (rc != KUI_WCE_PROBE_FAT_OK) return "Cannot map FAT32/exFAT sample";
        if (file.bytes != SAMPLE_BYTES) return "Sample size is not 1 MiB";
        if (file.run_count != 1) return "Fragmented sample";
        uint32_t first = file.runs[0].lba;
        if ((uint64_t)first + SAMPLE_SECTORS >= media->blocks(media->ctx))
            return "Sample at end of card";
        *lba = first;
        return NULL;
    }
    return "Use a FAT32 or exFAT card";
}
