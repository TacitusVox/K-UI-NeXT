/* SPDX-License-Identifier: GPL-3.0-only */
#define _DEFAULT_SOURCE
#include "kui/files.h"
#include "kui/core.h"
#include "kui/media.h"
#include "kui/shell.h"
#include "fixtures/cover_images.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Real FatFs on a card image made by tests/test_files_images.py. Each case
 * seeds its own files, runs File Manager operations and checks the card. */
static struct {
    FILE *image;
    uint64_t blocks;
    const char *fault, *fail_unlink, *fail_opendir, *fail_stat; /* The paths fail once. */
    unsigned files, dirs, progress, cancel_after, writes, fail_after, connects, cancel_poll, boots, fail_boot, skip_opendir;
    unsigned long reads;
    size_t refuse; /* malloc fails from this size up; 0: never. */
    bool active, connected, cancelled, other_volume, fail_release;
    FIL *corrupt;
} test;
static FATFS fs;

static void log_line(const char *format, ...) {
    va_list args; va_start(args, format); vprintf(format, args); va_end(args); puts("");
}
static uint64_t blocks(void *ctx) { (void)ctx; return test.blocks; }
static int read_image(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    (void)ctx;
    ++test.reads;
    if(!block && test.active && ++test.boots == test.fail_boot) return -1;
    if(fseeko(test.image, (off_t)block * 512, SEEK_SET) || fread(data, 512, count, test.image) != count) return -1;
    if(test.other_volume && !block && count) data[!memcmp(data + 3, "EXFAT   ", 8) ? 100 : 67] ^= 1;
    return 0;
}
static int write_image(void *ctx, uint32_t block, size_t count, const uint8_t *data) {
    (void)ctx;
    return fseeko(test.image, (off_t)block * 512, SEEK_SET) || fwrite(data, 512, count, test.image) != count ? -1 : 0;
}
static int sync_image(void *ctx) { (void)ctx; return fflush(test.image) || fsync(fileno(test.image)) ? -1 : 0; }
static const struct kui_media_ops media = {NULL, blocks, read_image, write_image, sync_image};
bool kui_sd_connect(void) {
    assert(!test.connected);
    test.connected = test.active = true;
    ++test.connects;
    kui_media_set(&media);
    return true;
}
void kui_sd_disconnect(void) {
    assert(test.connected);
    /* Every operation leaves no file or folder open. */
    assert(!test.files && !test.dirs);
    test.connected = test.active = false;
    kui_media_set(NULL);
}
static unsigned polls;
static bool cancel(void) { if(++polls == test.cancel_poll) test.cancelled = true; return test.cancelled; }
static void progress(const struct kui_app_status *status) {
    assert(status->message[0]);
    if(++test.progress == test.cancel_after) test.cancelled = true;
}

void *__real_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes) { return test.refuse && bytes >= test.refuse ? NULL : __real_malloc(bytes); }
/* Sectors kept for a counting walk are gone before anything is written. */
static void writing(void) { assert(!test.active || !kui_media_read_cache_active()); }
FRESULT __real_f_mkdir(const TCHAR *path);
FRESULT __wrap_f_mkdir(const TCHAR *path) { writing(); return __real_f_mkdir(path); }
FRESULT __real_f_rename(const TCHAR *from, const TCHAR *to);
FRESULT __wrap_f_rename(const TCHAR *from, const TCHAR *to) { writing(); return __real_f_rename(from, to); }
FRESULT __real_f_unlink(const TCHAR *path);
FRESULT __wrap_f_unlink(const TCHAR *path) {
    writing();
    if(test.active && test.fail_unlink && !strcmp(path, test.fail_unlink)) {
        test.fail_unlink = NULL; /* A silent retry would succeed. */
        return FR_DISK_ERR;
    }
    return __real_f_unlink(path);
}
FRESULT __real_f_stat(const TCHAR *path, FILINFO *info);
FRESULT __wrap_f_stat(const TCHAR *path, FILINFO *info) {
    if(test.active && test.fail_stat && !strcmp(path, test.fail_stat)) {
        test.fail_stat = NULL;
        return FR_DISK_ERR;
    }
    return __real_f_stat(path, info);
}
FRESULT __real_f_open(FIL *file, const TCHAR *path, BYTE flags);
FRESULT __wrap_f_open(FIL *file, const TCHAR *path, BYTE flags) {
    if(flags & FA_WRITE) writing();
    FRESULT result = __real_f_open(file, path, flags);
    if(test.active && result == FR_OK) {
        ++test.files;
        /* verify-fail: the read-back of a copy sees one changed byte. */
        if(!strcmp(test.fault, "verify-fail") && flags == FA_READ && strstr(path, "KUI-copy-")) test.corrupt = file;
    }
    return result;
}
FRESULT __real_f_close(FIL *file);
FRESULT __wrap_f_close(FIL *file) {
    FRESULT result = __real_f_close(file);
    if(test.active) { assert(test.files); --test.files; }
    if(file == test.corrupt) test.corrupt = NULL;
    return result;
}
/* Giving the card back: the last step of every operation. */
FRESULT __real_f_mount(FATFS *mount, const TCHAR *path, BYTE now);
FRESULT __wrap_f_mount(FATFS *mount, const TCHAR *path, BYTE now) {
    FRESULT result = __real_f_mount(mount, path, now);
    return test.active && !mount && test.fail_release ? FR_INT_ERR : result;
}
FRESULT __real_f_opendir(DIR *dir, const TCHAR *path);
FRESULT __wrap_f_opendir(DIR *dir, const TCHAR *path) {
    if(test.active && test.fail_opendir && !strcmp(path, test.fail_opendir) && !test.skip_opendir--) {
        test.fail_opendir = NULL; test.skip_opendir = 0;
        return FR_DISK_ERR;
    }
    FRESULT result = __real_f_opendir(dir, path);
    if(test.active && result == FR_OK) ++test.dirs;
    return result;
}
FRESULT __real_f_closedir(DIR *dir);
FRESULT __wrap_f_closedir(DIR *dir) {
    FRESULT result = __real_f_closedir(dir);
    if(test.active) { assert(test.dirs); --test.dirs; }
    return result;
}
FRESULT __real_f_write(FIL *file, const void *data, UINT bytes, UINT *written);
FRESULT __wrap_f_write(FIL *file, const void *data, UINT bytes, UINT *written) {
    writing();
    if(test.active && test.fail_after && ++test.writes > test.fail_after) { *written = 0; return FR_DISK_ERR; }
    return __real_f_write(file, data, bytes, written);
}
FRESULT __real_f_read(FIL *file, void *data, UINT bytes, UINT *got);
FRESULT __wrap_f_read(FIL *file, void *data, UINT bytes, UINT *got) {
    FRESULT result = __real_f_read(file, data, bytes, got);
    if(result == FR_OK && file == test.corrupt && *got) { ((uint8_t *)data)[*got / 2u] ^= 0x10u; test.corrupt = NULL; }
    return result;
}

/* ---- Card helpers, used with the card mounted outside any operation ---- */
static void mounted(bool on) {
    if(on) { kui_media_set(&media); assert(kui_mount(&fs, log_line)); }
    else { assert(f_mount(NULL, "0:", 0) == FR_OK); kui_media_set(NULL); }
}
static void card_path(char out[600], const char *path) { assert(snprintf(out, 600, "0:%s", path) < 600); }
static uint8_t pattern(uint32_t seed, uint64_t at) {
    uint32_t x = seed ^ (uint32_t)(at * 2654435761u) ^ (uint32_t)(at >> 32);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return (uint8_t)x;
}
static void put(const char *path, uint64_t bytes, uint32_t seed) {
    char c[600]; card_path(c, path);
    FIL file; UINT written;
    assert(f_open(&file, c, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    static uint8_t chunk[65536];
    for(uint64_t at = 0; at < bytes;) {
        UINT n = bytes - at < sizeof(chunk) ? (UINT)(bytes - at) : (UINT)sizeof(chunk);
        for(UINT i = 0; i < n; ++i) chunk[i] = pattern(seed, at + i);
        assert(f_write(&file, chunk, n, &written) == FR_OK && written == n);
        at += n;
    }
    assert(f_close(&file) == FR_OK);
}
static void put_bytes(const char *path, const void *data, size_t bytes) {
    char c[600]; card_path(c, path);
    FIL file; UINT written;
    assert(f_open(&file, c, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    assert(f_write(&file, data, (UINT)bytes, &written) == FR_OK && written == bytes);
    assert(f_close(&file) == FR_OK);
}
static void folder(const char *path) { char c[600]; card_path(c, path); assert(f_mkdir(c) == FR_OK); }
static const uint16_t stamp_date = (uint16_t)((21u << 9) | (2u << 5) | 3u), stamp_time = (uint16_t)((4u << 11) | (5u << 5) | 3u);
static void stamp(const char *path) {
    char c[600]; card_path(c, path);
    FILINFO info; memset(&info, 0, sizeof(info));
    info.fdate = stamp_date; info.ftime = stamp_time;
    assert(f_utime(c, &info) == FR_OK);
}
static FRESULT look(const char *path, FILINFO *info) { char c[600]; card_path(c, path); return f_stat(c, info); }
static bool present(const char *path) { FILINFO info; return look(path, &info) == FR_OK; }
static bool same(const char *a, const char *b) {
    char ca[600], cb[600]; card_path(ca, a); card_path(cb, b);
    FIL x, y;
    assert(f_open(&x, ca, FA_READ) == FR_OK && f_open(&y, cb, FA_READ) == FR_OK);
    bool equal = f_size(&x) == f_size(&y);
    static uint8_t bx[8192], by[8192];
    while(equal) {
        UINT gx, gy;
        assert(f_read(&x, bx, sizeof(bx), &gx) == FR_OK && f_read(&y, by, sizeof(by), &gy) == FR_OK);
        if(gx != gy || memcmp(bx, by, gx)) equal = false;
        if(!gx) break;
    }
    assert(f_close(&x) == FR_OK && f_close(&y) == FR_OK);
    return equal;
}
/* Entries left by an unfinished copy, in one folder. */
static unsigned parts(const char *path) {
    char c[600]; card_path(c, path);
    DIR dir; FILINFO info; unsigned n = 0;
    assert(f_opendir(&dir, c) == FR_OK);
    while(f_readdir(&dir, &info) == FR_OK && info.fname[0]) if(strstr(info.fname, "KUI-copy-")) ++n;
    assert(f_closedir(&dir) == FR_OK);
    return n;
}
static unsigned entries(const char *path) {
    char c[600]; card_path(c, path);
    DIR dir; FILINFO info; unsigned n = 0;
    assert(f_opendir(&dir, c) == FR_OK);
    while(f_readdir(&dir, &info) == FR_OK && info.fname[0]) ++n;
    assert(f_closedir(&dir) == FR_OK);
    return n;
}

/* ---- Operations as the menu runs them ---- */
static struct kui_files_job job(enum kui_files_op op, const char *source, const char *target, const char *name) {
    struct kui_files_job j; memset(&j, 0, sizeof(j));
    j.op = op;
    snprintf(j.source, sizeof(j.source), "%s", source);
    snprintf(j.target, sizeof(j.target), "%s", target ? target : "");
    snprintf(j.name, sizeof(j.name), "%s", name ? name : "");
    return j;
}
static bool check(struct kui_files_job j, struct kui_files_preview *out) {
    test.progress = 0;
    bool ok = kui_files_preview(&j, out, log_line, cancel, progress);
    assert(ok == out->status.passed && out->status.complete && out->status.message[0]);
    assert(!ok || !strcmp(out->job.source, j.source));
    return ok;
}
static bool run(struct kui_files_job j, const struct kui_files_preview *totals, struct kui_app_status *out) {
    test.progress = 0;
    bool ok = kui_files_commit(&j, totals, out, log_line, cancel, progress);
    assert(ok == out->passed && out->complete && out->message[0]);
    return ok;
}
/* Checks, then runs with the name the check chose. */
static bool checked_run(enum kui_files_op op, const char *source, const char *target, struct kui_files_preview *pv,
                        struct kui_app_status *status) {
    if(!check(job(op, source, target, NULL), pv)) return false;
    assert(pv->ready);
    return run(job(op, source, target, pv->job.name), pv, status);
}
static void page(const char *path, enum kui_files_seek seek, const char *anchor, bool directory, bool folders,
                 struct kui_files_page *out) {
    struct kui_files_request r; memset(&r, 0, sizeof(r));
    snprintf(r.path, sizeof(r.path), "%s", path);
    snprintf(r.anchor, sizeof(r.anchor), "%s", anchor ? anchor : "");
    r.anchor_directory = directory; r.folders_only = folders; r.seek = seek;
    assert(kui_files_list(&r, out, log_line, cancel));
    assert(out->ok && !strcmp(out->path, path) && out->folders_only == folders);
}
static void rows(const struct kui_files_page *p, unsigned before, unsigned total, const char *const *names, unsigned count) {
    assert(p->before == before && p->total == total && p->count == count);
    for(unsigned i = 0; i < count; ++i) assert(!strcmp(p->entries[i].name, names[i]));
}

/* ---- Cases ---- */
static char long_name[160];
static void seed_list(void) {
    static const char *const dirs[] = {"zeta", "Beta", "alpha", "EPSILON", "Delta", "gamma"};
    folder("/List");
    for(unsigned i = 0; i < 6; ++i) { char p[64]; snprintf(p, sizeof(p), "/List/%s", dirs[i]); folder(p); }
    for(unsigned i = 15; i-- > 0;) {
        char p[64]; snprintf(p, sizeof(p), i % 2 ? "/List/F%02u.TXT" : "/List/f%02u.txt", i);
        put(p, 100u + i, i);
    }
    memset(long_name, 'x', sizeof(long_name) - 1u);
    memcpy(long_name, "long-", 5);
    memcpy(long_name + sizeof(long_name) - 5u, ".txt", 5);
    char p[200]; snprintf(p, sizeof(p), "/List/%s", long_name); put(p, 7, 99);
}
static void case_list(void) {
    struct kui_files_page p;
    static const char *const first[] = {"alpha", "Beta", "Delta", "EPSILON", "gamma", "zeta", "f00.txt", "F01.TXT"};
    static const char *const second[] = {"f02.txt", "F03.TXT", "f04.txt", "F05.TXT", "f06.txt", "F07.TXT", "f08.txt", "F09.TXT"};
    static const char *const third[] = {"f10.txt", "F11.TXT", "f12.txt", "F13.TXT", "f14.txt", "[Name too long]"};
    polls = 0;
    page("/List", KUI_FILES_SEEK_FIRST, NULL, false, false, &p);
    unsigned one_pass = polls;
    rows(&p, 0, 22, first, 8);
    assert(p.entries[0].directory && !p.entries[6].directory && p.entries[6].bytes == 100u && !p.entries[0].disabled);
    assert(!strcmp(p.first, "alpha") && p.first_directory && !strcmp(p.last, "F01.TXT") && !p.last_directory);
    page("/List", KUI_FILES_SEEK_NEXT, p.last, p.last_directory, false, &p);
    rows(&p, 8, 22, second, 8);
    page("/List", KUI_FILES_SEEK_NEXT, p.last, p.last_directory, false, &p);
    rows(&p, 16, 22, third, 6);
    assert(p.entries[5].disabled && !strcmp(p.last, long_name) && !p.entries[4].disabled);
    struct kui_files_page end;
    page("/List", KUI_FILES_SEEK_NEXT, p.last, false, false, &end);
    assert(!end.count && end.before == 22 && end.total == 22);
    page("/List", KUI_FILES_SEEK_PREVIOUS, p.first, p.first_directory, false, &p);
    rows(&p, 8, 22, second, 8);
    page("/List", KUI_FILES_SEEK_PREVIOUS, p.first, p.first_directory, false, &p);
    rows(&p, 0, 22, first, 8);
    /* Too little before the anchor for a page: the first page. */
    polls = 0;
    page("/List", KUI_FILES_SEEK_PREVIOUS, "Delta", true, false, &p);
    printf("MEASURE Files short backwards seek %u polls vs first page %u polls\n", polls, one_pass);
    rows(&p, 0, 22, first, 8);
    assert(polls == one_pass);
    /* The eighth and ninth predecessors turn up near the end. */
    static const char *const shifted[] = {"Beta", "Delta", "EPSILON", "gamma", "zeta", "f00.txt", "F01.TXT", "f02.txt"};
    page("/List", KUI_FILES_SEEK_PREVIOUS, "F03.TXT", false, false, &p);
    rows(&p, 1, 22, shifted, 8);
    page("/List", KUI_FILES_SEEK_PREVIOUS, "alpha", true, true, &p);
    rows(&p, 0, 6, first, 6);
    page("/List", KUI_FILES_SEEK_AT, "gamma", true, false, &p);
    assert(p.before == 4 && !strcmp(p.entries[0].name, "gamma") && !strcmp(p.entries[2].name, "f00.txt"));
    /* An anchor that is gone: the rows after where it was. */
    page("/List", KUI_FILES_SEEK_AT, "f045", false, false, &p);
    assert(p.before == 11 && !strcmp(p.entries[0].name, "F05.TXT"));
    page("/List", KUI_FILES_SEEK_FIRST, NULL, false, true, &p);
    rows(&p, 0, 6, first, 6);
    page("/List/alpha", KUI_FILES_SEEK_FIRST, NULL, false, false, &p);
    assert(!p.count && !p.total && !strcmp(p.message, "This folder is empty."));
    page("/List/alpha", KUI_FILES_SEEK_FIRST, NULL, false, true, &p);
    assert(!strcmp(p.message, "No folders here."));
    struct kui_files_request r; memset(&r, 0, sizeof(r));
    snprintf(r.path, sizeof(r.path), "/Nope");
    assert(!kui_files_list(&r, &p, log_line, cancel) && !p.ok && strstr(p.message, "no longer on the card"));
    snprintf(r.path, sizeof(r.path), "/List/../x");
    assert(!kui_files_list(&r, &p, log_line, cancel) && !strcmp(p.message, "Invalid folder"));
    snprintf(r.path, sizeof(r.path), "/List"); r.seek = KUI_FILES_SEEK_NEXT;
    assert(!kui_files_list(&r, &p, log_line, cancel)); /* NEXT needs an anchor */
    r.seek = KUI_FILES_SEEK_FIRST; test.cancelled = true;
    assert(!kui_files_list(&r, &p, log_line, cancel) && strstr(p.message, "stopped"));
    test.cancelled = false;
    page("/", KUI_FILES_SEEK_FIRST, NULL, false, false, &p);
    assert(p.count >= 1 && !strcmp(p.entries[0].name, "List"));
}
/* Drive the real menu reducer and service each requested listing from the card.
 * Insert in reverse order so a directory iterator alone cannot pass. */
enum { SCROLL_DIRS = 19, SCROLL_FILES = 3 };
static unsigned scroll_reads;

static void scroll_read(struct kui_shell *s) {
    struct kui_files_page listing;
    assert(kui_files_list(&s->files_request, &listing, log_line, cancel));
    kui_shell_set_files_listing(s, &listing);
    ++scroll_reads;
}
static void scroll_name(unsigned index, char out[32]) {
    if(index < SCROLL_DIRS) snprintf(out, 32, "Folder%02u", index);
    else snprintf(out, 32, "item%02u.bin", index - SCROLL_DIRS);
}
static void scroll_seed(void) {
    mounted(true);
    folder("/Scroll");
    for(unsigned i = SCROLL_DIRS + SCROLL_FILES; i-- > 0;) {
        char name[32], path[64];
        scroll_name(i, name);
        snprintf(path, sizeof(path), "/Scroll/%s", name);
        if(i < SCROLL_DIRS) folder(path);
        else put(path, 192 + i, i);
    }
    mounted(false);
}
static void scroll_view(struct kui_shell *s, bool picker, unsigned absolute, unsigned first) {
    const struct kui_files_page *p = kui_shell_files_page(s, picker);
    const unsigned total = picker ? SCROLL_DIRS : SCROLL_DIRS + SCROLL_FILES;
    assert(p->ok && p->total == total);
    assert(p->before + (picker ? s->files_pick_selected : s->files_selected) == absolute);
    assert((picker ? s->files_pick_scroll.first : s->files_scroll.first) == first);
    for(unsigned i = first; i < first + KUI_FILES_ROWS && i < total; ++i) {
        char name[32]; scroll_name(i, name);
        const struct kui_files_entry *e = kui_shell_files_row(s, picker, i);
        assert(e && !strcmp(e->name, name) && !e->disabled && e->directory == (i < SCROLL_DIRS));
    }
}
static void scroll_key(struct kui_shell *s, bool picker, unsigned key, unsigned absolute) {
    unsigned first = picker ? s->files_pick_scroll.first : s->files_scroll.first;
    if(absolute < first) first = absolute;
    if(absolute >= first + KUI_FILES_ROWS) first = absolute - KUI_FILES_ROWS + 1;
    enum kui_shell_action action = kui_shell_input(s, key, false);
    if(action == KUI_SHELL_FILES_LIST) scroll_read(s);
    else assert(action == KUI_SHELL_NONE);
    scroll_view(s, picker, absolute, first);
}
static void scroll_walk(struct kui_shell *s, bool picker, unsigned goal) {
    const unsigned total = picker ? SCROLL_DIRS : SCROLL_DIRS + SCROLL_FILES;
    scroll_view(s, picker, 0, 0);
    unsigned reads = scroll_reads;
    scroll_key(s, picker, KUI_SHELL_UP, 0);
    for(unsigned i = 1; i < total; ++i) {
        scroll_key(s, picker, KUI_SHELL_DOWN, i);
        if(i == KUI_FILES_ROWS) {
            unsigned boundary_reads = scroll_reads;
            scroll_key(s, picker, KUI_SHELL_UP, i - 1);
            scroll_key(s, picker, KUI_SHELL_DOWN, i);
            assert(scroll_reads == boundary_reads);
        }
    }
    scroll_key(s, picker, KUI_SHELL_DOWN, total - 1);
    assert(scroll_reads - reads == (total - 1) / KUI_FILES_ROWS);
    for(unsigned i = total - 1; i > 0; --i) scroll_key(s, picker, KUI_SHELL_UP, i - 1);
    for(unsigned i = 1; i <= goal; ++i) scroll_key(s, picker, KUI_SHELL_DOWN, i);
}
static void scroll_transfer(enum kui_files_op op, unsigned folder_index) {
    static struct kui_shell shell;
    static const struct kui_settings settings = {0};
    kui_shell_init(&shell, &settings);
    shell.page = KUI_SHELL_FILES;
    strcpy(shell.files_path, "/Scroll");
    assert(kui_shell_input(&shell, KUI_SHELL_R, false) == KUI_SHELL_FILES_LIST);
    scroll_read(&shell);
    scroll_walk(&shell, false, SCROLL_DIRS);
    assert(kui_shell_input(&shell, KUI_SHELL_X, false) == KUI_SHELL_NONE);
    assert(shell.page == KUI_SHELL_FILES_ACTIONS);
    assert(kui_shell_input(&shell, KUI_SHELL_DOWN, false) == KUI_SHELL_NONE);
    if(op == KUI_FILES_OP_MOVE) assert(kui_shell_input(&shell, KUI_SHELL_DOWN, false) == KUI_SHELL_NONE);
    assert(kui_shell_input(&shell, KUI_SHELL_A, false) == KUI_SHELL_FILES_LIST);
    assert(shell.page == KUI_SHELL_FILES_PICK && shell.files_request.folders_only && shell.files_job.op == op);
    assert(!strcmp(shell.files_job.source, "/Scroll/item00.bin"));
    scroll_read(&shell);
    scroll_walk(&shell, true, folder_index);
    assert(kui_shell_input(&shell, KUI_SHELL_A, false) == KUI_SHELL_FILES_LIST);
    char target[64], output[96];
    snprintf(target, sizeof(target), "/Scroll/Folder%02u", folder_index);
    snprintf(output, sizeof(output), "%s/item00.bin", target);
    assert(!strcmp(shell.files_request.path, target));
    scroll_read(&shell);
    assert(!kui_shell_files_page(&shell, true)->count);
    assert(kui_shell_input(&shell, KUI_SHELL_Y, false) == KUI_SHELL_FILES_CHECK);
    assert(!strcmp(shell.files_job.target, target));
    struct kui_files_preview preview;
    assert(check(shell.files_job, &preview));
    kui_shell_set_files_preview(&shell, &preview);
    assert(kui_shell_input(&shell, KUI_SHELL_A, false) == KUI_SHELL_FILES_RUN);
    struct kui_app_status status;
    assert(run(shell.files_job, &preview, &status));
    mounted(true);
    assert(present(output));
    if(op == KUI_FILES_OP_COPY) assert(same(shell.files_job.source, output));
    else assert(!present(shell.files_job.source) && same("/Scroll/Folder18/item00.bin", output));
    mounted(false);
}
/* Drive the same refresh requested on commit. The only row on the last
 * page disappears, but Up and Down must still work without pressing R. */
static void delete_last_page(void) {
    static struct kui_shell s;
    static const struct kui_settings settings = {0};
    mounted(true);
    folder("/Tail");
    for(unsigned i = 0; i <= 2 * KUI_FILES_ROWS; ++i) {
        char path[40];
        snprintf(path, sizeof(path), "/Tail/%02u.bin", i);
        put(path, 32, i);
    }
    mounted(false);
    kui_shell_init(&s, &settings);
    s.page = KUI_SHELL_FILES;
    strcpy(s.files_path, "/Tail");
    assert(kui_shell_input(&s, KUI_SHELL_R, false) == KUI_SHELL_FILES_LIST);
    scroll_read(&s);
    for(unsigned i = 0; i < 2 * KUI_FILES_ROWS; ++i)
        if(kui_shell_input(&s, KUI_SHELL_DOWN, false) == KUI_SHELL_FILES_LIST) scroll_read(&s);
    assert(kui_shell_input(&s, KUI_SHELL_X, false) == KUI_SHELL_NONE);
    for(int i = 0; i < 4; ++i) assert(kui_shell_input(&s, KUI_SHELL_DOWN, false) == KUI_SHELL_NONE);
    assert(kui_shell_input(&s, KUI_SHELL_A, false) == KUI_SHELL_FILES_CHECK);
    assert(s.files_job.op == KUI_FILES_OP_DELETE && !strcmp(s.files_job.source, "/Tail/16.bin"));
    struct kui_files_preview pv;
    struct kui_app_status st;
    assert(check(s.files_job, &pv));
    kui_shell_set_files_preview(&s, &pv);
    assert(kui_shell_input(&s, KUI_SHELL_A, false) == KUI_SHELL_FILES_RUN);
    assert(run(s.files_job, &pv, &st));
    scroll_read(&s);
    kui_shell_set_files_status(&s, &st);
    const struct kui_files_page *p = kui_shell_files_page(&s, false);
    assert(p->ok && p->count == 8 && p->before == 8 && p->total == 16);
    assert(!strcmp(p->first, "08.bin") && !strcmp(p->last, "15.bin"));
    assert(kui_shell_input(&s, KUI_SHELL_UP, false) == KUI_SHELL_FILES_LIST);
    scroll_read(&s);
    assert(!strcmp(kui_shell_files_row(&s, false, 7)->name, "07.bin"));
    assert(kui_shell_input(&s, KUI_SHELL_DOWN, false) == KUI_SHELL_NONE);
    assert(!strcmp(kui_shell_files_row(&s, false, 8)->name, "08.bin"));
}
static void case_scroll(void) {
    scroll_seed();
    scroll_transfer(KUI_FILES_OP_COPY, 18);
    scroll_transfer(KUI_FILES_OP_MOVE, 16);
    delete_last_page();
}
static void seed_tree(void) {
    folder("/Src"); folder("/Dst");
    put("/Src/data.bin", 100000, 1); stamp("/Src/data.bin");
    folder("/Src/tree"); folder("/Src/tree/sub"); folder("/Src/tree/sub/deeper"); folder("/Src/tree/empty");
    put("/Src/tree/a.txt", 0, 2);
    put("/Src/tree/sub/b.bin", 70000, 3); stamp("/Src/tree/sub/b.bin");
    put("/Src/tree/sub/deeper/c.txt", 5, 4);
    stamp("/Src/tree/sub");
}
static void same_tree(const char *a, const char *b) {
    static const char *const files[] = {"/a.txt", "/sub/b.bin", "/sub/deeper/c.txt"};
    static const char *const dirs[] = {"/sub", "/sub/deeper", "/empty"};
    char x[300], y[300];
    for(unsigned i = 0; i < 3; ++i) {
        snprintf(x, sizeof(x), "%s%s", a, files[i]); snprintf(y, sizeof(y), "%s%s", b, files[i]);
        assert(same(x, y));
        snprintf(x, sizeof(x), "%s%s", b, dirs[i]);
        FILINFO info; assert(look(x, &info) == FR_OK && (info.fattrib & AM_DIR));
    }
    snprintf(x, sizeof(x), "%s", b); assert(entries(x) == 3);
}
static void case_copy(void) {
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true); seed_tree(); mounted(false);
    assert(checked_run(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", &pv, &st));
    assert(!pv.directory && pv.files == 1 && pv.bytes == 100000 && pv.free_known && pv.free_bytes > 100000);
    assert(!pv.renamed && !strcmp(pv.job.name, "data.bin") && test.progress);
    assert(!strcmp(st.message, "Copied to /Dst") && st.line_count && strstr(st.lines[0], "read back and checked"));
    assert(st.done == st.total && st.total == 200000);
    mounted(true);
    FILINFO info;
    assert(same("/Src/data.bin", "/Dst/data.bin") && look("/Dst/data.bin", &info) == FR_OK);
    assert(info.fdate == stamp_date && info.ftime == stamp_time && !parts("/Dst"));
    mounted(false);
    /* The same name again takes the next number; so does a copy beside itself. */
    assert(checked_run(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", &pv, &st));
    assert(pv.renamed && !strcmp(pv.job.name, "data (2).bin") && st.line_count >= 2);
    assert(checked_run(KUI_FILES_OP_COPY, "/Src/data.bin", "/Src", &pv, &st) && !strcmp(pv.job.name, "data (2).bin"));
    mounted(true);
    assert(same("/Src/data.bin", "/Dst/data (2).bin") && same("/Src/data.bin", "/Src/data (2).bin"));
    mounted(false);
    /* A folder with everything below it. */
    assert(checked_run(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", &pv, &st));
    assert(pv.directory && pv.files == 3 && pv.folders == 3 && pv.bytes == 70005);
    mounted(true);
    same_tree("/Src/tree", "/Dst/tree");
    assert(look("/Dst/tree/sub", &info) == FR_OK && info.fdate == stamp_date && info.ftime == stamp_time);
    assert(look("/Dst/tree/sub/b.bin", &info) == FR_OK && info.fdate == stamp_date);
    assert(!parts("/Dst") && entries("/Dst") == 3);
    mounted(false);
    /* Never into itself; the check refuses before anything is written. */
    assert(!check(job(KUI_FILES_OP_COPY, "/Src/tree", "/Src/tree/sub", NULL), &pv));
    assert(strstr(pv.status.message, "copied into itself") && !pv.ready);
    assert(!check(job(KUI_FILES_OP_COPY, "/Src/tree", "/Src/tree", NULL), &pv));
    assert(!check(job(KUI_FILES_OP_COPY, "/Src/missing", "/Dst", NULL), &pv) && strstr(pv.status.message, "no longer"));
    assert(!check(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Nope", NULL), &pv) && strstr(pv.status.message, "destination"));
    assert(!check(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Src/data.bin", NULL), &pv) && strstr(pv.status.message, "not a folder"));
    /* A commit whose name was taken since its check refuses to replace it. */
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", "data.bin"), NULL, &st) && strstr(st.message, "now taken"));
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/tree", "/Src/tree/sub", "tree"), NULL, &st) && strstr(st.message, "into itself"));
    /* Copies of the K-UI files themselves are allowed. */
    mounted(true); folder("/KUI"); put("/KUI/runtime.kui", 3000, 9); mounted(false);
    assert(checked_run(KUI_FILES_OP_COPY, "/KUI/runtime.kui", "/Dst", &pv, &st));
    mounted(true); assert(same("/KUI/runtime.kui", "/Dst/runtime.kui")); mounted(false);
}
static void case_cancel(void) {
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true); seed_tree(); mounted(false);
    assert(check(job(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", NULL), &pv));
    test.cancel_after = 3;
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", pv.job.name), &pv, &st));
    assert(st.stopped && !st.errors && !strcmp(st.message, "Copy stopped") && strstr(st.lines[0], "partial copy was removed"));
    test.cancelled = false; test.cancel_after = 0;
    mounted(true);
    assert(!entries("/Dst") && entries("/Src/tree") == 3);
    mounted(false);
    /* A single large file stopped part way leaves nothing either. */
    test.cancel_after = 2;
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", "data.bin"), NULL, &st) && st.stopped);
    test.cancelled = false; test.cancel_after = 0;
    mounted(true); assert(!entries("/Dst")); mounted(false);
    /* Stop while counting. */
    test.cancel_after = 1;
    assert(!check(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv) && pv.status.stopped);
    test.cancelled = false; test.cancel_after = 0;
    /* Stop part way through a delete keeps what is left. */
    assert(check(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv) && pv.files == 3 && pv.folders == 3);
    test.cancel_after = 2;
    assert(!run(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv, &st));
    assert(st.stopped && !strcmp(st.message, "Delete stopped") && strstr(st.lines[0], "the rest remain"));
    test.cancelled = false; test.cancel_after = 0;
    mounted(true); assert(present("/Src/tree")); mounted(false);
    /* Stopped before starting: nothing happens. */
    test.cancelled = true;
    assert(!run(job(KUI_FILES_OP_MKDIR, "/", NULL, "Never"), NULL, &st) && st.stopped);
    test.cancelled = false;
    mounted(true); assert(!present("/Never")); mounted(false);
}
static void case_write_fail(void) {
    struct kui_app_status st;
    mounted(true); seed_tree(); mounted(false);
    test.fail_after = 1; test.writes = 0;
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", "data.bin"), NULL, &st));
    assert(!st.stopped && st.errors && !strcmp(st.message, "Cannot write the copy"));
    assert(strstr(st.lines[0], "partial copy was removed"));
    test.writes = 0;
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", "tree"), NULL, &st));
    test.fail_after = 0;
    mounted(true); assert(!entries("/Dst") && entries("/Src/tree") == 3); mounted(false);
}
static void case_verify_fail(void) {
    struct kui_app_status st;
    mounted(true); seed_tree(); mounted(false);
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/data.bin", "/Dst", "data.bin"), NULL, &st));
    assert(!strcmp(st.message, "The copy does not match the source") && strstr(st.lines[0], "partial copy was removed"));
    assert(!run(job(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", "tree"), NULL, &st));
    assert(!strcmp(st.message, "The copy does not match the source"));
    mounted(true); assert(!entries("/Dst")); mounted(false);
}
static void case_full(void) {
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true);
    folder("/Big");
    DWORD clusters; FATFS *mounted_fs;
    assert(f_getfree("0:", &clusters, &mounted_fs) == FR_OK);
    uint64_t free_bytes = (uint64_t)clusters * mounted_fs->csize * 512u;
    /* More than half the free space: one copy cannot fit. */
    put("/Big/big.bin", free_bytes / 2u + 4u * 1048576u, 5);
    mounted(false);
    assert(!check(job(KUI_FILES_OP_COPY, "/Big/big.bin", "/", NULL), &pv));
    assert(strstr(pv.status.message, "Not enough free space") && pv.free_known);
    /* The card filling part way (the check skipped) removes the partial copy. */
    assert(!run(job(KUI_FILES_OP_COPY, "/Big/big.bin", "/", "big.bin"), NULL, &st));
    assert(!strcmp(st.message, "The card is full") && strstr(st.lines[0], "partial copy was removed"));
    mounted(true); assert(!present("/big.bin") && !parts("/")); mounted(false);
}
static void case_move(void) {
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true); seed_tree(); folder("/KUI"); put("/KUI/runtime.kui", 100, 7); put("/Dst/data.bin", 10, 8); mounted(false);
    assert(checked_run(KUI_FILES_OP_MOVE, "/Src/data.bin", "/Dst", &pv, &st));
    assert(pv.renamed && !strcmp(pv.job.name, "data (2).bin") && !strcmp(st.message, "Moved to /Dst"));
    mounted(true);
    FILINFO info;
    assert(!present("/Src/data.bin") && look("/Dst/data (2).bin", &info) == FR_OK && info.fsize == 100000);
    assert(info.fdate == stamp_date);
    mounted(false);
    assert(checked_run(KUI_FILES_OP_MOVE, "/Src/tree", "/Dst", &pv, &st) && !pv.renamed);
    mounted(true);
    assert(!present("/Src/tree") && present("/Dst/tree/sub/deeper/c.txt") && entries("/Dst/tree") == 3);
    mounted(false);
    assert(!check(job(KUI_FILES_OP_MOVE, "/Dst/tree", "/Dst/tree/sub", NULL), &pv) && strstr(pv.status.message, "moved into itself"));
    assert(!check(job(KUI_FILES_OP_MOVE, "/Dst/tree", "/Dst", NULL), &pv) && strstr(pv.status.message, "already in this folder"));
    assert(!check(job(KUI_FILES_OP_MOVE, "/KUI/runtime.kui", "/Dst", NULL), &pv) && strstr(pv.status.message, "K-UI needs"));
    assert(!check(job(KUI_FILES_OP_MOVE, "/KUI", "/Dst", NULL), &pv) && strstr(pv.status.message, "cannot be moved"));
    assert(!run(job(KUI_FILES_OP_MOVE, "/KUI/runtime.kui", "/Dst", "runtime.kui"), NULL, &st) && strstr(st.message, "K-UI needs"));
    /* A name taken since the check is never replaced. */
    mounted(true); put("/Src/x.txt", 3, 11); put("/Dst/x.txt", 4, 12); mounted(false);
    assert(!run(job(KUI_FILES_OP_MOVE, "/Src/x.txt", "/Dst", "x.txt"), NULL, &st) && strstr(st.message, "now taken"));
    assert(!check(job(KUI_FILES_OP_MOVE, "/Src/x.txt", "/Src/x.txt", NULL), &pv) && strstr(pv.status.message, "not a folder"));
    mounted(true);
    FILINFO kept;
    assert(present("/KUI/runtime.kui") && look("/Dst/x.txt", &kept) == FR_OK && kept.fsize == 4 && present("/Src/x.txt"));
    mounted(false);
}
static void case_stale(void) {
    struct kui_files_preview pv, copy;
    struct kui_app_status st;
    mounted(true);
    seed_tree();
    put("/Test", 111, 9);
    mounted(false);

    /* The menu approved one file. A subsequent mount finds a directory. */
    assert(check(job(KUI_FILES_OP_DELETE, "/Test", NULL, NULL), &pv) && !pv.directory);
    mounted(true);
    assert(f_unlink("0:/Test") == FR_OK);
    folder("/Test"); put("/Test/Other.bin", 450, 3);
    mounted(false);
    assert(!run(pv.job, &pv, &st) && strstr(st.message, "changed"));
    mounted(true); assert(present("/Test/Other.bin")); mounted(false);

    /* The volume changed but all visible item metadata stayed identical. */
    assert(check(job(KUI_FILES_OP_MOVE, "/Src/data.bin", "/Dst", NULL), &pv));
    test.other_volume = true;
    assert(!run(pv.job, &pv, &st) && strstr(st.message, "changed"));
    test.other_volume = false;
    struct kui_files_job other = pv.job;
    strcpy(other.name, "different.bin");
    assert(!run(other, &pv, &st) && strstr(st.message, "changed"));
    mounted(true);
    assert(!entries("/Dst") && present("/Src/data.bin"));
    put("/Src/data.bin", 101, 2);
    mounted(false);
    assert(!run(pv.job, &pv, &st) && strstr(st.message, "changed"));
    assert(checked_run(KUI_FILES_OP_MOVE, "/Src/data.bin", "/Dst", &pv, &st));

    /* The same file count, bytes and root metadata can hide a new child. */
    assert(check(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv));
    assert(check(job(KUI_FILES_OP_COPY, "/Src/tree", "/Dst", NULL), &copy));
    mounted(true);
    assert(f_rename("0:/Src/tree/sub/deeper/c.txt", "0:/Src/tree/sub/deeper/d.txt") == FR_OK);
    mounted(false);
    assert(!run(pv.job, &pv, &st) && strstr(st.message, "changed"));
    assert(!run(copy.job, &copy, &st) && strstr(st.message, "changed"));
    assert(check(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv));
    test.cancel_after = 1;
    assert(!run(pv.job, &pv, &st) && st.stopped);
    test.cancelled = false; test.cancel_after = 0;
    mounted(true);
    assert(!parts("/Dst") && !present("/Dst/tree") && present("/Dst/data.bin"));
    assert(present("/Src/tree/a.txt") && present("/Src/tree/empty") && present("/Src/tree/sub/b.bin"));
    assert(present("/Src/tree/sub/deeper/d.txt"));
    mounted(false);
    assert(run(pv.job, &pv, &st));
    mounted(true); assert(!present("/Src/tree")); mounted(false);
}
static void delete_failures(void) {
    static struct kui_shell shell;
    struct kui_files_preview pv;
    struct kui_app_status st;
    mounted(true);
    folder("/Fruit"); put("/Fruit/a.txt", 1, 3); put("/Fruit/b.txt", 1, 4); folder("/Fruit/empty");
    mounted(false);
    const char *const failed[] = {"0:/Fruit/a.txt", "0:/Fruit/b.txt", "0:/Fruit"};
    for(unsigned i = 0; i < 3; ++i) {
        assert(check(job(KUI_FILES_OP_DELETE, "/Fruit", NULL, NULL), &pv));
        test.fail_unlink = failed[i];
        assert(!run(pv.job, &pv, &st) && !test.fail_unlink && st.errors && !st.stopped);
        assert(st.done == (i == 2 ? 2u : i) && st.total == (i == 2 ? 3u : 4u));
        kui_shell_init(&shell, NULL);
        kui_shell_set_files_status(&shell, &st);
        assert(shell.files_notice_error);
        assert(strstr(shell.files_notice, i == 0 ? "0 files and 0 folders deleted. Failed at a.txt" :
            i == 1 ? "1 file and 0 folders deleted. Failed at b.txt" :
                     "1 file and 1 folder deleted. Failed at Fruit"));
        assert(strstr(shell.files_notice_detail, i == 2 ? "Cannot delete folder" : "Cannot delete file"));
        assert(strstr(shell.files_notice_detail, "FatFs 1"));
        mounted(true);
        assert(present("/Fruit") && entries("/Fruit") == (i == 0 ? 3u : i == 1 ? 2u : 0u));
        assert(present("/Fruit/a.txt") == (i == 0));
        assert(present("/Fruit/b.txt") == (i != 2));
        assert(present("/Fruit/empty") == (i != 2));
        mounted(false);
    }
}
static void delete_read_only(void) {
    static struct kui_shell shell;
    struct kui_files_preview pv;
    struct kui_app_status st;
    struct kui_files_job del = job(KUI_FILES_OP_DELETE, "/ReadOnly", NULL, NULL);
    mounted(true);
    folder("/ReadOnly");
    assert(f_chmod("0:/ReadOnly", AM_RDO, AM_RDO) == FR_OK);
    mounted(false);
    assert(check(del, &pv) && pv.read_only == 1 && !pv.files && !pv.folders);
    mounted(true);
    put("/ReadOnly/child.bin", 4, 8);
    assert(f_chmod("0:/ReadOnly/child.bin", AM_RDO, AM_RDO) == FR_OK);
    mounted(false);
    assert(check(job(KUI_FILES_OP_DETAILS, "/ReadOnly", NULL, NULL), &pv));
    assert((pv.attributes & AM_RDO) && pv.read_only == 1);
    assert(check(del, &pv) && pv.read_only == 2);
    kui_shell_init(&shell, NULL);
    shell.page = KUI_SHELL_FILES_CONFIRM;
    shell.files_job = del;
    kui_shell_set_files_preview(&shell, &pv);
    assert(kui_shell_files_ready(&shell));
    assert(kui_shell_input(&shell, KUI_SHELL_B, false) == KUI_SHELL_NONE);
    FILINFO info;
    mounted(true);
    assert(look("/ReadOnly", &info) == FR_OK && (info.fattrib & AM_RDO));
    assert(look("/ReadOnly/child.bin", &info) == FR_OK && (info.fattrib & AM_RDO));
    mounted(false);
    assert(checked_run(KUI_FILES_OP_DELETE, "/ReadOnly", NULL, &pv, &st));
    mounted(true); assert(!present("/ReadOnly")); mounted(false);
}
static void case_delete(void) {
    delete_failures();
    delete_read_only();
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true);
    seed_tree(); folder("/KUI"); folder("/KUI/apps"); folder("/KUI/apps/games");
    put("/KUI/runtime.kui", 100, 7); put("/KUI/apps/games/retail-boot.kui", 100, 8); put("/KUI/apps/games/probe.kui", 10, 9);
    folder("/KUI/covers"); put("/KUI/covers/x.kcv", 512, 10);
    char c[600]; card_path(c, "/Src/tree/sub/b.bin"); assert(f_chmod(c, AM_RDO, AM_RDO) == FR_OK);
    card_path(c, "/Src/tree/empty"); assert(f_chmod(c, AM_RDO, AM_RDO) == FR_OK);
    mounted(false);
    assert(check(job(KUI_FILES_OP_DELETE, "/Src/data.bin", NULL, NULL), &pv) && pv.files == 1 && pv.bytes == 100000);
    assert(run(job(KUI_FILES_OP_DELETE, "/Src/data.bin", NULL, NULL), &pv, &st) && !strcmp(st.message, "Deleted data.bin"));
    assert(check(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv));
    assert(pv.directory && pv.files == 3 && pv.folders == 3 && pv.read_only == 2 && pv.bytes == 70005);
    assert(run(job(KUI_FILES_OP_DELETE, "/Src/tree", NULL, NULL), &pv, &st) && st.done == st.total && st.total == 7);
    mounted(true); assert(!present("/Src/tree") && !entries("/Src")); mounted(false);
    /* What K-UI needs to start stays, whichever way it is named. */
    static const char *const kept[] = {"/KUI/runtime.kui", "/KUI", "/KUI/apps", "/KUI/apps/games",
        "/KUI/apps/games/retail-boot.kui", "/kui/RUNTIME.KUI"};
    for(unsigned i = 0; i < 6; ++i) {
        assert(!check(job(KUI_FILES_OP_DELETE, kept[i], NULL, NULL), &pv) && strstr(pv.status.message, "K-UI needs"));
        assert(!run(job(KUI_FILES_OP_DELETE, kept[i], NULL, NULL), NULL, &st) && strstr(st.message, "cannot be deleted"));
    }
    assert(run(job(KUI_FILES_OP_DELETE, "/KUI/apps/games/probe.kui", NULL, NULL), NULL, &st));
    assert(run(job(KUI_FILES_OP_DELETE, "/KUI/covers", NULL, NULL), NULL, &st));
    assert(!run(job(KUI_FILES_OP_DELETE, "/KUI/covers", NULL, NULL), NULL, &st) && strstr(st.message, "no longer"));
    assert(!run(job(KUI_FILES_OP_DELETE, "/", NULL, NULL), NULL, &st));
    mounted(true);
    assert(present("/KUI/runtime.kui") && present("/KUI/apps/games/retail-boot.kui"));
    assert(!present("/KUI/apps/games/probe.kui") && !present("/KUI/covers"));
    mounted(false);
}
static void case_rename(void) {
    struct kui_app_status st;
    mounted(true); seed_tree(); folder("/KUI"); put("/KUI/runtime.kui", 100, 7); mounted(false);
    assert(run(job(KUI_FILES_OP_RENAME, "/Src/data.bin", NULL, "renamed.bin"), NULL, &st) && !strcmp(st.message, "Renamed to renamed.bin"));
    assert(!run(job(KUI_FILES_OP_RENAME, "/Src/renamed.bin", NULL, "tree"), NULL, &st) && strstr(st.message, "already has that name"));
    assert(run(job(KUI_FILES_OP_RENAME, "/Src/renamed.bin", NULL, "RENAMED.BIN"), NULL, &st));
    assert(run(job(KUI_FILES_OP_RENAME, "/Src/tree", NULL, "Tree 2"), NULL, &st));
    assert(run(job(KUI_FILES_OP_RENAME, "/Src/Tree 2", NULL, "Tree 2"), NULL, &st) && strstr(st.message, "unchanged"));
    assert(!run(job(KUI_FILES_OP_RENAME, "/KUI/runtime.kui", NULL, "old.kui"), NULL, &st) && strstr(st.message, "cannot be renamed"));
    assert(!run(job(KUI_FILES_OP_RENAME, "/Src/missing", NULL, "x"), NULL, &st) && strstr(st.message, "no longer"));
    assert(!run(job(KUI_FILES_OP_RENAME, "/Src/Tree 2", NULL, "bad/name"), NULL, &st) && !strcmp(st.message, "Invalid operation"));
    mounted(true);
    DIR dir; FILINFO info; char c[600]; card_path(c, "/Src");
    bool upper = false;
    assert(f_opendir(&dir, c) == FR_OK);
    while(f_readdir(&dir, &info) == FR_OK && info.fname[0]) if(!strcmp(info.fname, "RENAMED.BIN")) upper = true;
    assert(f_closedir(&dir) == FR_OK);
    assert(upper && present("/Src/Tree 2/sub/b.bin") && !present("/Src/tree/sub") && present("/KUI/runtime.kui"));
    mounted(false);
}
static void case_mkdir(void) {
    struct kui_app_status st;
    mounted(true); seed_tree(); mounted(false);
    assert(run(job(KUI_FILES_OP_MKDIR, "/", NULL, "New Folder"), NULL, &st) && !strcmp(st.message, "Created folder New Folder"));
    assert(!run(job(KUI_FILES_OP_MKDIR, "/", NULL, "new folder"), NULL, &st) && strstr(st.message, "already here"));
    assert(run(job(KUI_FILES_OP_MKDIR, "/Src/tree", NULL, "inner"), NULL, &st));
    assert(!run(job(KUI_FILES_OP_MKDIR, "/Nope", NULL, "x"), NULL, &st) && strstr(st.message, "no longer"));
    assert(!run(job(KUI_FILES_OP_MKDIR, "/", NULL, "trailing."), NULL, &st));
    mounted(true);
    FILINFO info;
    assert(look("/New Folder", &info) == FR_OK && (info.fattrib & AM_DIR) && present("/Src/tree/inner"));
    mounted(false);
    struct kui_files_preview pv;
    assert(check(job(KUI_FILES_OP_DETAILS, "/Src/tree", NULL, NULL), &pv) && !pv.ready);
    assert(pv.files == 3 && pv.folders == 4 && pv.bytes == 70005 && pv.directory);
    assert(check(job(KUI_FILES_OP_DETAILS, "/Src/data.bin", NULL, NULL), &pv));
    assert(pv.files == 1 && pv.bytes == 100000 && pv.date == stamp_date && pv.time == stamp_time && !pv.directory);
    assert(!check(job(KUI_FILES_OP_DETAILS, "/", NULL, NULL), &pv));
}
static void pvr_stride(uint8_t *out, size_t *bytes) {
    /* 64x32 RGB565 stride texture, left half magenta, right half green. */
    size_t payload = 64u * 32u * 2u;
    memcpy(out, "PVRT", 4);
    uint32_t chunk = (uint32_t)(8u + payload);
    for(unsigned i = 0; i < 4; ++i) out[4 + i] = (uint8_t)(chunk >> (8 * i));
    out[8] = 1; out[9] = 9; out[10] = out[11] = 0;
    out[12] = 64; out[13] = 0; out[14] = 32; out[15] = 0;
    for(unsigned y = 0; y < 32; ++y)
        for(unsigned x = 0; x < 64; ++x) {
            uint16_t c = x < 32 ? 0xF81F : 0x07E0;
            out[16 + (y * 64 + x) * 2] = (uint8_t)c; out[17 + (y * 64 + x) * 2] = (uint8_t)(c >> 8);
        }
    *bytes = 16 + payload;
}
static void case_picture(void) {
    static uint16_t pixels[KUI_FILES_PICTURE_EDGE * KUI_FILES_PICTURE_EDGE];
    static uint8_t texture[16 + 64 * 32 * 2];
    size_t texture_bytes;
    pvr_stride(texture, &texture_bytes);
    mounted(true);
    folder("/Pictures");
    /* Saved screenshots use this full-size bottom-up BGR24 BMP layout. */
    const uint32_t bmp_bytes=54u+640u*480u*3u;
    uint8_t *bmp=calloc(1,bmp_bytes);assert(bmp);bmp[0]='B';bmp[1]='M';
    const unsigned offsets[]={2u,10u,14u,18u,22u,34u};
    const uint32_t values[]={bmp_bytes,54u,40u,640u,480u,640u*480u*3u};
    for(unsigned i=0;i<6u;i++)for(unsigned b=0;b<4u;b++)bmp[offsets[i]+b]=(uint8_t)(values[i]>>(8u*b));
    bmp[26]=1u;bmp[28]=24u;
    for(unsigned y=0;y<480u;y++)for(unsigned x=0;x<640u;x++)bmp[54u+(y*640u+x)*3u+(y<240u?0u:2u)]=255u;
    put_bytes("/Pictures/capture.bmp",bmp,bmp_bytes);free(bmp);
    put_bytes("/Pictures/rgb.png", cover_png_rgb, sizeof(cover_png_rgb));
    put_bytes("/Pictures/alpha.png", cover_png_rgba, sizeof(cover_png_rgba));
    put_bytes("/Pictures/photo.jpg", cover_jpeg, sizeof(cover_jpeg));
    put_bytes("/Pictures/0GDTEX.PVR", texture, texture_bytes);
    put_bytes("/Pictures/fake.png", "not a picture", 13);
    put("/Pictures/huge.png", KUI_FILES_PICTURE_MAX_BYTES + 1u, 3);
    put("/Pictures/notes.txt", 10, 4);
    mounted(false);
    struct kui_files_picture pic;
    assert(kui_files_picture("/Pictures/rgb.png", pixels, &pic, log_line, cancel));
    assert(pic.ok && !strcmp(pic.format, "PNG") && pic.width == 64 && pic.height == 48 && pic.bytes == sizeof(cover_png_rgb));
    assert(kui_files_picture("/Pictures/capture.bmp",pixels,&pic,log_line,cancel));
    assert(pic.ok && !strcmp(pic.format,"BMP") && pic.width==640u && pic.height==480u && pic.bytes==bmp_bytes);
    assert(pixels[60u*KUI_FILES_PICTURE_EDGE+136u]==0xf800u);
    assert(pixels[210u*KUI_FILES_PICTURE_EDGE+136u]==0x001fu);
    assert(kui_files_picture("/Pictures/rgb.png",pixels,&pic,log_line,cancel));
    /* Wider than tall: navy above and below, picture in the middle. */
    assert(pixels[0] == 0x0864u && pixels[(KUI_FILES_PICTURE_EDGE / 2u) * KUI_FILES_PICTURE_EDGE + 136u] != 0x0864u);
    assert(kui_files_picture("/Pictures/alpha.png", pixels, &pic, log_line, cancel) && pic.ok);
    assert(kui_files_picture("/Pictures/photo.jpg", pixels, &pic, log_line, cancel) && !strcmp(pic.format, "JPEG"));
    assert(kui_files_picture("/Pictures/0GDTEX.PVR", pixels, &pic, log_line, cancel));
    assert(!strcmp(pic.format, "PVR texture") && pic.width == 64 && pic.height == 32);
    unsigned mid = KUI_FILES_PICTURE_EDGE / 2u;
    assert(pixels[mid * KUI_FILES_PICTURE_EDGE + 20u] == 0xF81Fu && pixels[mid * KUI_FILES_PICTURE_EDGE + 250u] == 0x07E0u);
    assert(!kui_files_picture("/Pictures/fake.png", pixels, &pic, log_line, cancel) && strstr(pic.message, "not a picture"));
    assert(!kui_files_picture("/Pictures/huge.png", pixels, &pic, log_line, cancel) && strstr(pic.message, "up to 3 MB"));
    assert(!kui_files_picture("/Pictures/notes.txt", pixels, &pic, log_line, cancel) && strstr(pic.message, "Only PNG"));
    assert(!kui_files_picture("/Pictures/gone.png", pixels, &pic, log_line, cancel) && strstr(pic.message, "no longer"));
    assert(!kui_files_picture("bad", pixels, &pic, log_line, cancel) && !pic.ok);
}

/* Gives /KUI/vmu-testing the 8.3 name VMU-TEST, as Linux does with the
 * nonumtail mount option, so that FatFs opens it as /KUI/vmu-test. */
static void alias_card_folder(void) {
    static uint8_t sector[512];
    for(uint64_t at = 0; at < test.blocks; ++at) {
        assert(!read_image(NULL, (uint32_t)at, 1, sector));
        for(unsigned i = 32; i < 512; i += 32) {
            if(memcmp(sector + i, "VMU-TE~1   ", 11) || sector[i - 32 + 11] != 0x0f) continue;
            memcpy(sector + i, "VMU-TEST", 8);
            uint8_t sum = 0;
            for(unsigned b = 0; b < 11; ++b) sum = (uint8_t)((sum >> 1 | sum << 7) + sector[i + b]);
            for(unsigned e = i; e >= 32 && sector[e - 32 + 11] == 0x0f; e -= 32) sector[e - 32 + 13] = sum;
            assert(!write_image(NULL, (uint32_t)at, 1, sector));
            return;
        }
    }
    assert(!"alias not found");
}
/* Everything that takes saves away needs the second confirmation, whatever
 * the path is called; everything else behaves as before. */
static void case_saves(void) {
    static const char *const held[] = {"/KUI/vmu-test", "/KUI/vmu-test/p0001", "/KUI/vmu-test/p0001/card.vmd",
        "/kui/VMU-Test/P0001", "/KUI/vmu", "/KUI/vmu/history", "/KUI/backups", "/KUI/Backups/one.vmu"};
    static const enum kui_files_saves kinds[] = {KUI_FILES_SAVES_CARDS, KUI_FILES_SAVES_CARDS, KUI_FILES_SAVES_CARDS,
        KUI_FILES_SAVES_CARDS, KUI_FILES_SAVES_RECORDS, KUI_FILES_SAVES_RECORDS, KUI_FILES_SAVES_BACKUPS,
        KUI_FILES_SAVES_BACKUPS};
    static const enum kui_files_op ops[] = {KUI_FILES_OP_DELETE, KUI_FILES_OP_MOVE, KUI_FILES_OP_RENAME};
    struct kui_files_preview pv; struct kui_app_status st;
    mounted(true);
    bool fat = fs.fs_type != FS_EXFAT;
    folder("/Other"); folder("/KUI"); put("/KUI/runtime.kui", 100, 7);
    folder("/KUI/vmu-test"); folder("/KUI/vmu-test/p0001"); put("/KUI/vmu-test/p0001/card.vmd", 5000, 1);
    folder("/KUI/vmu"); folder("/KUI/vmu/history"); put("/KUI/vmu/history/a.bin", 10, 2);
    folder("/KUI/backups"); put("/KUI/backups/one.vmu", 20, 3);
    folder("/KUI/vmu-old"); folder("/KUI/covers");
    mounted(false);
    for(unsigned i = 0; i < sizeof(held) / sizeof(held[0]); ++i)
        for(unsigned k = 0; k < 3; ++k) {
            struct kui_files_job j = job(ops[k], held[i], ops[k] == KUI_FILES_OP_MOVE ? "/Other" : NULL,
                                         ops[k] == KUI_FILES_OP_DELETE ? NULL : "taken");
            const struct kui_files_preview *totals = NULL;
            if(ops[k] != KUI_FILES_OP_RENAME) {
                /* The check itself passes, so the first question is shown. */
                assert(check(j, &pv) && pv.ready && pv.saves == kinds[i]);
                snprintf(j.name, sizeof(j.name), "%s", pv.job.name);
                totals = &pv;
            }
            assert(!run(j, totals, &st) && strstr(st.message, "second confirmation"));
            assert(!run(j, NULL, &st) && strstr(st.message, "second confirmation"));
        }
    mounted(true);
    assert(present("/KUI/vmu-test/p0001/card.vmd") && present("/KUI/vmu/history/a.bin") && present("/KUI/backups/one.vmu"));
    assert(!entries("/Other") && entries("/KUI") == 6);
    mounted(false);
    /* Copying takes nothing away and stays as it was; so do near misses. */
    assert(checked_run(KUI_FILES_OP_COPY, "/KUI/vmu-test/p0001", "/Other", &pv, &st) && pv.saves == KUI_FILES_SAVES_NONE);
    assert(checked_run(KUI_FILES_OP_DELETE, "/Other/p0001", NULL, &pv, &st) && pv.saves == KUI_FILES_SAVES_NONE);
    assert(checked_run(KUI_FILES_OP_MOVE, "/KUI/covers", "/Other", &pv, &st) && pv.saves == KUI_FILES_SAVES_NONE);
    assert(run(job(KUI_FILES_OP_RENAME, "/KUI/vmu-old", NULL, "vmu-older"), NULL, &st));
    /* With the confirmation each one runs as before. */
    struct kui_files_job j = job(KUI_FILES_OP_RENAME, "/KUI/vmu-test/p0001", NULL, "p0002");
    j.saves_confirmed = true;
    assert(run(j, NULL, &st) && !strcmp(st.message, "Renamed to p0002"));
    j = job(KUI_FILES_OP_MOVE, "/KUI/backups/one.vmu", "/Other", NULL);
    assert(check(j, &pv)); snprintf(j.name, sizeof(j.name), "%s", pv.job.name); j.saves_confirmed = true;
    assert(run(j, &pv, &st));
    j = job(KUI_FILES_OP_DELETE, "/KUI/vmu-test", NULL, NULL);
    assert(check(j, &pv)); j.saves_confirmed = true;
    assert(run(j, &pv, &st) && !strcmp(st.message, "Deleted vmu-test"));
    /* The confirmation opens no other door. */
    j = job(KUI_FILES_OP_DELETE, "/KUI", NULL, NULL); j.saves_confirmed = true;
    assert(!run(j, NULL, &st) && strstr(st.message, "cannot be deleted"));
    mounted(true);
    assert(!present("/KUI/vmu-test") && present("/Other/one.vmu") && present("/KUI/runtime.kui"));
    mounted(false);
    if(!fat) return; /* exFAT has no 8.3 names. */
    mounted(true); folder("/KUI/vmu-testing"); put("/KUI/vmu-testing/card.vmd", 40, 4); mounted(false);
    alias_card_folder();
    mounted(true); assert(present("/KUI/vmu-test/card.vmd") && present("/KUI/vmu-testing/card.vmd")); mounted(false);
    j = job(KUI_FILES_OP_DELETE, "/KUI/vmu-testing", NULL, NULL);
    assert(check(j, &pv) && pv.saves == KUI_FILES_SAVES_CARDS);
    assert(!run(j, &pv, &st) && strstr(st.message, "second confirmation"));
    assert(!run(job(KUI_FILES_OP_RENAME, "/KUI/vmu-testing/card.vmd", NULL, "x"), NULL, &st));
    j.saves_confirmed = true;
    assert(run(j, &pv, &st));
}

/* A counting walk gives the same answer from kept sectors as from the card,
 * with a fraction of the reads, and still works without memory for them. */
static bool counted(const struct kui_files_preview *a, const struct kui_files_preview *b) {
    return a->bytes == b->bytes && a->files == b->files && a->folders == b->folders && a->read_only == b->read_only &&
        a->tree_crc == b->tree_crc && a->source_crc == b->source_crc && a->volume_crc == b->volume_crc &&
        a->free_bytes == b->free_bytes && a->ready == b->ready && !strcmp(a->status.message, b->status.message) &&
        !strcmp(a->job.name, b->job.name);
}
static void case_count(void) {
    static const enum kui_files_op ops[] = {KUI_FILES_OP_DETAILS, KUI_FILES_OP_DELETE, KUI_FILES_OP_COPY};
    static const size_t refuse[] = {200000, 60000};
    struct kui_files_preview direct, kept; struct kui_app_status st;
    mounted(true);
    folder("/Tree"); folder("/Out");
    char p[96];
    for(unsigned i = 0; i < 40; ++i) {
        snprintf(p, sizeof(p), "/Tree/A folder with a long name %02u", i); folder(p);
        for(unsigned k = 0; k < 3; ++k) {
            snprintf(p, sizeof(p), "/Tree/A folder with a long name %02u/track%02u.bin", i, k); put(p, 10u + i * k, i + k);
        }
    }
    mounted(false);
    for(unsigned o = 0; o < 3; ++o) {
        struct kui_files_job j = job(ops[o], "/Tree", ops[o] == KUI_FILES_OP_COPY ? "/Out" : NULL, NULL);
        test.refuse = refuse[1]; test.reads = 0;
        assert(check(j, &direct) && direct.files == 120 && direct.folders == 40);
        unsigned long before = test.reads;
        test.refuse = refuse[0]; test.reads = 0;
        assert(check(j, &kept) && counted(&direct, &kept));
        unsigned long half = test.reads;
        test.refuse = 0; test.reads = 0;
        assert(check(j, &kept) && counted(&direct, &kept));
        printf("count op %u: %lu card reads without kept sectors, %lu with half, %lu with all\n", (unsigned)ops[o], before, half, test.reads);
        assert(test.reads * 2 < before && half * 2 < before);
        assert(!kui_media_read_cache_active());
    }
    /* Stopping the walk, and a folder that changed since, end it as before. */
    test.cancel_after = 2;
    assert(!check(job(KUI_FILES_OP_DELETE, "/Tree", NULL, NULL), &kept) && kept.status.stopped);
    test.cancel_after = 0; test.cancelled = false;
    assert(!kui_media_read_cache_active());
    assert(check(job(KUI_FILES_OP_DELETE, "/Tree", NULL, NULL), &kept));
    mounted(true); put("/Tree/A folder with a long name 39/late.bin", 3, 3); mounted(false);
    assert(!run(job(KUI_FILES_OP_DELETE, "/Tree", NULL, NULL), &kept, &st) && strstr(st.message, "changed"));
    mounted(true); assert(entries("/Tree") == 40 && present("/Tree/A folder with a long name 00/track00.bin")); mounted(false);
    assert(checked_run(KUI_FILES_OP_DELETE, "/Tree", NULL, &kept, &st) && st.done == st.total && st.total == 162);
    mounted(true); assert(!present("/Tree")); mounted(false);
}

/* The free space beside a listing is FatFs's own figure, asked for once. */
static void case_space(void) {
    struct kui_files_request r; memset(&r, 0, sizeof(r));
    struct kui_files_page p; struct kui_app_status st;
    strcpy(r.path, "/");
    mounted(true); put("/a.bin", 3000000, 1); folder("/Dir");
    bool fat = fs.fs_type != FS_EXFAT;
    mounted(false);
    for(unsigned round = 0; round < 3; ++round) {
        test.reads = 0;
        r.measure = false; assert(kui_files_list(&r, &p, log_line, cancel) && !p.free_known);
        unsigned long plain = test.reads;
        test.reads = 0;
        r.measure = true; assert(kui_files_list(&r, &p, log_line, cancel) && p.free_known);
        unsigned long measured = test.reads;
        mounted(true);
        DWORD spare; FATFS *at;
        assert(f_getfree("0:", &spare, &at) == FR_OK);
        assert(p.free_bytes == (uint64_t)spare * at->csize * 512u);
        assert(p.total_bytes == (uint64_t)(at->n_fatent - 2u) * at->csize * 512u && p.free_bytes < p.total_bytes);
        printf("space: %lu card reads for a page, %lu with the free space\n", plain, measured);
        assert(measured <= plain + (at->fs_type == FS_EXFAT ? 1u : 0u));
        if(round == 0) put("/Dir/b.bin", 20000000, 2);
        mounted(false);
        if(round == 1) assert(run(job(KUI_FILES_OP_DELETE, "/Dir/b.bin", NULL, NULL), NULL, &st));
    }
    assert(p.free_bytes > 60u * 1024u * 1024u && p.total_bytes < 97u * 1024u * 1024u);
    /* A listing that fails says nothing; without memory only the figure is missing. */
    strcpy(r.path, "/gone"); assert(!kui_files_list(&r, &p, log_line, cancel) && !p.free_known);
    strcpy(r.path, "/"); test.refuse = 30000;
    assert(kui_files_list(&r, &p, log_line, cancel) && p.total && p.free_known == fat);
    test.refuse = 0;
    if(!fat) return;
    /* A FAT32 card without a stored count stays unknown: the FAT is not read. */
    uint8_t sector[512];
    assert(!read_image(NULL, 1, 1, sector));
    memset(sector + 488, 0xff, 4);
    assert(!write_image(NULL, 1, 1, sector));
    test.reads = 0;
    assert(kui_files_list(&r, &p, log_line, cancel) && p.ok && !p.free_known && test.reads < 20);
}

/* ---- Card space ---- */
static struct kui_files_sizes sized;
static struct kui_app_status sized_status;
static bool measure(const char *path) {
    test.progress = 0;
    bool ok = kui_files_sizes(path, &sized, &sized_status, log_line, cancel, progress);
    assert(sized_status.complete && sized_status.message[0] && ok == sized_status.passed && !kui_media_read_cache_active());
    assert(ok ? !sized_status.errors && !sized_status.stopped : sized_status.stopped != !!sized_status.errors);
    assert(ok || (!sized.count && !sized.items && !sized.unknown && !sized.bytes && !sized.free_known));
    for(unsigned i = 1; i < sized.count; ++i) assert(sized.rows[i - 1u].bytes >= sized.rows[i].bytes);
    return ok;
}
static const struct kui_files_sized *row(const char *name) {
    for(unsigned i = 0; i < sized.count; ++i) if(!strcmp(sized.rows[i].name, name)) return &sized.rows[i];
    return NULL;
}
static enum kui_files_keep kept(const char *name) { assert(row(name)); return (enum kui_files_keep)row(name)->keep; }
/* Every row says what File Manager's own check of that item says. That check
 * refuses what K-UI needs; the check of a copy counts it the same way. */
static void as_checked(const char *path) {
    static struct kui_files_sizes held;
    struct kui_files_preview pv;
    struct kui_files_page p;
    struct kui_files_request r = {.measure = true};
    assert(measure(path));
    held = sized;
    uint64_t bytes = 0;
    for(unsigned i = 0; i < held.count; ++i) {
        const struct kui_files_sized *e = &held.rows[i];
        char item[KUI_FILES_PATH_CAP];
        bytes += e->bytes;
        if(e->keep == KUI_FILES_KEEP_NAME) continue;
        assert(kui_files_join(item, path, e->name));
        bool needed = e->keep == KUI_FILES_KEEP_NEEDED;
        assert(check(job(needed ? KUI_FILES_OP_COPY : KUI_FILES_OP_DELETE, item, needed ? "/" : NULL, NULL), &pv));
        assert(e->directory == pv.directory && e->bytes == pv.bytes && e->files == pv.files && e->folders == pv.folders);
        assert(e->source_crc == pv.source_crc && held.volume_crc == pv.volume_crc);
        if(e->directory) assert(e->tree_crc == pv.tree_crc);
        assert(needed || (e->keep == KUI_FILES_KEEP_SAVES) == (pv.saves != KUI_FILES_SAVES_NONE));
    }
    assert(held.items == held.count ? bytes == held.bytes : bytes < held.bytes);
    snprintf(r.path, sizeof(r.path), "%s", path);
    assert(kui_files_list(&r, &p, log_line, cancel) && p.free_known && held.free_known);
    assert(p.total == held.items + held.unknown && p.free_bytes == held.free_bytes && p.total_bytes == held.total_bytes);
}
/* levels folders inside each other below path, with a file at the bottom. */
static void nest(const char *path, unsigned levels) {
    char at[512];
    int n = snprintf(at, sizeof(at), "%s", path);
    folder(at);
    for(unsigned i = 0; i < levels; ++i) { n += snprintf(at + n, sizeof(at) - (size_t)n, "/n%02u", i); folder(at); }
    snprintf(at + n, sizeof(at) - (size_t)n, "/end.bin"); put(at, 77, levels);
}
static void sizes_reads(void) {
    static struct kui_files_sizes direct;
    static const size_t refuse[] = {60000, 200000, 0};
    unsigned long reads[3];
    char p[160];
    mounted(true);
    folder("/Many");
    for(unsigned i = 0; i < 200; ++i) {
        snprintf(p, sizeof(p), "/Many/A folder with a long name %03u", i); folder(p);
        for(unsigned k = 0; k < 4; ++k) {
            snprintf(p, sizeof(p), "/Many/A folder with a long name %03u/track%02u.bin", i, k); put(p, 1u + (i * 7u + k) % 90u, i + k);
        }
    }
    mounted(false);
    for(unsigned i = 0; i < 3; ++i) {
        test.refuse = refuse[i]; test.reads = 0;
        assert(measure("/Many") && sized.items == 200 && sized.count == 64 && !sized.unknown);
        reads[i] = test.reads;
        /* The first round had no kept sectors: the answer is the same. */
        if(!i) direct = sized; else assert(!memcmp(&direct, &sized, sizeof(sized)));
    }
    printf("MEASURE Card space of 200 folders with 4 files each: %lu card reads without kept sectors, %lu with half, %lu with all\n",
           reads[0], reads[1], reads[2]);
    assert(reads[2] * 2 < reads[0] && reads[2] <= reads[1]);
    /* One check of one of them, times 200, is what the same answer took. */
    struct kui_files_preview pv;
    snprintf(p, sizeof(p), "/Many/%s", sized.rows[0].name); test.reads = 0;
    assert(check(job(KUI_FILES_OP_DETAILS, p, NULL, NULL), &pv) && pv.bytes == sized.rows[0].bytes);
    printf("MEASURE Details of one of them: %lu card reads\n", test.reads);
    assert(reads[2] < 200u * test.reads);
}
static void case_sizes(void) {
    char p[1640];
    mounted(true);
    bool fat = fs.fs_type != FS_EXFAT;
    folder("/Games"); folder("/Games/None"); put("/Games/none.bin", 0, 1); folder("/Games/vmu"); put("/Games/vmu/x.bin", 9, 1);
    folder("/Games/Twin"); put("/Games/Twin/t.bin", 1000, 2); put("/Games/copy.zip", 1000, 3);
    folder("/Games/Big"); put("/Games/Big/track01.bin", 90000, 4); folder("/Games/Big/more"); folder("/Games/Big/more/yet");
    put("/Games/Big/more/yet/track02.bin", 5000, 5); stamp("/Games/Big/more/yet/track02.bin"); folder("/Games/Big/empty");
    folder("/Games/Three"); put("/Games/Three/a.bin", 600, 6); put("/Games/Three/b.bin", 600, 7); stamp("/Games/Three");
    folder("/KUI"); put("/KUI/runtime.kui", 100, 7); folder("/KUI/apps"); folder("/KUI/apps/games");
    put("/KUI/apps/games/retail-boot.kui", 100, 8); folder("/KUI/vmu-test"); folder("/KUI/vmu-test/p0001");
    put("/KUI/vmu-test/p0001/card.vmd", 5000, 1); put("/KUI/vmu-test/loose.bin", 3, 1); folder("/KUI/vmu");
    folder("/KUI/backups"); put("/KUI/backups/one.vmu", 20, 3); folder("/KUI/covers"); put("/KUI/covers/x.kcv", 512, 10);
    put("/top.bin", 1234, 11);
    memset(p, 'x', 140); p[0] = '/'; strcpy(p + 140, ".txt"); put(p, 31, 12);
    mounted(false);

    /* Rows and their order: the largest first, then as a listing orders them. */
    assert(measure("/Games") && sized.count == 7 && sized.items == 7 && !sized.unknown && sized.bytes == 98209);
    assert(!strcmp(sized.path, "/Games") && !strcmp(sized_status.message, "Measured 7 items, 95.9 KB"));
    static const char *const expected[] = {"Big", "Three", "Twin", "copy.zip", "vmu", "None", "none.bin"};
    for(unsigned i = 0; i < 7; ++i) assert(!strcmp(sized.rows[i].name, expected[i]) && sized.rows[i].keep == KUI_FILES_KEEP_NO);
    assert(row("Big")->files == 2 && row("Big")->folders == 3 && row("Big")->bytes == 95000 && row("Big")->directory);
    assert(row("copy.zip")->files == 1 && !row("copy.zip")->folders && !row("copy.zip")->directory && !row("None")->files);
    /* The top folder, a folder in it, two levels down, and one with a single row. */
    as_checked("/"); as_checked("/Games"); as_checked("/Games/Big"); as_checked("/Games/Big/more");
    as_checked("/KUI"); as_checked("/KUI/vmu-test"); as_checked("/KUI/apps");
    /* A folder with nothing in it is measured and has no row. */
    assert(measure("/Games/None") && !sized.count && !sized.items && !sized.unknown && !sized.bytes);
    assert(!strcmp(sized_status.message, "Measured 0 items, 0 B"));

    /* What must stay. */
    assert(measure("/"));
    assert(kept("KUI") == KUI_FILES_KEEP_NEEDED && kept("[Name too long]") == KUI_FILES_KEEP_NAME && kept("top.bin") == KUI_FILES_KEEP_NO);
    assert(row("[Name too long]")->bytes == 31 && kept("Games") == KUI_FILES_KEEP_NO);
    assert(measure("/KUI"));
    assert(kept("runtime.kui") == KUI_FILES_KEEP_NEEDED && kept("apps") == KUI_FILES_KEEP_NEEDED && kept("covers") == KUI_FILES_KEEP_NO);
    assert(kept("vmu-test") == KUI_FILES_KEEP_SAVES && kept("vmu") == KUI_FILES_KEEP_SAVES && kept("backups") == KUI_FILES_KEEP_SAVES);
    assert(measure("/KUI/vmu-test") && sized.count == 2 && kept("p0001") == KUI_FILES_KEEP_SAVES && kept("loose.bin") == KUI_FILES_KEEP_SAVES);
    assert(measure("/KUI/vmu-test/p0001") && kept("card.vmd") == KUI_FILES_KEEP_SAVES);

    /* An item that reaches a level deeper than this walk goes, or a path that
     * is too long (1600 with this one), is not measured. The item after it is measured as if the
     * other were not there. */
    mounted(true);
    folder("/Deep"); nest("/Deep/reaches", 15); nest("/Deep/deeper", 16); folder("/Deep/after"); put("/Deep/after/f.bin", 11, 1);
    folder("/Deep/long");
    int n = snprintf(p, sizeof(p), "0:/Deep/long");
    for(unsigned i = 0; i < 6; ++i) {
        p[n++] = '/'; memset(p + n, 'a' + (int)i, 250); n += 250; p[n] = 0; assert(f_mkdir(p) == FR_OK);
    }
    FIL file;
    p[n++] = '/'; memset(p + n, 'z', 81); n += 81; p[n] = 0;
    assert(f_open(&file, p, FA_WRITE | FA_CREATE_NEW) == FR_OK && f_close(&file) == FR_OK);
    folder("/Deep/last"); put("/Deep/last/g.bin", 12, 2);
    mounted(false);
    as_checked("/Deep");
    assert(measure("/Deep") && sized.items == 3 && sized.count == 3 && sized.unknown == 2 && sized.bytes == 77 + 11 + 12);
    assert(row("reaches")->folders == 15 && row("after")->files == 1 && row("last") && !row("deeper") && !row("long"));
    struct kui_files_preview pv;
    assert(check(job(KUI_FILES_OP_DELETE, "/Deep/deeper", NULL, NULL), &pv) && pv.folders == 16);

    /* A path that K-UI cannot write: the item is measured and stays. */
    mounted(true);
    n = snprintf(p, sizeof(p), "/Path");
    for(unsigned i = 0; i < 3; ++i) { folder(p); p[n++] = '/'; memset(p + n, 'p', 120); n += 120; p[n] = 0; }
    folder(p);
    char deep[1700];
    assert(kui_files_path_valid(p));
    snprintf(deep, sizeof(deep), "%s/abc.bin", p); put(deep, 5, 1);
    snprintf(deep, sizeof(deep), "%s/a longer name.bin", p); put(deep, 6, 1);
    mounted(false);
    assert(measure(p) && sized.items == 2 && kept("abc.bin") == KUI_FILES_KEEP_NO && kept("a longer name.bin") == KUI_FILES_KEEP_NAME);

    /* The 64 largest of 70, and the sum of all. */
    mounted(true);
    folder("/Seventy");
    uint64_t bytes = 0;
    for(unsigned i = 0; i < 70; ++i) {
        snprintf(p, sizeof(p), "/Seventy/item%02u.bin", i); put(p, 10u + (i * 37u) % 70u, i); bytes += 10u + (i * 37u) % 70u;
    }
    mounted(false);
    as_checked("/Seventy");
    assert(sized.count == 64 && sized.items == 70 && sized.bytes == bytes && sized.rows[0].bytes == 79 && sized.rows[63].bytes == 16);

    /* No answer: what is not a folder of the card, Stop, and a card that
     * cannot be read. Nothing stays open (kui_sd_disconnect checks it). */
    static const char *const bad[] = {"Games", "/Games/", "", "/Games/../KUI"};
    unsigned connects = test.connects;
    for(unsigned i = 0; i < 4; ++i) assert(!measure(bad[i]) && !strcmp(sized_status.message, "Invalid item"));
    assert(!kui_files_sizes(NULL, &sized, &sized_status, log_line, cancel, progress));
    assert(!kui_files_sizes("/Games", NULL, &sized_status, log_line, cancel, progress));
    assert(!kui_files_sizes("/Games", &sized, NULL, log_line, cancel, progress));
    test.cancelled = true;
    assert(!measure("/Games") && sized_status.stopped && !strcmp(sized_status.message, "Stopped before starting"));
    test.cancelled = false;
    assert(test.connects == connects);
    assert(!measure("/Gone") && !strcmp(sized_status.message, "This folder is no longer on the card"));
    assert(!measure("/Games/copy.zip") && !strcmp(sized_status.message, "This folder is no longer on the card"));
    test.cancel_after = 1;
    assert(!measure("/Games") && sized_status.stopped && !strcmp(sized_status.message, "Stopped while measuring"));
    test.cancel_after = 0; test.cancelled = false;
    test.fail_opendir = "0:/Games";
    assert(!measure("/Games") && !strcmp(sized_status.message, "Cannot open this folder") && !test.fail_opendir);
    test.fail_opendir = "0:/Games/Big/more/yet";
    assert(!measure("/Games") && !strcmp(sized_status.message, "Cannot read a folder inside") && !test.fail_opendir);
    test.fail_release = true;
    assert(!measure("/Games") && !strcmp(sized_status.message, "Cannot release SD filesystem"));
    test.fail_release = false;
    test.refuse = 4000;
    assert(!measure("/Games") && !strcmp(sized_status.message, "Insufficient memory"));
    test.refuse = 0;
    assert(measure("/Games") && sized.items == 7);

    sizes_reads();
    if(!fat) return; /* exFAT has no 8.3 names. */
    /* FatFs opens the folder of the cards by its alias too. */
    mounted(true);
    assert(f_rename("0:/KUI/vmu-test", "0:/KUI/covers/moved") == FR_OK);
    folder("/KUI/vmu-testing"); put("/KUI/vmu-testing/card.vmd", 40, 4);
    mounted(false);
    alias_card_folder();
    as_checked("/KUI");
    assert(measure("/KUI") && kept("vmu-testing") == KUI_FILES_KEEP_SAVES && kept("covers") == KUI_FILES_KEEP_NO);
    assert(measure("/KUI/vmu-testing") && kept("card.vmd") == KUI_FILES_KEEP_SAVES);
}

/* Everything on the card, one line for each item: its path, attributes, date,
 * size, and the check value of what is in it. */
struct inventory { char *text; size_t used, cap; };
static void inventory_add(struct inventory *v, const char *line) {
    size_t n = strlen(line);
    if(v->used + n + 1u > v->cap) { v->cap = (v->used + n + 1u) * 2u; v->text = realloc(v->text, v->cap); assert(v->text); }
    memcpy(v->text + v->used, line, n + 1u); v->used += n;
}
static void inventory_walk(struct inventory *v, char at[600]) {
    DIR dir; FILINFO info; char line[800];
    size_t base = strlen(at);
    assert(f_opendir(&dir, at) == FR_OK);
    while(f_readdir(&dir, &info) == FR_OK && info.fname[0]) {
        if(!strcmp(info.fname, ".") || !strcmp(info.fname, "..")) continue;
        assert(snprintf(at + base, 600u - base, "/%s", info.fname) < (int)(600u - base));
        uint32_t crc = 0;
        if(!(info.fattrib & AM_DIR)) {
            FIL file; UINT got; static uint8_t bytes[8192];
            assert(f_open(&file, at, FA_READ) == FR_OK);
            do { assert(f_read(&file, bytes, sizeof(bytes), &got) == FR_OK); crc = kui_crc32(crc, bytes, got); } while(got);
            assert(f_close(&file) == FR_OK);
        }
        snprintf(line, sizeof(line), "%s\t%02x %04x %04x %llu %08x\n", at + 2, info.fattrib, info.fdate, info.ftime,
                 (unsigned long long)info.fsize, crc);
        inventory_add(v, line);
        if(info.fattrib & AM_DIR) inventory_walk(v, at);
        at[base] = 0;
    }
    assert(f_closedir(&dir) == FR_OK);
}
static struct inventory inventory(void) {
    struct inventory v = {0}; char at[600] = "0:";
    mounted(true); inventory_add(&v, ""); inventory_walk(&v, at); mounted(false);
    return v;
}
/* line (n characters) is path itself or something inside it. */
static bool below(const char *line, size_t n, const char *path) {
    size_t m = strlen(path);
    return n >= m && !memcmp(line, path, m) && (n == m || line[m] == '/');
}
/* The card holds exactly what it held, less these paths and what is in them. */
static void left(struct inventory *before, const char *in, const char *const *gone, unsigned count) {
    struct inventory now = inventory();
    const char *b = before->text, *a = now.text;
    unsigned removed = 0;
    while(*b) {
        const char *end = strchr(b, '\n') + 1;
        bool taken = false;
        for(unsigned i = 0; i < count; ++i) {
            char path[KUI_FILES_PATH_CAP * 2u];
            snprintf(path, sizeof(path), "%s/%s", in, gone[i]);
            if(below(b, (size_t)(strchr(b, '\t') - b), path)) { taken = true; if(strchr(b, '\t') == b + strlen(path)) ++removed; }
        }
        if(taken) { b = end; continue; }
        size_t n = (size_t)(end - b);
        if(strncmp(a, b, n)) fprintf(stderr, "expected %.*sfound    %.*s\n", (int)n, b, (int)strcspn(a, "\n"), a);
        assert(!strncmp(a, b, n));
        a += n; b = end;
    }
    assert(!*a && removed == count);
    free(before->text); before->text = now.text;
}

/* alpha 3750 bytes in 3 files and 2 folders, beta 2100 in 2 files,
 * gamma.bin 1500, delta 900 in 1 file, stay.bin 40, void empty. */
static void seed_box(const char *in) {
    static const struct { const char *name; unsigned bytes; } items[] = {{"alpha", 0}, {"alpha/one.bin", 3000}, {"alpha/two.bin", 50},
        {"alpha/sub", 0}, {"alpha/sub/three.bin", 700}, {"alpha/empty", 0}, {"beta", 0}, {"beta/b1.bin", 2000}, {"beta/b2.bin", 100},
        {"stay.bin", 40}, {"gamma.bin", 1500}, {"delta", 0}, {"delta/d1.bin", 900}, {"void", 0}};
    folder(in);
    for(unsigned i = 0; i < sizeof(items) / sizeof(items[0]); ++i) {
        char p[KUI_FILES_PATH_CAP];
        snprintf(p, sizeof(p), "%s/%s", in, items[i].name);
        if(items[i].bytes) { put(p, items[i].bytes, i); stamp(p); } else folder(p);
    }
}
static struct { char in[64]; struct inventory card; uint32_t marks[2], gone[2]; struct kui_app_status st; unsigned seen; } box;
static void box_new(const char *in) {
    snprintf(box.in, sizeof(box.in), "%s", in);
    mounted(true); seed_box(in); mounted(false);
    assert(measure(in) && sized.items == 6);
    memset(box.marks, 0, sizeof(box.marks));
}
static unsigned at(const char *name) { assert(row(name)); return (unsigned)(row(name) - sized.rows); }
static void mark(const char *name) { box.marks[at(name) / 32u] |= UINT32_C(1) << (at(name) % 32u); }
static bool gone(const char *name) { return box.gone[at(name) / 32u] >> (at(name) % 32u) & 1u; }
/* One bar for the whole list: every unlink is one step of one total. */
static void deleting(const struct kui_app_status *status) {
    progress(status);
    if(strncmp(status->message, "Deleting: ", 10)) { assert(status->done == box.seen); return; }
    assert(status->done == ++box.seen && status->done <= status->total);
}
static bool delete_marked(void) {
    test.progress = 0; box.seen = 0;
    memset(box.gone, 0xa5, sizeof(box.gone));
    bool ok = kui_files_sizes_delete(&sized, box.marks, box.gone, &box.st, log_line, cancel, deleting);
    assert(ok == box.st.passed && box.st.complete && box.st.message[0] && !kui_media_read_cache_active());
    assert(ok ? !box.st.errors && !box.st.stopped : box.st.stopped != !!box.st.errors);
    assert(!((box.gone[0] & ~box.marks[0]) | (box.gone[1] & ~box.marks[1])));
    return ok;
}
#define LEFT(...) do { static const char *const l_[] = {__VA_ARGS__}; left(&box.card, box.in, l_, sizeof(l_) / sizeof(l_[0])); } while(0)
static void nothing_left_out(void) { left(&box.card, "", NULL, 0); }
static void retake(void) { free(box.card.text); box.card = inventory(); }
static void says(const char *message, const char *first, const char *second) {
    if(strcmp(box.st.message, message)) fprintf(stderr, "says: %s\n", box.st.message);
    assert(!strcmp(box.st.message, message) && box.st.line_count == (first ? second ? 2u : 1u : 0u));
    if(first && strcmp(box.st.lines[0], first)) fprintf(stderr, "says: %s\n", box.st.lines[0]);
    assert((!first || !strcmp(box.st.lines[0], first)) && (!second || !strcmp(box.st.lines[1], second)));
}
/* alpha, beta and gamma.bin are marked. What happens between measuring and
 * deleting to one of them keeps that one whole; the other two go. */
static void changed(const char *in, const char *name, void (*change)(const char *in)) {
    box_new(in); mark("alpha"); mark("beta"); mark("gamma.bin");
    if(change) { mounted(true); change(in); mounted(false); }
    retake();
    assert(!delete_marked() && !gone(name) && gone("alpha") + gone("beta") + gone("gamma.bin") == 2);
    static const char *const all[] = {"alpha", "beta", "gamma.bin"};
    const char *two[2]; unsigned n = 0;
    for(unsigned i = 0; i < 3; ++i) if(strcmp(all[i], name)) two[n++] = all[i];
    left(&box.card, in, two, 2);
    assert(!strncmp(box.st.message, "Deleted 2 items, ", 17) && box.st.errors == 1 && box.st.line_count == 1);
    assert(!strcmp(box.st.lines[0], "1 changed or protected item kept; measure again."));
}
static char *inside(const char *in, const char *name) {
    static char p[2][KUI_FILES_PATH_CAP + 2u]; static unsigned turn;
    turn ^= 1u; snprintf(p[turn], sizeof(p[turn]), "0:%s/%s", in, name);
    return p[turn];
}
static void add_file(const char *in) { put(inside(in, "beta/late.bin") + 2, 1, 1); }
static void add_folder(const char *in) { folder(inside(in, "alpha/sub/new") + 2); }
static void resize(const char *in) { put(inside(in, "beta/b1.bin") + 2, 2001, 7); stamp(inside(in, "beta/b1.bin") + 2); }
static void rename_child(const char *in) { assert(f_rename(inside(in, "alpha/sub/three.bin"), inside(in, "alpha/sub/thred.bin")) == FR_OK); }
static void remove_child(const char *in) { assert(f_unlink(inside(in, "beta/b2.bin")) == FR_OK); }
static void remove_item(const char *in) { assert(f_unlink(inside(in, "gamma.bin")) == FR_OK); }
static void other_date(const char *in) {
    remove_item(in); put(inside(in, "gamma.bin") + 2, 1500, 10);
    FILINFO info; memset(&info, 0, sizeof(info)); info.fdate = (uint16_t)(stamp_date + 1u); info.ftime = stamp_time;
    assert(f_utime(inside(in, "gamma.bin"), &info) == FR_OK);
}
static void file_to_folder(const char *in) { remove_item(in); folder(inside(in, "gamma.bin") + 2); put(inside(in, "gamma.bin/x.bin") + 2, 1500, 10); }
static void rename_item(const char *in) { assert(f_rename(inside(in, "beta"), inside(in, "Beta 2")) == FR_OK); }
static void too_long_since(void) {
    /* A new entry that the walk passes over (its path has 1600 characters)
     * changes neither the check value nor the counts, but the item is not
     * as measured, and the delete could not finish it. */
    char p[1640];
    mounted(true);
    folder("/Long"); folder("/Long/item"); put("/Long/item/first.bin", 9, 1);
    int n = snprintf(p, sizeof(p), "0:/Long/item");
    for(unsigned i = 0; i < 6; ++i) {
        p[n++] = '/'; memset(p + n, 'a' + (int)i, 250); n += 250; p[n] = 0; assert(f_mkdir(p) == FR_OK);
    }
    mounted(false);
    assert(measure("/Long") && sized.items == 1 && !sized.unknown);
    memset(box.marks, 0, sizeof(box.marks)); mark("item");
    FIL file;
    p[n++] = '/'; memset(p + n, 'z', 81); n += 81; p[n] = 0;
    mounted(true); assert(f_open(&file, p, FA_WRITE | FA_CREATE_NEW) == FR_OK && f_close(&file) == FR_OK); mounted(false);
    assert(!delete_marked() && !box.gone[0]);
    says("Nothing was deleted.", "1 changed or protected item kept; measure again.", NULL);
    mounted(true);
    assert(present("/Long/item/first.bin") && entries("/Long/item") == 2 && f_stat(p, &(FILINFO){0}) == FR_OK);
    /* Taken away again: the other cases list every path of the card. */
    for(unsigned i = 0; i < 7; ++i) { assert(f_unlink(p) == FR_OK); *strrchr(p, '/') = 0; }
    mounted(false);
}
/* The card is as measured; a number in the table is not. */
static void not_the_card(void) {
    static const char *const names[] = {"alpha", "beta", "gamma.bin"};
    char in[64];
    for(unsigned i = 0; i < 9; ++i) {
        const char *name = i == 7 ? "void" : names[i < 6 ? 0 : 2];
        snprintf(in, sizeof(in), "/Table%u", i);
        box_new(in); mark(name); mark("delta"); retake();
        struct kui_files_sized *e = &sized.rows[at(name)];
        if(i == 0) ++e->source_crc; else if(i == 1) ++e->tree_crc; else if(i == 2) --e->files; else if(i == 3) ++e->folders;
        else if(i == 4) ++e->bytes; else if(i == 5) e->directory = false; else if(i == 6) ++e->source_crc;
        else if(i == 7) e->directory = false; /* An empty folder would go like a file. */
        else e->directory = true;
        assert(!delete_marked() && !gone(name) && gone("delta"));
        LEFT("delta");
        says("Deleted 1 item, 900 B", "1 changed or protected item kept; measure again.", NULL);
    }
}
static void must_stay(void) {
    static const enum kui_files_keep flags[] = {KUI_FILES_KEEP_NEEDED, KUI_FILES_KEEP_SAVES, KUI_FILES_KEEP_NAME};
    /* A row that was flagged stays, whatever it is. */
    box_new("/Flags"); mark("alpha"); mark("beta"); mark("gamma.bin"); mark("delta"); retake();
    sized.rows[at("alpha")].keep = (uint8_t)flags[0]; sized.rows[at("beta")].keep = (uint8_t)flags[1];
    sized.rows[at("gamma.bin")].keep = (uint8_t)flags[2];
    assert(!delete_marked() && gone("delta") && !gone("alpha"));
    LEFT("delta");
    says("Deleted 1 item, 900 B", "3 changed or protected items kept; measure again.", NULL);
    /* Names that lead elsewhere are no names. */
    static const char *const names[] = {"..", "sub/three.bin", "", ".", "alpha/"};
    for(unsigned i = 0; i < 5; ++i) {
        assert(measure("/Flags/alpha"));
        memset(box.marks, 0, sizeof(box.marks)); mark("one.bin");
        strcpy(sized.rows[at("one.bin")].name, names[i]); box.gone[0] = 0;
        assert(!kui_files_sizes_delete(&sized, box.marks, box.gone, &box.st, log_line, cancel, progress) && !box.gone[0]);
        nothing_left_out();
        says("Nothing was deleted.", "1 changed or protected item kept; measure again.", NULL);
    }
    /* What K-UI needs and what holds saves, with the flags of the measuring
     * and with the flags taken off. */
    mounted(true);
    folder("/KUI"); put("/KUI/runtime.kui", 100, 7); folder("/KUI/apps"); folder("/KUI/apps/games");
    put("/KUI/apps/games/retail-boot.kui", 100, 8); put("/KUI/apps/games/probe.kui", 10, 9);
    folder("/KUI/vmu-test"); folder("/KUI/vmu-test/p0001"); put("/KUI/vmu-test/p0001/card.vmd", 5000, 1);
    folder("/KUI/vmu"); put("/KUI/vmu/a.bin", 10, 2); folder("/KUI/backups"); put("/KUI/backups/one.vmu", 20, 3);
    folder("/KUI/covers"); put("/KUI/covers/x.kcv", 512, 10);
    mounted(false);
    retake();
    static const char *const held[][5] = {{"/KUI", "runtime.kui", "apps", "vmu-test", "vmu"}, {"/KUI", "backups"}, {"/KUI/apps", "games"},
        {"/KUI/apps/games", "retail-boot.kui"}, {"/KUI/vmu-test", "p0001"}, {"/KUI/vmu-test/p0001", "card.vmd"}, {"/KUI/backups", "one.vmu"},
        {"/kui/VMU-Test", "p0001"}};
    for(unsigned bare = 0; bare < 2; ++bare)
        for(unsigned i = 0; i < sizeof(held) / sizeof(held[0]); ++i) {
            assert(measure(held[i][0]));
            memset(box.marks, 0, sizeof(box.marks));
            unsigned n = 0;
            for(unsigned k = 1; k < 5 && held[i][k]; ++k, ++n) {
                mark(held[i][k]); assert(kept(held[i][k]) != KUI_FILES_KEEP_NO);
                if(bare) sized.rows[at(held[i][k])].keep = KUI_FILES_KEEP_NO;
            }
            assert(!delete_marked() && !box.gone[0]);
            nothing_left_out();
            says("Nothing was deleted.", n == 1 ? "1 changed or protected item kept; measure again." :
                 "4 changed or protected items kept; measure again.", NULL);
        }
    /* The rest of K-UI's folder is the owner's. */
    assert(measure("/KUI")); memset(box.marks, 0, sizeof(box.marks)); mark("covers"); mark("runtime.kui"); strcpy(box.in, "/KUI");
    assert(!delete_marked() && gone("covers"));
    LEFT("covers");
    /* The top folder of the card: refused before the card is opened. */
    assert(measure("/")); memset(box.marks, 0, sizeof(box.marks)); mark("Flags");
    unsigned connects = test.connects;
    assert(!delete_marked() && !box.gone[0] && test.connects == connects);
    says("Top of the card: open a folder to mark items.", NULL, NULL);
    nothing_left_out();
}
static void bad_tables(void) {
    static struct kui_files_sizes whole;
    box_new("/Bad"); mark("alpha"); retake();
    whole = sized;
    unsigned connects = test.connects;
    /* Bits past the last row mean nothing. */
    memset(box.marks, 0, sizeof(box.marks)); box.marks[0] = 1u << 6; box.marks[1] = UINT32_C(1) << 31;
    assert(!delete_marked()); says("Nothing is marked", NULL, NULL);
    memset(box.marks, 0, sizeof(box.marks));
    assert(!delete_marked()); says("Nothing is marked", NULL, NULL);
    mark("alpha");
    for(unsigned i = 0; i < 5; ++i) {
        sized = whole;
        if(i == 0) sized.count = 65;
        else if(i == 1) memset(sized.path, 'a', sizeof(sized.path)), sized.path[0] = '/';
        else strcpy(sized.path, i == 2 ? "" : i == 3 ? "Bad" : "/Bad/../Bad");
        assert(!delete_marked()); says("Invalid operation", NULL, NULL);
        assert(!box.gone[0] && !box.gone[1]);
    }
    sized = whole;
    assert(!kui_files_sizes_delete(NULL, box.marks, box.gone, &box.st, log_line, cancel, progress)); says("Invalid operation", NULL, NULL);
    assert(!kui_files_sizes_delete(&sized, NULL, box.gone, &box.st, log_line, cancel, progress)); says("Invalid operation", NULL, NULL);
    assert(!kui_files_sizes_delete(&sized, box.marks, NULL, &box.st, log_line, cancel, progress)); says("Invalid operation", NULL, NULL);
    assert(!kui_files_sizes_delete(&sized, box.marks, box.gone, NULL, log_line, cancel, progress));
    assert(test.connects == connects);
    /* A name that never ends stays; the other marked row goes. */
    memset(sized.rows[at("gamma.bin")].name, 'g', sizeof(sized.rows[0].name));
    box.marks[0] |= 1u << 2;
    assert(!strncmp(sized.rows[2].name, "gggg", 4) && !delete_marked());
    says("Deleted 1 item, 3.7 KB", "1 changed or protected item kept; measure again.", NULL);
    LEFT("alpha");
    /* Bits past the last row beside a real one. */
    assert(measure("/Bad")); memset(box.marks, 0, sizeof(box.marks)); mark("beta"); box.marks[1] = UINT32_MAX; box.marks[0] |= 1u << 31;
    assert(delete_marked()); says("Deleted 1 item, 2.1 KB", NULL, NULL);
    assert(box.gone[0] == 1u << at("beta") && !box.gone[1]);
    LEFT("beta");
}
static void other_card(void) {
    box_new("/Volume"); mark("alpha"); mark("beta"); retake();
    test.other_volume = true;
    assert(!delete_marked() && !box.gone[0]); says("The item or card changed. Review it again.", NULL, NULL);
    test.other_volume = false;
    nothing_left_out();
    ++sized.volume_crc;
    assert(!delete_marked() && !box.gone[0]); says("The item or card changed. Review it again.", NULL, NULL);
    --sized.volume_crc;
    /* The card's first sector cannot be read, at each time it is asked for. */
    bool volume = false;
    for(unsigned i = 1; !volume; ++i) {
        assert(i < 10);
        test.boots = 0; test.fail_boot = i;
        assert(!delete_marked() && !box.gone[0] && !box.st.line_count);
        volume = !strcmp(box.st.message, "Cannot identify the volume");
        assert(volume || !strcmp(box.st.message, "Cannot mount SD card"));
        test.fail_boot = 0;
        nothing_left_out();
    }
    test.refuse = 4000;
    assert(!delete_marked() && !box.gone[0]); says("Insufficient memory", NULL, NULL);
    test.refuse = 0;
    nothing_left_out();
    /* Without memory for kept sectors it works as before. */
    test.refuse = 60000;
    assert(delete_marked());
    test.refuse = 0;
    LEFT("alpha", "beta");
}
/* Stop at every place where it is asked for, in a folder of its own. */
static void stops(void) {
    static const char *const names[] = {"alpha", "beta", "gamma.bin"};
    static const unsigned items[] = {6, 3, 1};
    unsigned parted = 0, whole_then_stopped = 0, before_any = 0;
    for(unsigned n = 1;; ++n) {
        char in[64], message[96], note_[96];
        assert(n < 100);
        snprintf(in, sizeof(in), "/Stop%02u", n);
        box_new(in); for(unsigned i = 0; i < 3; ++i) mark(names[i]);
        unsigned connects = test.connects;
        polls = 0; test.cancel_poll = n;
        bool ok = delete_marked();
        test.cancel_poll = 0;
        bool stopped = test.cancelled;
        test.cancelled = false;
        if(!stopped) { assert(ok && box.st.done == 10); break; }
        assert(!ok && box.st.stopped);
        if(n == 1) { assert(test.connects == connects); says("Stopped before starting", NULL, NULL); }
        /* What is left of each: a row before the last touched one is gone, one after it is whole. */
        unsigned deleted = 0, partial = 3, unlinked = 0;
        mounted(true);
        for(unsigned i = 0; i < 3; ++i) {
            struct inventory v = {0}; char p[600]; unsigned there = 0;
            snprintf(p, sizeof(p), "0:%s/%s", in, names[i]);
            if(present(p + 2)) {
                there = 1; inventory_add(&v, "");
                if(i < 2) inventory_walk(&v, p);
                for(const char *c = v.text; *c; ++c) there += *c == '\n';
                free(v.text);
            }
            unlinked += items[i] - there;
            assert(gone(names[i]) == (there != items[i]));
            if(!there) { assert(deleted == i); ++deleted; } else if(there != items[i]) { assert(deleted == i && partial == 3); partial = i; }
        }
        assert(entries(in) == 6 - deleted && present(inside(in, "stay.bin") + 2) && present(inside(in, "delta/d1.bin") + 2));
        mounted(false);
        assert(unlinked == box.seen);
        if(n > 2) {
            snprintf(message, sizeof(message), "Delete stopped. %u of 3 items deleted.", deleted);
            snprintf(note_, sizeof(note_), "%s is partly deleted.", partial < 3 ? names[partial] : "");
            says(message, partial < 3 ? note_ : NULL, NULL);
        } else says("Stopped before starting", NULL, NULL);
        parted += partial < 3; before_any += !unlinked; whole_then_stopped += deleted && partial == 3;
    }
    printf("Card space stops: %u before any unlink, %u inside a folder, %u between two items\n", before_any, parted, whole_then_stopped);
    assert(parted >= 7 && before_any > 10 && whole_then_stopped > 4);
    /* A file that follows a file: Stop comes while the first one goes. */
    box_new("/Stop files"); mark("gamma.bin"); mark("stay.bin"); retake();
    test.cancel_after = 1;
    assert(!delete_marked() && box.st.stopped && gone("gamma.bin") && !gone("stay.bin"));
    test.cancel_after = 0; test.cancelled = false;
    says("Delete stopped. 1 of 2 items deleted.", NULL, NULL);
    LEFT("gamma.bin");
}
static void faults(void) {
    static const struct { const char *unlink, *stat, *open; unsigned skip; const char *message, *first, *second, *gone[3]; } at_[] = {
        /* The delete itself, in the second row, in the middle of it, and in the third. */
        {"beta/b1.bin", NULL, NULL, 0, "1 of 3 items deleted. Failed at beta", "Cannot delete file (FatFs 1)", NULL, {"alpha"}},
        {"beta/b2.bin", NULL, NULL, 0, "1 of 3 items deleted. Failed at beta", "Cannot delete file (FatFs 1)", "beta is partly deleted.", {"alpha", "beta/b1.bin"}},
        {"beta", NULL, NULL, 0, "1 of 3 items deleted. Failed at beta", "Cannot delete folder (FatFs 1)", "beta is partly deleted.", {"alpha", "beta/b1.bin", "beta/b2.bin"}},
        {"alpha/sub", NULL, NULL, 0, "0 of 3 items deleted. Failed at alpha", "Cannot delete folder (FatFs 1)", "alpha is partly deleted.",
            {"alpha/one.bin", "alpha/two.bin", "alpha/sub/three.bin"}},
        {"gamma.bin", NULL, NULL, 0, "2 of 3 items deleted. Failed at gamma.bin", "Cannot delete this file (FatFs 1)", NULL, {"alpha", "beta"}},
        /* The reading before it: nothing of that row is touched. */
        {NULL, "alpha", NULL, 0, "0 of 3 items deleted. Failed at alpha", "Cannot read this item (FatFs 1)", NULL, {0}},
        {NULL, "beta", NULL, 0, "1 of 3 items deleted. Failed at beta", "Cannot read this item (FatFs 1)", NULL, {"alpha"}},
        {NULL, "gamma.bin", NULL, 0, "2 of 3 items deleted. Failed at gamma.bin", "Cannot read this item (FatFs 1)", NULL, {"alpha", "beta"}},
        {NULL, NULL, "beta", 0, "1 of 3 items deleted. Failed at beta", "Cannot open this folder (FatFs 1)", NULL, {"alpha"}},
        {NULL, NULL, "alpha/sub", 0, "0 of 3 items deleted. Failed at alpha", "Cannot read a folder inside (FatFs 1)", NULL, {0}},
        /* The folder opened for the check and does not open for the delete. */
        {NULL, NULL, "beta", 1, "1 of 3 items deleted. Failed at beta", "Cannot open this folder (FatFs 1)", NULL, {"alpha"}},
        {NULL, NULL, "alpha/sub", 1, "0 of 3 items deleted. Failed at alpha", "Cannot read folder (FatFs 1)", "alpha is partly deleted.", {"alpha/one.bin", "alpha/two.bin"}}};
    static const char *const names[] = {"alpha", "beta", "gamma.bin"};
    for(unsigned i = 0; i < sizeof(at_) / sizeof(at_[0]); ++i) {
        char in[64], p[128];
        snprintf(in, sizeof(in), "/Fault%02u", i);
        box_new(in); for(unsigned k = 0; k < 3; ++k) mark(names[k]);
        retake();
        const char *name = at_[i].unlink ? at_[i].unlink : at_[i].stat ? at_[i].stat : at_[i].open;
        snprintf(p, sizeof(p), "0:%s/%s", in, name);
        *(at_[i].unlink ? &test.fail_unlink : at_[i].stat ? &test.fail_stat : &test.fail_opendir) = p;
        test.skip_opendir = at_[i].skip;
        assert(!delete_marked() && !test.fail_unlink && !test.fail_stat && !test.fail_opendir);
        says(at_[i].message, at_[i].first, at_[i].second);
        unsigned n = 0; while(n < 3 && at_[i].gone[n]) ++n;
        left(&box.card, in, at_[i].gone, n);
        /* Out of the list: what is gone, and what is no longer as measured. */
        for(unsigned k = 0; k < 3; ++k) {
            bool touched = false;
            for(unsigned g = 0; g < n; ++g) touched |= below(at_[i].gone[g], strlen(at_[i].gone[g]), names[k]);
            assert(gone(names[k]) == touched);
        }
    }
    /* The card is not given back as it should be: that is the result. */
    box_new("/Handback"); mark("alpha"); mark("gamma.bin"); retake();
    test.fail_release = true;
    assert(!delete_marked() && box.st.errors == 1 && gone("alpha") && gone("gamma.bin"));
    test.fail_release = false;
    says("Cannot release SD filesystem", "2 of 2 items deleted before release.", NULL);
    LEFT("alpha", "gamma.bin");
}
static void case_sizes_delete(void) {
    static struct kui_files_sizes rest;
    mounted(true);
    bool fat = fs.fs_type != FS_EXFAT;
    folder("/Other"); put("/Other/alpha", 5, 1); put("/gamma.bin", 6, 1);
    mounted(false);
    /* Two folders and a file go; every other path and byte stays. */
    box_new("/Box"); mark("alpha"); mark("beta"); mark("gamma.bin"); retake();
    assert(delete_marked() && box.st.done == 10 && box.st.total == 10 && box.seen == 10);
    assert(box.gone[0] == box.marks[0] && !box.gone[1]);
    says("Deleted 3 items, 7.2 KB", NULL, NULL);
    LEFT("alpha", "beta", "gamma.bin");
    /* The table without those rows is what a new measuring gives. */
    kui_files_sizes_drop(&sized, box.gone);
    rest = sized;
    assert(measure("/Box") && sized.count == 3 && rest.count == 3 && rest.items == sized.items && rest.bytes == sized.bytes);
    assert(!memcmp(rest.rows, sized.rows, 3 * sizeof(rest.rows[0])));
    /* The marks were of the old table: those rows are not on the card. */
    sized = rest; strcpy(sized.rows[0].name, "alpha"); memset(box.marks, 0, sizeof(box.marks)); mark("alpha");
    assert(!delete_marked() && !box.gone[0]);
    says("Nothing was deleted.", "1 changed or protected item kept; measure again.", NULL);
    nothing_left_out();
    /* Read-only items, as File Manager's delete takes them. */
    box_new("/Locked"); mark("gamma.bin"); mark("alpha");
    mounted(true);
    static const char *const locked[] = {"gamma.bin", "alpha", "alpha/sub", "alpha/sub/three.bin"};
    for(unsigned i = 0; i < 4; ++i) assert(f_chmod(inside("/Locked", locked[i]), AM_RDO, AM_RDO) == FR_OK);
    mounted(false);
    retake();
    assert(!delete_marked()); says("Nothing was deleted.", "2 changed or protected items kept; measure again.", NULL);
    nothing_left_out();
    assert(measure("/Locked") && delete_marked()); says("Deleted 2 items, 5.1 KB", NULL, NULL);
    LEFT("alpha", "gamma.bin");

    changed("/Add file", "beta", add_file); changed("/Add folder", "alpha", add_folder); changed("/Resize", "beta", resize);
    changed("/Rename child", "alpha", rename_child); changed("/Remove child", "beta", remove_child);
    changed("/Remove item", "gamma.bin", remove_item); changed("/Other date", "gamma.bin", other_date);
    changed("/File to folder", "gamma.bin", file_to_folder); changed("/Rename item", "beta", rename_item);
    too_long_since();
    not_the_card();
    must_stay();
    bad_tables();
    other_card();
    stops();
    faults();
    if(fat) {
        /* The folder of the cards by its alias, with the flags taken off. */
        mounted(true);
        assert(f_rename("0:/KUI/vmu-test", "0:/Other/moved") == FR_OK);
        folder("/KUI/vmu-testing"); put("/KUI/vmu-testing/card.vmd", 40, 4);
        mounted(false);
        alias_card_folder();
        retake();
        for(unsigned i = 0; i < 2; ++i) {
            const char *name = i ? "card.vmd" : "vmu-testing";
            assert(measure(i ? "/KUI/vmu-testing" : "/KUI") && kept(name) == KUI_FILES_KEEP_SAVES);
            sized.rows[at(name)].keep = KUI_FILES_KEEP_NO; memset(box.marks, 0, sizeof(box.marks)); mark(name);
            assert(!delete_marked() && !box.gone[0]);
            says("Nothing was deleted.", "1 changed or protected item kept; measure again.", NULL);
            nothing_left_out();
        }
    }
    free(box.card.text);
}

int main(int argc, char **argv) {
    if(argc != 3) { fprintf(stderr, "usage: files-image IMAGE CASE\n"); return 2; }
    test.image = fopen(argv[1], "r+b");
    assert(test.image);
    struct stat st;
    assert(!fstat(fileno(test.image), &st));
    test.blocks = (uint64_t)st.st_size / 512u;
    test.fault = argv[2];
    const char *name = argv[2];
    if(!strcmp(name, "list")) { mounted(true); seed_list(); mounted(false); case_list(); }
    else if(!strcmp(name, "scroll")) case_scroll();
    else if(!strcmp(name, "copy")) case_copy();
    else if(!strcmp(name, "cancel")) case_cancel();
    else if(!strcmp(name, "write-fail")) case_write_fail();
    else if(!strcmp(name, "verify-fail")) case_verify_fail();
    else if(!strcmp(name, "full")) case_full();
    else if(!strcmp(name, "move")) case_move();
    else if(!strcmp(name, "stale")) case_stale();
    else if(!strcmp(name, "delete")) case_delete();
    else if(!strcmp(name, "rename")) case_rename();
    else if(!strcmp(name, "mkdir")) case_mkdir();
    else if(!strcmp(name, "picture")) case_picture();
    else if(!strcmp(name, "saves")) case_saves();
    else if(!strcmp(name, "count")) case_count();
    else if(!strcmp(name, "space")) case_space();
    else if(!strcmp(name, "sizes")) case_sizes();
    else if(!strcmp(name, "sizes_delete")) case_sizes_delete();
    else { fprintf(stderr, "unknown case %s\n", name); return 2; }
    assert(!test.connected && !fclose(test.image));
    printf("PASS File Manager image %s\n", name);
    return 0;
}
