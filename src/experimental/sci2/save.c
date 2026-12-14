/* SPDX-License-Identifier: GPL-3.0-only
 * SCI2 diagnostic output. Only the reference reader may write the report.
 */
#include "save.h"
#include "volume.h"
#include <stdio.h>
#include <string.h>

static bool verify(const char *name, const char *text, UINT bytes) {
    FIL file;
    if (f_open(&file, name, FA_READ) != FR_OK) return false;
    bool ok = f_size(&file) == bytes;
    while (ok && bytes) {
        _Alignas(32) uint8_t buf[512];
        UINT n = bytes < sizeof buf ? bytes : sizeof buf, got;
        ok = f_read(&file, buf, n, &got) == FR_OK && got == n && !memcmp(buf, text, n);
        text += n;
        bytes -= n;
    }
    return f_close(&file) == FR_OK && ok;
}

static const char *publish(const char *format, const char *text, UINT bytes, char *path) {
    char tmp[SCI2_PATH_BYTES];
    FIL file;
    for (unsigned i = 1; i <= 9999; ++i) {
        snprintf(path, SCI2_PATH_BYTES, "0:/KUI/SCI2/%s-%04u.TXT", format, i);
        FRESULT rc = f_stat(path, NULL);
        if (rc == FR_OK) continue;
        if (rc != FR_NO_FILE) return "Cannot open SCI2 folder";

        snprintf(tmp, sizeof tmp, "0:/KUI/SCI2/%s-%04u.TMP", format, i);
        rc = f_open(&file, tmp, FA_WRITE | FA_CREATE_NEW);
        if (rc == FR_EXIST) continue;
        if (rc != FR_OK) return "Cannot create report";

        UINT written;
        rc = f_write(&file, text, bytes, &written);
        /* Closing flushes data, directory entry and the card's busy phase. */
        if (f_close(&file) != FR_OK || rc != FR_OK || written != bytes)
            return "Report write failed";
        if (!verify(tmp, text, bytes)) return "Report readback failed";
        if (f_rename(tmp, path) != FR_OK) return "Report rename failed";
        return NULL;
    }
    return "No free run numbers";
}

const char *sci2_save(const struct kui_media_ops *media, const char *text,
                      char path[SCI2_PATH_BYTES]) {
    if (!path) return "Missing output path";
    path[0] = 0;
    if (!media || !media->blocks || !media->read || !media->write || !media->sync ||
        !text || !*text || strlen(text) >= SCI2_REPORT_BYTES)
        return "Invalid report or media";

    struct sci2_volume p;
    const char *err = mount_volume(media, &p);
    if (err) return err;
    const char *format = p.fs.fs_type == FS_FAT32 ? "FAT32" : "EXFAT";
    static char contents[SCI2_REPORT_BYTES + 128];
    int n = snprintf(contents, sizeof contents,
                     "Filesystem %s, cluster %u bytes, card %u sectors of 512 bytes\r\n%s",
                     format, (unsigned)p.fs.csize * 512u, (unsigned)media->blocks(media->ctx), text);
    err = n > 0 && (size_t)n < sizeof contents
        ? publish(format, contents, (UINT)n, path) : "Report too long";
    unmount_volume();
    if (err) path[0] = 0;
    return err;
}
