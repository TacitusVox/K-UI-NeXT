/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the real FatFs and K-UI disk adapter on RAM only.
 */
#include "save.h"
#include "kui/media.h"
#include "ff.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define FOLDER "0:/KUI/SCI2"
static uint8_t disk[40u * 1024u * 1024u];
static FATFS fs;
static enum fault { NONE, WRITE_ERROR, SYNC_ERROR, BAD_READBACK } fault;
static const char tail[] = "SCI2 final line\r\n";
enum { BODY = SCI2_REPORT_BYTES - sizeof tail };
static char report[SCI2_REPORT_BYTES];

static uint64_t blocks(void *ctx) {
    (void)ctx;
    return sizeof disk / 512;
}

static int read_blocks(void *ctx, uint32_t lba, size_t count, uint8_t *out) {
    assert(kui_block_range(lba, count, blocks(ctx)));
    memcpy(out, disk + lba * 512u, count * 512u);
    /* Corrupt only the final partial sector delivered by the device. */
    for (size_t i = 0; fault == BAD_READBACK && i + sizeof tail - 1 <= count * 512; ++i) {
        if (!memcmp(out + i, tail, sizeof tail - 1)) {
            out[i + sizeof tail - 2] ^= 1;
            fault = NONE;
        }
    }
    return 0;
}

static int write_blocks(void *ctx, uint32_t lba, size_t count, const uint8_t *in) {
    assert(kui_block_range(lba, count, blocks(ctx)));
    if (fault == WRITE_ERROR) {
        fault = NONE;
        return -1;
    }
    memcpy(disk + lba * 512u, in, count * 512u);
    return 0;
}

static int sync_disk(void *ctx) {
    (void)ctx;
    if (fault != SYNC_ERROR) return 0;
    fault = NONE;
    return -1;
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
    /* Let diskio expose the whole blank device to f_mkfs, then rediscover
     * the actual disk layout on the next mount. */
    memset(disk, 0, sizeof disk);
    memcpy(disk + 82, "FAT32   ", 8);
    disk[12] = 2;
    disk[510] = 0x55;
    disk[511] = 0xaa;
    kui_media_set(&media);
    BYTE work[4096];
    MKFS_PARM options = { .fmt = exfat ? FM_EXFAT : FM_FAT32 | FM_SFD,
                          .au_size = exfat ? 4096 : 512 };
    assert(f_mkfs("0:", &options, work, sizeof work) == FR_OK);
    mount_disk();
    assert(fs.fs_type == (exfat ? FS_EXFAT : FS_FAT32));
    assert(f_mkdir("0:/KUI") == FR_OK);
    unmount_disk();
}

static void check_file(const char *name, const char *text) {
    FIL file;
    char bytes[sizeof report + 128];
    UINT n;
    assert(f_open(&file, name, FA_READ) == FR_OK);
    assert(f_size(&file) == strlen(text));
    assert(f_read(&file, bytes, sizeof bytes, &n) == FR_OK);
    assert(n == strlen(text) && !memcmp(bytes, text, n));
    assert(f_close(&file) == FR_OK);
}

static void expect_failure(enum fault inject) {
    char path[SCI2_PATH_BYTES] = "stale";
    fault = inject;
    const char *error = sci2_save(&media, report, path);
    assert(fault == NONE && error && *error && !*path);
}

static void test_save(bool exfat) {
    format(exfat);
    expect_failure(NONE); /* missing directory */
    mount_disk();
    assert(f_mkdir(FOLDER) == FR_OK);
    unmount_disk();

    char path[SCI2_PATH_BYTES];
    const char *first = exfat ? FOLDER "/EXFAT-0001.TXT" : FOLDER "/FAT32-0001.TXT";
    const char *partial = exfat ? FOLDER "/EXFAT-0002.TMP" : FOLDER "/FAT32-0002.TMP";
    const char *third = exfat ? FOLDER "/EXFAT-0003.TXT" : FOLDER "/FAT32-0003.TXT";
    const char *header = exfat
        ? "Filesystem EXFAT, cluster 4096 bytes, card 81920 sectors of 512 bytes\r\n"
        : "Filesystem FAT32, cluster 512 bytes, card 81920 sectors of 512 bytes\r\n";
    assert(!sci2_save(&media, report, path));
    assert(!strcmp(path, first));
    mount_disk();
    assert(f_stat(exfat ? FOLDER "/EXFAT-0001.TMP" : FOLDER "/FAT32-0001.TMP", NULL) == FR_NO_FILE);
    /* An interrupted save may have left a temporary file. */
    FIL file;
    UINT n;
    assert(f_open(&file, partial, FA_CREATE_NEW | FA_WRITE) == FR_OK);
    assert(f_write(&file, "old", 3, &n) == FR_OK && n == 3);
    assert(f_close(&file) == FR_OK);
    unmount_disk();

    const char second[] = "Stopped at pair 2\r\n";
    if (exfat) {
        /* Add a small Linux partition in the gap before the exFAT volume. */
        uint8_t *entry = disk + 446 + 16;
        assert(disk[446 + 8] > 2 || disk[446 + 9]);
        entry[4] = 0x83;
        entry[8] = 1;
        entry[12] = 1;
        memset(disk + 512, 0x51, 512);
    }
    assert(!sci2_save(&media, second, path));
    if (exfat) {
        for (unsigned i = 512; i < 1024; ++i) assert(disk[i] == 0x51);
        memset(disk + 446 + 16, 0, 16);
    }
    assert(!strcmp(path, third));
    expect_failure(WRITE_ERROR);
    expect_failure(SYNC_ERROR);
    expect_failure(BAD_READBACK);

    mount_disk();
    char expected[sizeof report + 128];
    snprintf(expected, sizeof expected, "%s%s", header, report);
    check_file(first, expected);
    check_file(partial, "old");
    snprintf(expected, sizeof expected, "%s%s", header, second);
    check_file(third, expected);
    /* Failed runs may leave temporary files but must not publish reports. */
    DIR dir;
    FILINFO info;
    assert(f_opendir(&dir, FOLDER) == FR_OK);
    for (;;) {
        assert(f_readdir(&dir, &info) == FR_OK);
        if (!*info.fname) break;
        if (strstr(info.fname, ".TXT"))
            assert(!strcmp(info.fname, strrchr(first, '/') + 1) ||
                   !strcmp(info.fname, strrchr(third, '/') + 1));
    }
    assert(f_closedir(&dir) == FR_OK);
    unmount_disk();
}

int main(void) {
    memset(report, 'A', BODY);
    memcpy(report + BODY, tail, sizeof tail);
    test_save(false);
    test_save(true);
    puts("SCI2 FAT32 and exFAT report save tests passed");
    return 0;
}
