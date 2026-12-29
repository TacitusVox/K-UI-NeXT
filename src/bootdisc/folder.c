/* SPDX-License-Identifier: GPL-3.0-only */
#include "folder.h"
#include "kui/core.h"
#include "ff.h"
#include "diskio.h"
#include <stdio.h>
#include <string.h>

#define PATH_BYTES 128u
/* A card whose power went while exFAT wrote a folder entry can be left with
 * half an entry. FatFs then gives FR_INT_ERR for everything behind it. */
#define DAMAGED_LIST "a folder on the card is damaged: have a computer check the card"
static const char *read_problem(FRESULT r) {
    return r == FR_INT_ERR ? DAMAGED_LIST : "the card could not be read";
}
static const char *write_problem(FRESULT r) {
    return r == FR_INT_ERR ? DAMAGED_LIST : "the card could not be written";
}

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static bool ends_in_kui(const char *path) {
    size_t n = strlen(path);
    return n > 4u && !strcmp(path + n - 4u, ".kui");
}
static bool is_kui(const char *path) { return !strcmp(path, "runtime.kui") || !strcmp(path, "boot.kui"); }
static void place(const struct kui_folder *f, char out[PATH_BYTES], const char *under, const char *path) {
    snprintf(out, PATH_BYTES, "0:/%s%s%s/%s", f->target, *under ? "/" : "", under, path);
}
static void work_place(const struct kui_folder *f, char out[PATH_BYTES], const char *path) {
    char under[24];
    snprintf(under, sizeof(under), f->work ? "from-disc-%u" : "from-disc", f->work + 1u);
    place(f, out, under, path);
}
static void step(const struct kui_folder *f, enum kui_folder_step what, unsigned index, unsigned count, const char *path) {
    if(f->progress) f->progress(what, index, count, path);
}

/* A card file's checksum from `from` on. */
static FRESULT card_sum(struct kui_folder *f, FIL *file, uint32_t from, uint32_t *crc, bool *stopped) {
    uint32_t left = (uint32_t)f_size(file) - from;
    FRESULT r = f_lseek(file, from);
    *crc = 0;
    while(r == FR_OK && left) {
        UINT want = left < f->buffer_bytes ? left : f->buffer_bytes, got = 0;
        r = f_read(file, f->buffer, want, &got);
        if(r == FR_OK && got != want) r = FR_INT_ERR;
        if(r != FR_OK) break;
        *crc = kui_crc32(*crc, f->buffer, got);
        left -= got;
        if(f->cancelled()) { *stopped = true; break; }
    }
    return r;
}

/* The card, by the first sector of its volume: size and serial number. The
 * serial adapter and IDE have no other identity check. */
static const char *card_mark(struct kui_folder *f, uint32_t *mark) {
    DIR root;
    FRESULT r = f_opendir(&root, "0:/");
    if(r != FR_OK) return read_problem(r);
    bool read = disk_read(root.obj.fs->pdrv, f->buffer, root.obj.fs->volbase, 1) == RES_OK;
    if(f_closedir(&root) != FR_OK || !read) return "the card could not be read";
    *mark = kui_crc32(0, f->buffer, 512u);
    return NULL;
}

/* One card file against its entry. */
static const char *classify(struct kui_folder *f, const struct kui_pack_entry *entry, uint8_t *out, char build[13]) {
    char path[PATH_BYTES];
    FILINFO info;
    FIL file;
    place(f, path, "", entry->path);
    build[0] = 0;
    FRESULT r = f_stat(path, &info);
    if(r == FR_NO_FILE || r == FR_NO_PATH) { *out = KUI_FOLDER_MISSING; return NULL; }
    if(r != FR_OK) return read_problem(r);
    if(info.fattrib & AM_DIR) {
        f->log("%s is a folder on the card", path + 2);
        return "a folder stands where a file belongs";
    }
    if(!info.fsize) { *out = KUI_FOLDER_DAMAGED; return NULL; }
    if((r = f_open(&file, path, FA_READ)) != FR_OK) return "the card could not be read";
    uint32_t crc = 0;
    bool stopped = false, kui = ends_in_kui(entry->path);
    uint8_t header[64];
    UINT got = 0;
    bool same = info.fsize == entry->bytes;
    if(same) r = card_sum(f, &file, 0, &crc, &stopped);
    same = same && crc == entry->crc32;
    *out = same ? KUI_FOLDER_SAME : KUI_FOLDER_OTHER;
    if(r == FR_OK && !stopped && kui && (!same || is_kui(entry->path))) {
        /* A program's own header and checksum: whole, or damaged. */
        r = f_lseek(&file, 0);
        if(r == FR_OK) r = f_read(&file, header, sizeof(header), &got);
        bool sound = r == FR_OK && got == sizeof(header) && !memcmp(header, "KUIRUN1\0", 8) &&
            kui_crc32(0, header, 60) == le32(header + 60) && info.fsize == (FSIZE_t)64u + le32(header + 16);
        if(sound && !same) {
            r = card_sum(f, &file, 64u, &crc, &stopped);
            sound = crc == le32(header + 32);
        }
        if(!sound) *out = KUI_FOLDER_DAMAGED;
        else { memcpy(build, header + 40, 12); build[12] = 0; }
    }
    if(f_close(&file) != FR_OK && r == FR_OK) r = FR_DISK_ERR;
    return r != FR_OK ? read_problem(r) : stopped ? "Stopped" : NULL;
}

static bool wanted(const struct kui_folder *f, unsigned i) {
    return f->offer != KUI_FOLDER_NONE && f->class_of[i] != KUI_FOLDER_SAME &&
        (f->offer != KUI_FOLDER_REPAIR || f->class_of[i] != KUI_FOLDER_OTHER);
}

const char *kui_folder_compare(struct kui_folder *f) {
    static const char *const names[] = {"the same", "missing", "damaged", "other"};
    const uint32_t files = f->pack->info.files;
    memset(f->count, 0, sizeof(f->count));
    f->card_build[0] = 0;
    f->offer = KUI_FOLDER_NONE;
    f->to_write = f->replaced = 0;
    f->need = f->room = 0;
    unsigned kui = 0, absent = 0, sound = 0, foreign = 0;
    const char *unread = card_mark(f, &f->mark);
    if(unread) return unread;
    for(uint32_t i = 0; i < files; i++) {
        const struct kui_pack_entry *entry = &f->pack->entries[i];
        char build[13];
        step(f, KUI_FOLDER_COMPARE, i, files, entry->path);
        if(f->cancelled()) return "Stopped";
        const char *problem = classify(f, entry, &f->class_of[i], build);
        if(problem) return problem;
        uint8_t what = f->class_of[i];
        f->count[what]++;
        if(what != KUI_FOLDER_SAME) f->log("%s: %s", entry->path, names[what]);
        if(!is_kui(entry->path)) continue;
        kui++;
        absent += what == KUI_FOLDER_MISSING;
        sound += what == KUI_FOLDER_SAME || what == KUI_FOLDER_OTHER;
        foreign += what == KUI_FOLDER_OTHER;
        /* runtime.kui stands before boot.kui in the list and is the one named. */
        if(build[0] && !f->card_build[0]) memcpy(f->card_build, build, sizeof(build));
    }
    step(f, KUI_FOLDER_COMPARE, files, files, "");
    f->offer = absent == kui ? KUI_FOLDER_PUT : !sound || foreign ? KUI_FOLDER_REPLACE : KUI_FOLDER_REPAIR;
    for(uint32_t i = 0; i < files; i++) f->to_write += wanted(f, i);
    if(!f->to_write) f->offer = KUI_FOLDER_NONE;
    f->log("%u files: %u the same, %u missing, %u damaged, %u other", (unsigned)files, f->count[0], f->count[1],
        f->count[2], f->count[3]);
    return NULL;
}

/* Every folder on the way to a file. */
static FRESULT parents(const char *path) {
    char part[PATH_BYTES];
    snprintf(part, sizeof(part), "%s", path);
    for(char *p = part + 3; *p; p++) {
        if(*p != '/') continue;
        *p = 0;
        FRESULT r = f_mkdir(part);
        if(r != FR_OK && r != FR_EXIST) return r;
        *p = '/';
    }
    return FR_OK;
}

struct writing { FIL file; FRESULT result; struct kui_folder *folder; };
static bool write_piece(void *ctx, const uint8_t *data, uint32_t bytes) {
    struct writing *w = ctx;
    UINT done = 0;
    w->result = f_write(&w->file, data, bytes, &done);
    if(w->result == FR_OK && done != bytes) w->result = FR_DENIED;
    return w->result == FR_OK && !w->folder->cancelled();
}
/* One file from the disc into the work folder. */
static const char *copy_file(struct kui_folder *f, const struct kui_pack_entry *entry, unsigned from) {
    char path[PATH_BYTES];
    static struct writing w;        /* the I/O worker's stack is small */
    work_place(f, path, entry->path);
    if((w.result = parents(path)) != FR_OK) return write_problem(w.result);
    for(unsigned copy = from; copy < f->pack->copies; copy++) {
        w.folder = f;
        w.result = f_open(&w.file, path, FA_CREATE_ALWAYS | FA_WRITE);
        if(w.result != FR_OK) return write_problem(w.result);
        enum kui_pack_result got = kui_pack_file(f->pack, entry, copy, write_piece, &w, f->buffer, f->buffer_bytes);
        FRESULT sync = f_sync(&w.file), closed = f_close(&w.file);
        if(w.result != FR_OK || sync != FR_OK || closed != FR_OK) return "the card could not be written";
        if(got == KUI_PACK_OK) return NULL;
        if(got == KUI_PACK_STOPPED || f->cancelled()) return "Stopped";
        f->log("Disc, copy %u of %s: %s", copy + 1u, entry->path, got == KUI_PACK_READ ? "could not be read" : "checksum wrong");
        f->pack->second++;
    }
    return "the disc could not be read";
}
static const char *read_back(struct kui_folder *f, const struct kui_pack_entry *entry, bool *good) {
    char path[PATH_BYTES];
    FIL file;
    uint32_t crc = 0;
    bool stopped = false;
    work_place(f, path, entry->path);
    if(f_open(&file, path, FA_READ) != FR_OK) return "the card could not be read";
    bool whole = f_size(&file) == entry->bytes;
    FRESULT r = whole ? card_sum(f, &file, 0, &crc, &stopped) : FR_OK;
    if(f_close(&file) != FR_OK || r != FR_OK) return "the card could not be read";
    if(stopped) return "Stopped";
    *good = whole && crc == entry->crc32;
    return NULL;
}

/* The old file, if there is one, out of the way, the new one into its
 * place. Two renames; nothing is copied and nothing deleted. */
static const char *swap(struct kui_folder *f, const struct kui_pack_entry *entry) {
    char from[PATH_BYTES], to[PATH_BYTES], aside[PATH_BYTES], under[24];
    FILINFO info;
    work_place(f, from, entry->path);
    place(f, to, "", entry->path);
    FRESULT r = f_stat(to, &info);
    bool old = r == FR_OK;
    if(!old && r != FR_NO_FILE && r != FR_NO_PATH) return read_problem(r);
    if(old) {
        if(!f->replaced) {
            /* The first number no folder has yet. */
            unsigned n = 1;
            for(; n <= 99u; n++) {
                snprintf(aside, sizeof(aside), "0:/%s/replaced-%02u", f->target, n);
                r = f_stat(aside, &info);
                if(r == FR_NO_FILE) break;
                if(r != FR_OK) return read_problem(r);
            }
            if(n > 99u) return "there are 99 folders of replaced files already";
            f->replaced = n;
        }
        snprintf(under, sizeof(under), "replaced-%02u", f->replaced);
        place(f, aside, under, entry->path);
        if(parents(aside) != FR_OK || f_rename(to, aside) != FR_OK) return "the card could not be written";
    }
    if(parents(to) != FR_OK || f_rename(from, to) != FR_OK) {
        if(old) (void)f_rename(aside, to);
        return "the card could not be written";
    }
    return NULL;
}
/* A work folder no run has used. One that a cut-off run left is never written
 * to again: when the power goes in the middle of a rename, a file in it and
 * one of K-UI's own can be the same place on the card. */
static const char *new_work(struct kui_folder *f) {
    char path[PATH_BYTES];
    FILINFO info;
    for(f->work = 0; f->work < 99u; f->work++) {
        work_place(f, path, "");
        path[strlen(path) - 1u] = 0;
        FRESULT r = f_stat(path, &info);
        if(r == FR_NO_FILE || r == FR_NO_PATH) return NULL;
        if(r != FR_OK) return read_problem(r);
        f->log("%s is left from a run that was cut off. Have a computer check the card before deleting it.", path + 3);
    }
    return "99 runs were cut off: have a computer check the card";
}
/* The work folder and its parts, each only when nothing is left in it. */
static void tidy(struct kui_folder *f) {
    char path[PATH_BYTES];
    for(uint32_t i = 0; i < f->pack->info.files; i++) {
        work_place(f, path, f->pack->entries[i].path);
        for(char *p = path + strlen(path); p > path + 3u + strlen(f->target); p--) {
            if(*p != '/') continue;
            *p = 0;
            (void)f_unlink(path);       /* a folder that holds something is refused */
        }
    }
}
/* A run that ends before the first file changes places takes back what it
 * wrote: this run made the folder and nothing else names its files. */
static const char *take_back(struct kui_folder *f, const char *problem) {
    char path[PATH_BYTES];
    for(uint32_t i = 0; i < f->pack->info.files; i++) {
        if(!wanted(f, i)) continue;
        work_place(f, path, f->pack->entries[i].path);
        FRESULT r = f_unlink(path);
        if(r != FR_OK && r != FR_NO_FILE && r != FR_NO_PATH) return problem;
    }
    tidy(f);
    return problem;
}

const char *kui_folder_install(struct kui_folder *f) {
    const uint32_t files = f->pack->info.files;
    const struct kui_pack_entry *entries = f->pack->entries;
    FATFS *fs;
    DWORD clusters;
    const char *problem;
    uint32_t mark;
    if(f->offer == KUI_FOLDER_NONE || !f->to_write) return "nothing to do";
    if((problem = card_mark(f, &mark)) != NULL) return problem;
    if(mark != f->mark) return "another card is in the slot: compare again";
    if(f_getfree("0:", &clusters, &fs) != FR_OK) return "the card could not be read";
    const uint32_t cluster = (uint32_t)fs->csize * 512u;
    f->room = (uint64_t)clusters * cluster;
    /* Each file in whole clusters, sixteen clusters for folders, 1 MiB. */
    f->need = 1024u * 1024u + 16u * (uint64_t)cluster;
    for(uint32_t i = 0; i < files; i++)
        if(wanted(f, i)) f->need += ((uint64_t)entries[i].bytes + cluster - 1u) / cluster * cluster;
    if(f->room < f->need) {
        f->log("Room: %lu KiB needed, %lu KiB free", (unsigned long)(f->need / 1024u), (unsigned long)(f->room / 1024u));
        return "not enough room on the card";
    }
    unsigned at = 0;
    if((problem = new_work(f)) != NULL) return problem;
    for(uint32_t i = 0; i < files; i++) {
        if(!wanted(f, i)) continue;
        step(f, KUI_FOLDER_COPY, at++, f->to_write, entries[i].path);
        if(f->cancelled()) return take_back(f, "Stopped");
        if((problem = copy_file(f, &entries[i], 0)) != NULL) return take_back(f, problem);
    }
    at = 0;
    for(uint32_t i = 0; i < files; i++) {
        if(!wanted(f, i)) continue;
        bool good = false;
        step(f, KUI_FOLDER_CHECK, at++, f->to_write, entries[i].path);
        if((problem = read_back(f, &entries[i], &good)) != NULL) return take_back(f, problem);
        if(!good) {
            f->log("%s: the card gave back something else; written once more", entries[i].path);
            problem = copy_file(f, &entries[i], f->pack->copies - 1u);
            if(!problem) problem = read_back(f, &entries[i], &good);
            if(!problem && !good) problem = "the card does not keep what is written to it";
            if(problem) return take_back(f, problem);
        }
    }
    if(f->cancelled()) return take_back(f, "Stopped");
    /* From here on nothing stops it: a matter of seconds. K-UI itself comes
     * last, and of its two files first the one the card has no whole copy
     * of, so that one of the two is whole at every moment. */
    int last[2] = {-1, -1};
    at = 0;
    for(uint32_t i = 0; i < files; i++) {
        if(!wanted(f, i)) continue;
        if(is_kui(entries[i].path)) { last[last[0] >= 0] = (int)i; continue; }
        step(f, KUI_FOLDER_SWAP, at++, f->to_write, entries[i].path);
        if((problem = swap(f, &entries[i])) != NULL) return problem;
        f->count[f->class_of[i]]--;
        f->count[f->class_of[i] = KUI_FOLDER_SAME]++;
    }
    if(last[1] >= 0 && (f->class_of[last[1]] == KUI_FOLDER_MISSING || f->class_of[last[1]] == KUI_FOLDER_DAMAGED)) {
        int first = last[1];
        last[1] = last[0];
        last[0] = first;
    }
    for(unsigned n = 0; n < 2u && last[n] >= 0; n++) {
        unsigned i = (unsigned)last[n];
        step(f, KUI_FOLDER_SWAP, at++, f->to_write, entries[i].path);
        if((problem = swap(f, &entries[i])) != NULL) return problem;
        f->count[f->class_of[i]]--;
        f->count[f->class_of[i] = KUI_FOLDER_SAME]++;
        memcpy(f->card_build, f->pack->info.build, sizeof(f->card_build));
    }
    tidy(f);
    /* Everything stands where it belongs: asked of the card, not assumed. */
    for(uint32_t i = 0; i < files; i++) {
        char path[PATH_BYTES];
        FILINFO info;
        if(f->class_of[i] != KUI_FOLDER_SAME) continue;
        place(f, path, "", entries[i].path);
        if(f_stat(path, &info) != FR_OK || info.fsize != entries[i].bytes) return "a file is not in its place";
    }
    f->log("%u files written, read back and put in place", f->to_write);
    if(f->replaced) f->log("The files they replace are in %s/replaced-%02u", f->target, f->replaced);
    f->offer = KUI_FOLDER_NONE;
    f->to_write = 0;
    return NULL;
}

const char *kui_folder_spoil(struct kui_folder *f) {
    const struct kui_pack_entry *gone = NULL, *bent = NULL;
    if(strcmp(f->target, "KUITEST")) return "only the test folder is spoiled";
    for(uint32_t i = 0; i < f->pack->info.files; i++) {
        const struct kui_pack_entry *entry = &f->pack->entries[i];
        if(is_kui(entry->path) || f->class_of[i] != KUI_FOLDER_SAME) continue;
        if(!bent && ends_in_kui(entry->path)) bent = entry;
        else if(!gone) gone = entry;
    }
    if(!gone || !bent) return "the test folder is not whole";
    char from[PATH_BYTES], to[PATH_BYTES];
    FIL file;
    UINT done = 0;
    uint8_t byte = 0;
    place(f, from, "", gone->path);
    place(f, to, "spoiled", gone->path);
    FILINFO info;
    if(f_stat(to, &info) == FR_OK && f_unlink(to) != FR_OK) return "the card could not be written";
    if(parents(to) != FR_OK || f_rename(from, to) != FR_OK) return "the card could not be written";
    f->log("Test folder: %s moved away", gone->path);
    place(f, from, "", bent->path);
    if(f_open(&file, from, FA_READ | FA_WRITE) != FR_OK) return "the card could not be written";
    FRESULT r = f_lseek(&file, bent->bytes / 2u);
    if(r == FR_OK) r = f_read(&file, &byte, 1, &done);
    byte ^= 0x10u;
    if(r == FR_OK) r = f_lseek(&file, bent->bytes / 2u);
    if(r == FR_OK) r = f_write(&file, &byte, 1, &done);
    if(f_close(&file) != FR_OK || r != FR_OK || done != 1u) return "the card could not be written";
    f->log("Test folder: one byte of %s changed", bent->path);
    return NULL;
}

static bool going_on(void *ctx, const uint8_t *data, uint32_t bytes) {
    struct writing *w = ctx;
    (void)data; (void)bytes;
    return !w->folder->cancelled();
}
uint32_t kui_folder_check_pack(struct kui_folder *f, uint64_t *bytes) {
    static struct writing w;
    uint32_t bad = 0;
    const uint32_t files = f->pack->info.files;
    w.folder = f;
    *bytes = 0;
    for(unsigned copy = 0; copy < f->pack->copies; copy++)
        for(uint32_t i = 0; i < files; i++) {
            const struct kui_pack_entry *entry = &f->pack->entries[i];
            bool again = false;         /* files that share a place are read once */
            for(uint32_t j = 0; j < i; j++) again |= f->pack->entries[j].offset == entry->offset;
            if(again) continue;
            step(f, KUI_FOLDER_CHECK, copy * files + i, f->pack->copies * files, entry->path);
            enum kui_pack_result got = kui_pack_file(f->pack, entry, copy, going_on, &w, f->buffer, f->buffer_bytes);
            if(got == KUI_PACK_STOPPED || f->cancelled()) return UINT32_MAX;
            *bytes += entry->bytes;
            if(got == KUI_PACK_OK) continue;
            bad++;
            f->log("Copy %u, %s: %s", copy + 1u, entry->path, got == KUI_PACK_READ ? "could not be read" : "checksum wrong");
        }
    return bad;
}
