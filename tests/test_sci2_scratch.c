/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Real FatFs on RAM disks. The mock SD window changes only file payload.
 */
#include "scratch.h"
#include "ff.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define FOLDER "0:/KUI/SCI2"
#define EXISTING FOLDER "/TX0001.BIN"
static uint8_t disk[40u * 1024u * 1024u], payload[SCI2_TX_BLOCKS * 512];
static FATFS fs;
static enum { OK, WRITE_FAIL, SYNC_FAIL, READ_FAIL, CORRUPT } fault;
static unsigned reads, writes, sectors;

static uint64_t blocks(void *ctx) {
    (void)ctx;
    return sizeof disk / 512;
}

static int read_blocks(void *ctx, uint32_t lba, size_t n, uint8_t *dst) {
    assert(kui_block_range(lba, n, blocks(ctx)));
    ++reads;
    sectors += n;
    if (fault == READ_FAIL) return -1;
    memcpy(dst, disk + lba * 512u, n * 512u);
    if (fault == CORRUPT && n >= 2) {
        dst[103] ^= 1;
        fault = OK;
    }
    return 0;
}

static int write_blocks(void *ctx, uint32_t lba, size_t n, const uint8_t *src) {
    assert(kui_block_range(lba, n, blocks(ctx)));
    ++writes;
    if (fault == WRITE_FAIL) return -1;
    memcpy(disk + lba * 512u, src, n * 512u);
    return 0;
}

static int sync_disk(void *ctx) {
    (void)ctx;
    return fault == SYNC_FAIL ? -1 : 0;
}

static const struct kui_media_ops media = {
    .blocks = blocks, .read = read_blocks, .write = write_blocks, .sync = sync_disk
};

static void mount_disk(void) {
    kui_media_set(&media);
    assert(f_mount(&fs, "0:", 1) == FR_OK);
}

static void unmount_disk(void) {
    assert(f_mount(NULL, "0:", 0) == FR_OK);
    kui_media_set(NULL);
}

static void format(bool exfat) {
    memset(disk, 0, sizeof disk);
    memcpy(disk + 82, "FAT32   ", 8);
    disk[12] = 2;
    disk[510] = 0x55;
    disk[511] = 0xaa;
    kui_media_set(&media);
    BYTE work[4096];
    MKFS_PARM options = { .fmt = exfat ? FM_EXFAT : FM_FAT32 | FM_SFD,
                          .au_size = exfat ? 131072 : 512 };
    assert(f_mkfs("0:", &options, work, sizeof work) == FR_OK);
    mount_disk();
    assert(fs.fs_type == (exfat ? FS_EXFAT : FS_FAT32));
    assert(f_mkdir("0:/KUI") == FR_OK);
    assert(f_mkdir(FOLDER) == FR_OK);
    FIL fp;
    UINT written;
    assert(f_open(&fp, EXISTING, FA_CREATE_NEW | FA_WRITE) == FR_OK);
    assert(f_write(&fp, "kept", 4, &written) == FR_OK && written == 4);
    assert(f_close(&fp) == FR_OK);
    unmount_disk();
}

static void reject_corruption(const struct sci2_scratch *f, uint32_t lba, bool boundary) {
    uint8_t *byte = disk + lba * 512 + 511;
    *byte ^= 1;
    assert((sci2_scratch_guards(&media, f) != NULL) == boundary);
    assert(sci2_scratch_verify(&media, f, payload, true));
    *byte ^= 1;
}

static void check(bool exfat) {
    format(exfat);
    struct sci2_scratch f;
    if (exfat) {
        /* One Linux partition in the gap before the exFAT volume. */
        uint8_t *linux_part = disk + 446 + 16;
        assert(disk[446 + 8] > 2 || disk[446 + 9]);
        linux_part[4] = 0x83;
        linux_part[8] = linux_part[12] = 1;
        memset(disk + 512, 0x5a, 512);
    }
    assert(!sci2_scratch_create(&media, &f, 0xdeadbeefu));
    assert(!strcmp(f.path, FOLDER "/TX0002.BIN"));
    assert(f.first > f.volume_start + 256 && f.capacity == blocks(NULL));
    assert(f.first + SCI2_TX_BLOCKS + 2 <= f.volume_start + f.volume_count);
    sci2_scratch_seed(&f, payload);
    assert(!memcmp(payload, disk + f.first * 512u, sizeof payload));
    reads = sectors = writes = 0;
    const struct kui_media_ops ro = { .blocks = blocks, .read = read_blocks };
    assert(!sci2_scratch_guards(&ro, &f));
    assert(reads == 2 && sectors == 2);
    struct sci2_scratch bad = f;
    bad.first = UINT32_MAX - 1;
    assert(sci2_scratch_guards(&ro, &bad) && sci2_scratch_verify(&media, &bad, NULL, true));
    assert(reads == 2 && sectors == 2);
    bad = f;
    bad.cookie ^= 1;
    assert(sci2_scratch_guards(&ro, &bad) && sci2_scratch_verify(&media, &bad, NULL, true));
    bad = f;
    ++bad.first;
    assert(sci2_scratch_guards(&ro, &bad) && sci2_scratch_verify(&media, &bad, NULL, true));
    bad = f;
    strcpy(bad.path, EXISTING);
    assert(sci2_scratch_verify(&media, &bad, NULL, true));
    fault = READ_FAIL;
    assert(sci2_scratch_guards(&ro, &f) && sci2_scratch_verify(&media, &f, NULL, true));
    fault = OK;

    /* All the prefill must match, including sectors far from the sentinels. */
    reject_corruption(&f, f.first - 256, false);
    reject_corruption(&f, f.first - 1, true);
    reject_corruption(&f, f.first, false);
    reject_corruption(&f, f.first + SCI2_TX_BLOCKS - 1, false);
    reject_corruption(&f, f.first + SCI2_TX_BLOCKS, true);
    reject_corruption(&f, f.first + SCI2_TX_BLOCKS + 1, false);
    if (!exfat) {
        /* Point the final cluster back at itself. Reject removal even when
         * every byte inside the recorded file length is still correct. */
        uint32_t last = f.first + SCI2_TX_BLOCKS + 1 - fs.database + 2;
        uint8_t *entry = disk + fs.fatbase * 512 + last * 4;
        uint8_t saved[4];
        memcpy(saved, entry, 4);
        for (unsigned i = 0; i < 4; ++i) entry[i] = (uint8_t)(last >> (8u * i));
        assert(sci2_scratch_verify(&media, &f, payload, true));
        memcpy(entry, saved, 4);
    }
    for (unsigned i = 0; i < 3 * 512; ++i) payload[i] ^= 0x5a;
    memcpy(disk + f.first * 512u, payload, 3 * 512);
    assert(sci2_scratch_verify(&media, &f, NULL, true));
    assert(!sci2_scratch_verify(&media, &f, payload, false));
    assert(writes == 0);
    assert(!sci2_scratch_verify(&media, &f, payload, true));
    assert(writes > 0);
    if (exfat) {
        for (unsigned i = 512; i < 1024; ++i) assert(disk[i] == 0x5a);
        memset(disk + 446 + 16, 0, 16);
    }
    mount_disk();
    assert(f_stat(f.path, NULL) == FR_NO_FILE);
    FIL fp;
    UINT got;
    assert(f_open(&fp, EXISTING, FA_READ) == FR_OK);
    assert(f_size(&fp) == 4 && f_read(&fp, payload, 4, &got) == FR_OK && got == 4);
    assert(!memcmp(payload, "kept", 4) && f_close(&fp) == FR_OK);
    unmount_disk();
}

int main(void) {
    check(true);
    check(false);
    for (int fail = WRITE_FAIL; fail <= CORRUPT; ++fail) {
        format(true);
        fault = fail;
        struct sci2_scratch f = {.first = 1000};
        assert(sci2_scratch_create(&media, &f, 1) && f.first == 0);
        if (fail == CORRUPT) assert(fault == OK);
        fault = OK;
    }
    puts("SCI2 scratch reservation, guards, remount and cleanup passed");
}
