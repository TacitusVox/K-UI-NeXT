/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * FatFs view for the benchmark's disposable file and verified TXT report.
 */
#ifndef KUI_SCI2_VOLUME_H
#define KUI_SCI2_VOLUME_H

#include "kui/boot_volume.h"
#include "ff.h"

/* The boot CD can also select FAT on GPT or beside a Linux partition.
 * Restrict FatFs to the same single FAT candidate used for SAMPLE.BIN. */
struct sci2_volume {
    const struct kui_media_ops *card;
    struct kui_volume volume;
    FATFS fs;
};

static uint64_t part_blocks(void *ctx) {
    return ((struct sci2_volume *)ctx)->volume.count;
}

static int part_read(void *ctx, uint32_t lba, size_t n, uint8_t *dst) {
    struct sci2_volume *p = ctx;
    if (!kui_block_range(lba, n, p->volume.count)) return -1;
    return p->card->read(p->card->ctx, p->volume.start + lba, n, dst);
}

static int part_write(void *ctx, uint32_t lba, size_t n, const uint8_t *src) {
    struct sci2_volume *p = ctx;
    if (!kui_block_range(lba, n, p->volume.count)) return -1;
    return p->card->write(p->card->ctx, p->volume.start + lba, n, src);
}

static int part_sync(void *ctx) {
    struct sci2_volume *p = ctx;
    return p->card->sync(p->card->ctx);
}

static void unmount_volume(void) {
    f_mount(NULL, "0:", 0);
    kui_media_set(NULL);
}

/* The caller keeps p alive until unmount_volume. */
static const char *mount_volume(const struct kui_media_ops *media, struct sci2_volume *p) {
    struct kui_boot_layout layout;
    if (!media || !media->write || !media->sync ||
        kui_boot_volume_scan(media, &layout) != KUI_BOOT_VOLUME_OK)
        return "Cannot identify SCI2 volume";
    p->card = media;
    p->volume = (struct kui_volume){0};
    for (unsigned i = 0; i < layout.count; ++i)
        if (layout.candidates[i].kind != KUI_BOOT_VOLUME_LINUX_CANDIDATE)
            p->volume = layout.candidates[i].volume;
    if (!p->volume.count) return "No FAT volume";

    const struct kui_media_ops view = {p, part_blocks, part_read, part_write, part_sync};
    kui_media_set(&view);
    if (f_mount(&p->fs, "0:", 1) == FR_OK && !kui_media_volume()->partitioned &&
        p->fs.volbase == 0 && (p->fs.fs_type == FS_FAT32 || p->fs.fs_type == FS_EXFAT))
        return NULL;
    unmount_volume();
    return "Cannot mount SCI2 volume";
}

#endif
