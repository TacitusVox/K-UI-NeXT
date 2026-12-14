/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Reserve and verify a single temporary file via the reference driver.
 */
#include "scratch.h"
#include "volume.h"
#include <stdio.h>
#include <string.h>

enum { PREFIX = 256, END = PREFIX + SCI2_TX_BLOCKS, TOTAL = END + 2, CHUNK = 64 };
#define SCRATCH_PATH "0:/KUI/SCI2/TX%04u.BIN"
static _Alignas(32) uint8_t buffer[CHUNK * 512];

/* Distinct per-sector signatures also catch duplication or shifts. */
static void pattern(uint8_t *dst, uint32_t cookie, uint32_t sector) {
    uint32_t word = cookie ^ (sector * UINT32_C(0x9e3779b1));
    for (unsigned i = 0; i < 512; i += 4) {
        memcpy(dst + i, &word, 4);
        word = word * UINT32_C(1664525) + UINT32_C(1013904223);
    }
}

void sci2_scratch_seed(const struct sci2_scratch *file, uint8_t *payload) {
    for (unsigned i = 0; i < SCI2_TX_BLOCKS; ++i)
        pattern(payload + i * 512, file->cookie, PREFIX + i);
}

static bool valid(const struct kui_media_ops *media, const struct sci2_scratch *file) {
    if (!media || !media->read || !media->blocks || !file || !file->id || file->id > 9999 ||
        file->capacity != media->blocks(media->ctx) ||
        !kui_block_range(file->volume_start, file->volume_count, file->capacity) ||
        file->first < (uint64_t)file->volume_start + PREFIX ||
        !kui_block_range(file->first - file->volume_start - PREFIX, TOTAL, file->volume_count))
        return false;
    char path[sizeof file->path] = {0};
    snprintf(path, sizeof path, SCRATCH_PATH, file->id);
    return !memcmp(path, file->path, sizeof path);
}

const char *sci2_scratch_guards(const struct kui_media_ops *media, const struct sci2_scratch *file) {
    if (!valid(media, file)) return "Scratch bounds changed";
    for (unsigned i = 0; i < 2; ++i) {
        unsigned sector = i ? END : PREFIX - 1;
        uint32_t lba = file->first - PREFIX + sector;
        pattern(buffer + 512, file->cookie, sector);
        if (media->read(media->ctx, lba, 1, buffer)) return "Scratch guard read";
        if (memcmp(buffer, buffer + 512, 512)) return "Scratch guard mismatch";
    }
    return NULL;
}

/* A scratch file must be one full extent inside this volume. During the
 * remounted read below we check each physical cluster in file order. */
static uint32_t payload_lba(const struct sci2_volume *v, const FIL *fp) {
    uint32_t cl = fp->obj.sclust;
    unsigned clusters = (TOTAL + v->fs.csize - 1u) / v->fs.csize;
    if (cl < 2 || !kui_block_range(cl, clusters, v->fs.n_fatent) ||
        f_size(fp) != TOTAL * 512u || (v->fs.fs_type == FS_EXFAT && fp->obj.stat != 2))
        return 0;
    uint64_t base = v->fs.database + (uint64_t)(cl - 2u) * v->fs.csize;
    if (!kui_block_range(base, (uint64_t)clusters * v->fs.csize, v->volume.count)) return 0;
    return (uint32_t)base + v->volume.start + PREFIX;
}

static const char *reserve(struct sci2_volume *v, struct sci2_scratch *file) {
    FIL fp;
    for (file->id = 1; file->id <= 9999; ++file->id) {
        snprintf(file->path, sizeof file->path, SCRATCH_PATH, file->id);
        FRESULT rc = f_open(&fp, file->path, FA_CREATE_NEW | FA_WRITE);
        if (rc == FR_EXIST) continue;
        if (rc != FR_OK) return "Cannot create scratch file";
        const char *err = NULL;
        if (f_expand(&fp, TOTAL * 512u, 1) != FR_OK ||
            !(file->first = payload_lba(v, &fp))) err = "Need contiguous scratch space";
        for (unsigned i = 0; !err && i < TOTAL; i += CHUNK) {
            unsigned n = TOTAL - i < CHUNK ? TOTAL - i : CHUNK;
            for (unsigned j = 0; j < n; ++j) pattern(buffer + j * 512, file->cookie, i + j);
            UINT written;
            if (f_write(&fp, buffer, n * 512, &written) != FR_OK || written != n * 512)
                err = "Scratch prefill failed";
        }
        if (f_close(&fp) != FR_OK) return "Scratch close failed";
        return err;
    }
    return "No free scratch names";
}

/* Bounded walk. Reject a chain that loops, skips a cluster, or has a
 * spurious tail before permitting deletion. exFAT f_expand uses no chain. */
static const char *check_contents(struct sci2_volume *v, FIL *fp,
                                  const struct sci2_scratch *file, const uint8_t *expected) {
    if (payload_lba(v, fp) != file->first) return "Scratch layout changed";
    unsigned step = v->fs.csize < CHUNK ? v->fs.csize : CHUNK;
    for (unsigned i = 0; i < TOTAL; i += step) {
        unsigned n = TOTAL - i < step ? TOTAL - i : step;
        UINT got;
        if (f_read(fp, buffer, n * 512, &got) != FR_OK || got != n * 512)
            return "Scratch read failed";
        if (fp->clust != fp->obj.sclust + i / v->fs.csize) return "Scratch chain changed";
        for (unsigned j = 0; j < n; ++j) {
            unsigned sector = i + j;
            uint8_t original[512];
            const uint8_t *want = original;
            if (expected && sector >= PREFIX && sector < END)
                want = expected + (sector - PREFIX) * 512;
            else pattern(original, file->cookie, sector);
            if (memcmp(buffer + j * 512, want, 512)) return "Scratch data mismatch";
        }
    }
    if (v->fs.fs_type == FS_FAT32) {
        uint32_t offset = fp->clust / 128;
        if (offset >= v->fs.fsize || part_read(v, v->fs.fatbase + offset, 1, buffer))
            return "Cannot read chain end";
        const uint8_t *e = buffer + (fp->clust % 128) * 4;
        if (e[0] < 0xf8 || e[1] != 0xff || e[2] != 0xff || (e[3] & 15u) != 15u)
            return "Scratch chain not terminated";
    }
    return NULL;
}

const char *sci2_scratch_verify(const struct kui_media_ops *media, const struct sci2_scratch *file,
                                const uint8_t *expected, bool remove) {
    if (!valid(media, file)) return "Invalid scratch file";
    struct sci2_volume v;
    const char *err = mount_volume(media, &v);
    if (err) return err;
    FIL fp;
    if (v.volume.start != file->volume_start || v.volume.count != file->volume_count)
        err = "Scratch volume changed";
    else if (f_open(&fp, file->path, FA_READ) != FR_OK) err = "Cannot reopen scratch file";
    else {
        err = check_contents(&v, &fp, file, expected);
        if (f_close(&fp) != FR_OK) err = "Scratch read close failed";
        if (!err && remove && f_unlink(file->path) != FR_OK) err = "Scratch cleanup failed";
    }
    unmount_volume();
    return err;
}

const char *sci2_scratch_create(const struct kui_media_ops *media, struct sci2_scratch *file,
                                uint32_t cookie) {
    if (!file) return "Invalid scratch file";
    *file = (struct sci2_scratch){.cookie = cookie};
    struct sci2_volume v;
    const char *err = mount_volume(media, &v);
    if (err) return err;
    file->capacity = (uint32_t)media->blocks(media->ctx);
    file->volume_start = v.volume.start;
    file->volume_count = v.volume.count;
    err = reserve(&v, file);
    unmount_volume();
    if (!err) err = sci2_scratch_verify(media, file, NULL, false);
    if (err) file->first = 0;
    return err;
}
