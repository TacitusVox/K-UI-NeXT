/* SPDX-License-Identifier: GPL-3.0-only */
#define _DEFAULT_SOURCE
#include "kui/compact_cover.h"
#include "kui/games_covers.h"
#include "kui/games_media_storage.h"
#include "kui/games_storage.h"
#include "kui/game_launch_settings.h"
#include "kui/media.h"
#include "kui/storage.h"
#if KUI_SCI2_NETWORK_GUI
#include "games_scan_storage.h"
#include "kui/cd_audio.h"
#include "kui/games_library.h"
#include "kui/music.h"
#include "platform.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "storage_session.h"
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Real FatFs on a card image built by tests/test_games_covers_images.py. */
static struct {
    FILE *image;
    uint64_t blocks;
    const char *fault;
    unsigned writes, connects, disconnects, files, dirs, progress, cancel_after, imports;
    unsigned block_reads,record_opens,opened;
    bool active, connected, stale_mount, cancelled,art_open_fail,art_close_fail,art_cancel_open;
    FIL *art_file;
    FIL *view_file, *replacing_cover, *backing_up_cover;
    const char *cover_fault;
    unsigned cover_syncs,damaged;
    FIL *compact_file;
    bool compact_open_fail,compact_read_fail;
    const char *view_fault;
    bool view_read,fail_user,retry_only,unreadable;
    const char *fail_save;
    size_t fail_bytes;
} test;
static FATFS fs;
static uint16_t pixels[KUI_GAMES_ROWS][KUI_COVER_PIXELS];

#if KUI_SCI2_STORAGE_GUI
void kui_log(const char *format, ...) {
    va_list args; va_start(args, format); vprintf(format, args); va_end(args); puts("");
}
#endif
static void log_line(const char *format, ...) {
    if(strstr(format,"compressed image requires offline import")) ++test.imports;
    if(strstr(format,"cover is damaged or missing")) ++test.damaged;
    va_list args; va_start(args, format); vprintf(format, args); va_end(args); puts("");
}
static uint64_t blocks(void *ctx) { (void)ctx; return test.blocks; }
static int read_image(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    (void)ctx;
    if(test.active) ++test.block_reads;
    return fseeko(test.image, (off_t)block * 512, SEEK_SET) || fread(data, 512, count, test.image) != count ? -1 : 0;
}
static int write_image(void *ctx, uint32_t block, size_t count, const uint8_t *data) {
    (void)ctx; ++test.writes;
    return fseeko(test.image, (off_t)block * 512, SEEK_SET) || fwrite(data, 512, count, test.image) != count ? -1 : 0;
}
static int sync_image(void *ctx) { (void)ctx; return fflush(test.image) || fsync(fileno(test.image)) ? -1 : 0; }
static const struct kui_media_ops media = {NULL, blocks, read_image, write_image, sync_image};
#if KUI_SCI2_NETWORK_GUI
static bool guarded;
static unsigned local_opens;
static bool halted;
unsigned kui_storage_active(void) {return KUI_STORAGE_SCI;}
unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
void kui_sd_set_params(unsigned transport,bool crc) {assert(transport==KUI_STORAGE_AUTO && crc);}
bool kui_disc_read_pending(void *ctx) {(void)ctx;return false;}
bool kui_disc_reset_required(void) {return false;}
bool kui_cd_audio_owns_drive(void) {return false;}
void kui_music_status_copy(struct kui_music_status *out) {out->playing=false;}
void kui_music_pause(void) {abort();}
void kui_music_resume(void) {abort();}
bool kui_cancelled(void) {return test.cancelled;}
bool kui_sci2_storage_blocked(void) {return guarded || halted;}
const char *kui_sci2_failure(void) {return "";}
/* Local cover imports never invoke internet-only read recovery. */
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {abort();}
void kui_sci2_reset_failure(void) {assert(!guarded);}
bool kui_sci2_ftp_open(void) {
    assert(!guarded && test.connected && !test.files && !test.dirs);
    guarded=true;
    return true;
}
bool kui_sci2_local_open(bool writable,enum kui_sci2_volume_mode mode) {
    assert(writable && mode==KUI_VOLUME_MEDIA);
    ++local_opens;
    if(!strcmp(test.fault,"local-refused")) {
        kui_sd_disconnect();
        return false;
    }
    return kui_sci2_ftp_open();
}
bool kui_sci2_local_finish(void) {abort();}
bool kui_sci2_capture_close(void) {
    assert(guarded && !test.files && !test.dirs);
    assert(f_mount(NULL,"0:",0)==FR_OK);
    guarded=false;
    kui_sd_disconnect();
    halted=!strcmp(test.fault,"local-release");
    return !halted;
}
#else
unsigned kui_storage_active(void) { return KUI_STORAGE_SCIF; }
#endif
bool kui_sd_connect(void) {
    assert(!test.connected); ++test.connects;
    test.connected = true; kui_media_set(&media); return true;
}
void kui_sd_disconnect(void) {
#if KUI_SCI2_NETWORK_GUI
    assert(!guarded);
#endif
    /* sd.c ignores disconnects after a foreign unmount. Allow that one
     * stale owner to close its session, retaining strict pairing elsewhere. */
    if(!test.connected && test.stale_mount) {test.stale_mount=false;return;}
    assert(test.connected); assert(!test.files && !test.dirs);
    test.connected = false; ++test.disconnects; kui_media_set(NULL);
}
static bool cancel(void) { return test.cancelled; }
static void progress(const struct kui_app_status *status) {
    assert(status->message[0]);
    if(++test.progress == test.cancel_after) test.cancelled = true;
}

/* No memory for a block of exactly this size. */
void *__real_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes) {
    return bytes && bytes==test.fail_bytes ? NULL : __real_malloc(bytes);
}
FRESULT __real_f_open(FIL *file, const TCHAR *path, BYTE flags);
FRESULT __wrap_f_open(FIL *file, const TCHAR *path, BYTE flags) {
    if(test.retry_only && !strncmp(path,"0:/Games/",9))assert(!strncmp(path,"0:/Games/User Art/",18));
    if(test.fail_save && (flags&FA_WRITE) && !strcmp(path,test.fail_save))return FR_DISK_ERR;
    if(test.fail_user && (flags&FA_WRITE) && !strcmp(path,KUI_GAMES_COVERS_FOLDER "/User Art.new"))
        return FR_DISK_ERR;
    if(test.unreadable && !strcmp(path,"0:/Games/User Art/track03.bin"))return FR_DISK_ERR;
    bool view=test.active && !strcmp(path,KUI_GAMES_VIEW_FILE);
    if(view && (flags&FA_WRITE) && test.view_fault && !strcmp(test.view_fault,"open"))return FR_DISK_ERR;
    if(test.active && (flags&FA_WRITE)) assert(!strncmp(path,"0:/KUI/",7));
    if(test.active && flags==FA_READ && strstr(path,".kcv")) {
        ++test.record_opens;
        if(test.art_open_fail) {test.art_open_fail=false;return FR_DISK_ERR;}
    }
    bool compact=test.active && flags==FA_READ && strstr(path,".kct");
    if(compact && test.compact_open_fail) {test.compact_open_fail=false;return FR_DISK_ERR;}
    FRESULT result = __real_f_open(file, path, flags);
    if(compact && result==FR_OK) test.compact_file=file;
    if(test.active && result == FR_OK) {++test.files;++test.opened;}
    if(test.active && (flags & FA_WRITE) && result == FR_OK) {
        if(!strcmp(path, KUI_GAMES_COVERS_FOLDER "/User Art.kcv")) {
            test.replacing_cover = file;
            test.cover_syncs = 0;
        }
        if(!strcmp(path, KUI_GAMES_COVERS_FOLDER "/User Art.kcb")) test.backing_up_cover = file;
    }
    if(view && result==FR_OK) {test.view_file=file;test.view_read=flags==FA_READ;}
    if(test.active && flags==FA_READ && strstr(path,".kcv") && result==FR_OK) {
        test.art_file=file;
        if(test.art_cancel_open) {test.cancelled=true;test.art_cancel_open=false;}
    }
    return result;
}
FRESULT __real_f_close(FIL *file);
FRESULT __wrap_f_close(FIL *file) {
    bool view=file==test.view_file,read=test.view_read;
    FRESULT result = __real_f_close(file);
    if(test.active) { assert(test.files); --test.files; }
    if(file==test.compact_file) test.compact_file=NULL;
    if(file==test.art_file) {
        test.art_file=NULL;
        if(test.art_close_fail) {test.art_close_fail=false;return FR_DISK_ERR;}
    }
    if(file == test.replacing_cover) test.replacing_cover = NULL;
    if(file == test.backing_up_cover) test.backing_up_cover = NULL;
    if(view) {
        test.view_file=NULL;
        if(!read && test.view_fault && !strcmp(test.view_fault,"close"))return FR_DISK_ERR;
    }
    return result;
}
FRESULT __real_f_read(FIL *,void *,UINT,UINT *);
FRESULT __wrap_f_read(FIL *file,void *data,UINT bytes,UINT *got) {
    bool view=file==test.view_file && test.view_read && test.view_fault;
    if(view && !strcmp(test.view_fault,"read")) {*got=0;return FR_DISK_ERR;}
    if(file==test.compact_file && test.compact_read_fail) {test.compact_read_fail=false;*got=0;return FR_DISK_ERR;}
    FRESULT r=__real_f_read(file,data,bytes,got);
    if(view && !strcmp(test.view_fault,"substitute") && r==FR_OK && *got)((uint8_t *)data)[0]^=1u;
    return r;
}
FRESULT __real_f_sync(FIL *);
FRESULT __wrap_f_sync(FIL *file) {
    if(file==test.view_file && test.view_fault && !strcmp(test.view_fault,"sync"))return FR_DISK_ERR;
    if(file == test.replacing_cover) {
        ++test.cover_syncs;
        if(test.cover_fault && ((!strcmp(test.cover_fault, "header-sync") && test.cover_syncs == 1) ||
           (!strcmp(test.cover_fault, "body-sync") && test.cover_syncs == 2))) return FR_DISK_ERR;
    }
    return __real_f_sync(file);
}
FRESULT __real_f_opendir(DIR *dir, const TCHAR *path);
FRESULT __wrap_f_opendir(DIR *dir, const TCHAR *path) {
    assert(!test.retry_only || strncmp(path,"0:/Games",8)); /* No rediscovery on retry. */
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
    if(file==test.view_file && test.view_fault) {
        if(!strcmp(test.view_fault,"write")) {*written=0;return FR_DISK_ERR;}
        if(!strcmp(test.view_fault,"short") && bytes)return __real_f_write(file,data,bytes-1u,written);
    }
    if(test.cover_fault && ((file == test.backing_up_cover && !strcmp(test.cover_fault, "backup")) ||
       (file == test.replacing_cover && test.cover_syncs == 1 && !strcmp(test.cover_fault, "body")) ||
       (file == test.replacing_cover && test.cover_syncs == 2 && !strcmp(test.cover_fault, "commit"))))
        return __real_f_write(file, data, bytes / 2, written);
    if(test.active && !strcmp(test.fault, "write-fail")) { *written = 0; return FR_DISK_ERR; }
    return __real_f_write(file, data, bytes, written);
}

static void write_file(const char *path, const void *data, size_t bytes) {
    FIL file; UINT written;
    assert(f_open(&file, path, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    assert(f_write(&file, data, (UINT)bytes, &written) == FR_OK && written == bytes);
    assert(f_close(&file) == FR_OK);
}
static uint8_t *host_file(const char *path, size_t *bytes) {
    FILE *file = fopen(path, "rb"); assert(file);
    assert(!fseek(file, 0, SEEK_END));
    long size = ftell(file); assert(size >= 0);
    rewind(file);
    uint8_t *data = malloc((size_t)size + 1u); assert(data);
    assert(fread(data, 1, (size_t)size, file) == (size_t)size && !fclose(file));
    *bytes = (size_t)size;
    return data;
}
/* The driver lists folders and files in name order ("D path" / "F path"),
 * so FAT directory order, and so the scan order, is fixed. */
static void seed(const char *host) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/manifest.txt", host);
    FILE *list = fopen(path, "r");
    assert(list);
    char line[600];
    while(fgets(line, sizeof(line), list)) {
        line[strcspn(line, "\n")] = 0;
        assert((line[0] == 'D' || line[0] == 'F') && line[1] == ' ');
        const char *relative = line + 2;
        if(!strcmp(test.fault, "missing-root") && !strncmp(relative, "Games", 5)) continue;
        char card[512];
        assert(snprintf(card, sizeof(card), "0:/%s", relative) < (int)sizeof(card));
        if(line[0] == 'D') { assert(f_mkdir(card) == FR_OK); continue; }
        size_t bytes;
        assert(snprintf(path, sizeof(path), "%s/%s", host, relative) < (int)sizeof(path));
        uint8_t *data = host_file(path, &bytes);
        write_file(card, data, bytes);
        free(data);
    }
    assert(!fclose(list));
    if(!strcmp(test.fault,"format-legacy-empty") || !strcmp(test.fault,"format-legacy-japanese")) {
        FILINFO info;assert(f_stat("0:/Games/Format Game/selected.iso",&info)==FR_OK);
        struct kui_cover_record old={0};old.source=KUI_COVER_SOURCE_NONE;
        strcpy(old.gdi_path,"/Games/Format Game/selected.iso");
        if(!strcmp(test.fault,"format-legacy-japanese")) strcpy(old.title,"?");
        old.gdi.bytes=info.fsize;old.gdi.date=info.fdate;old.gdi.time=info.ftime;
        uint8_t header[KUI_COVER_HEADER_BYTES];assert(kui_cover_header_encode(header,&old));
        write_file("0:/KUI/covers/Format Game.kcv",header,sizeof(header));
    }
}

static uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
    return (uint16_t)((r * 31u + 127u) / 255u << 11 | (g * 63u + 127u) / 255u << 5 | (b * 31u + 127u) / 255u);
}
static const uint16_t navy = KUI_COVER_BACKGROUND, red = 0xF800, blue = 0x001F, green = 0x07E0,
    magenta = 0xF81F, yellow = 0xFFE0;
static uint16_t at(const uint16_t *px, unsigned edge, unsigned x, unsigned y) { return px[y * edge + x]; }
/* The split texture's top is red and its bottom blue, whatever the size. */
static void check_split(const uint16_t *px, unsigned edge) {
    assert(at(px, edge, edge - 10, 5) == red && at(px, edge, 5, edge - 10) == blue);
}
static void mounted(bool on) {
    if(on) { kui_media_set(&media); assert(kui_mount(&fs, log_line)); }
    else { assert(f_mount(NULL, "0:", 0) == FR_OK); kui_media_set(NULL); }
}
/* Every record is whole; no half-written replacement is left behind. */
static unsigned records(void) {
    mounted(true);
    DIR dir; FILINFO info; unsigned count = 0;
    if(f_opendir(&dir, KUI_GAMES_COVERS_FOLDER) != FR_OK) { mounted(false); return 0; }
    while(f_readdir(&dir, &info) == FR_OK && info.fname[0]) {
        size_t n = strlen(info.fname);
        assert(n < 4 || strcmp(info.fname + n - 4, ".new"));
        if(n > 4 && !strcmp(info.fname + n - 4, ".kcv")) {
            char path[800]; snprintf(path, sizeof(path), "%s/%s", KUI_GAMES_COVERS_FOLDER, info.fname);
            FIL file; UINT got; uint8_t header[KUI_COVER_HEADER_BYTES]; struct kui_cover_record record;
            assert(f_open(&file, path, FA_READ) == FR_OK);
            assert(f_read(&file, header, sizeof(header), &got) == FR_OK && got == sizeof(header));
            assert(kui_cover_header_decode(&record, header));
            assert(f_size(&file) == (record.source == KUI_COVER_SOURCE_NONE ? KUI_COVER_HEADER_BYTES : KUI_COVER_FILE_BYTES));
            assert(f_close(&file) == FR_OK);
            ++count;
        }
    }
    assert(f_closedir(&dir) == FR_OK);
    mounted(false);
    return count;
}
static const struct kui_games_entry *entry(const struct kui_games_page *page, const char *name, unsigned *row) {
    for(unsigned i = 0; i < page->count; ++i)
        if(!strcmp(page->entries[i].name, name)) { *row = i; return &page->entries[i]; }
    assert(!"entry missing");
    return NULL;
}
static void list(unsigned view, struct kui_games_page *page) {
    memset(pixels, 0, sizeof(pixels));
    unsigned opened=test.record_opens;
    assert(kui_games_list_rows("/Games", 0, view, page, log_line, cancel));
    assert(page->count == 7 && page->total == 7 && !page->has_more && test.record_opens==opened);
    for(unsigned row=0;row<page->count;row++) assert(!page->entries[row].cover);
    for(unsigned row=0;row<KUI_GAMES_ROWS;row++) for(unsigned i=0;i<KUI_COVER_PIXELS;i++) assert(!pixels[row][i]);
}
static void selected(struct kui_games_page *page,const char *name,enum kui_cover_size size) {
    unsigned row;entry(page,name,&row);
    struct kui_games_entry *e=&page->entries[row];struct kui_games_cover_result cover;
    assert(kui_games_selected_cover(e,size,pixels[row],&cover,log_line,cancel));
    assert(!strcmp(cover.path,e->path) && !strcmp(cover.name,e->name) && cover.size==size && !cover.stopped);
    e->cover=cover.cover;strcpy(e->title,cover.title);
}
static void art_cache_checks(struct kui_games_page *page) {
    unsigned row;const struct kui_games_entry *e=entry(page,"Twiddled Game",&row);
    struct kui_games_cover_result cover;
    unsigned reads=test.block_reads,opens=test.record_opens,connects=test.connects;
    memset(pixels[row],0,sizeof(pixels[row]));
    assert(kui_games_selected_cover(e,KUI_COVER_SIZE_LARGE,pixels[row],&cover,log_line,cancel));
    assert(cover.cover && !strcmp(cover.title,"TWIDDLED GAME"));check_split(pixels[row],KUI_COVER_LARGE);
    assert(reads==test.block_reads && opens==test.record_opens && connects==test.connects);
    e=entry(page,"Plain Game",&row);
    assert(kui_games_selected_cover(e,KUI_COVER_SIZE_LARGE,pixels[row],&cover,log_line,cancel) && !cover.cover);
    reads=test.block_reads;opens=test.record_opens;connects=test.connects;
    assert(kui_games_selected_cover(e,KUI_COVER_SIZE_LARGE,pixels[row],&cover,log_line,cancel) && !cover.cover);
    assert(reads==test.block_reads && opens==test.record_opens && connects==test.connects);
    /* Directory/folder selections never mount or read artwork. */
    e=entry(page,"Fighting",&row);
    assert(kui_games_selected_cover(e,KUI_COVER_SIZE_LARGE,pixels[row],&cover,log_line,cancel) && !cover.cover);
    assert(reads==test.block_reads && opens==test.record_opens && connects==test.connects);
    for(unsigned repeat=0;repeat<12;repeat++) {
        struct kui_games_page warm;
        assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_SAVED,&warm,log_line,cancel));
        const struct kui_games_entry *known=entry(&warm,"Twiddled Game",&row);
        assert(!known->cover && !strcmp(known->title,"TWIDDLED GAME"));
    }
    assert(reads==test.block_reads && opens==test.record_opens && connects==test.connects);
    puts("PASS selected positive/negative artwork and warm rows: zero media/open/connect work");
}
static char covers_line[KUI_APP_LINE_CAP];
static void scan(struct kui_games_scan_counts *counts, bool expect_ok) {
    struct kui_app_status status;
    assert(kui_games_scan(&status, counts, progress, log_line, cancel) == expect_ok);
    assert(status.complete && status.message[0] && status.line_count >= 5);
    assert(status.errors==counts->failed && status.passed==(expect_ok && !counts->failed));
    if(expect_ok && counts->failed)assert(strstr(status.message,"incomplete:") && !strstr(status.message,"ready"));
    assert(strstr(status.lines[1],"New covers:") && strstr(status.lines[2],"Unchanged") &&
           strstr(status.lines[3],"No artwork") && strstr(status.lines[4],"failures"));
    strcpy(covers_line,status.lines[1]);
    struct kui_app_status copy=status;
    kui_games_scan_catalogue_result(&copy,false,true,test.cancelled);
    assert(!copy.passed && strstr(copy.lines[copy.line_count-1],"Previous catalogue kept.") &&
        strstr(copy.lines[copy.line_count-1],test.cancelled?"stopped.":"failed."));
    copy=status;
    kui_games_scan_catalogue_result(&copy,false,false,false);
    assert(!copy.passed && !strstr(copy.lines[copy.line_count-1],"kept."));
    copy=status;
    kui_games_scan_catalogue_result(&copy,true,false,false);
    assert(copy.passed==status.passed && !strcmp(copy.lines[copy.line_count-1],"Catalogue updated."));
}
static void check_review(void) {
    struct kui_games_scan_review review={0};
    struct kui_games_scan_counts c;
    struct kui_app_status status;
    bool changed=!strcmp(test.fault,"review-changed");
    test.unreadable=!strcmp(test.fault,"review-unreadable");
    test.fail_user=!test.unreadable;
    assert(kui_games_scan_reviewed(&status,&c,&review,false,progress,log_line,cancel));
    assert(c.games==9 && c.disc==5 && c.none==3 && c.failed==1 && !c.user && !status.passed &&
        review.count==1 && review.retryable==!test.unreadable && strstr(status.message,"incomplete"));
    assert(strstr(status.lines[KUI_GAMES_SCAN_DETAIL_START],"User Art/disc.gdi"));
    if(!test.unreadable) {
        test.retry_only=true;
        unsigned writes=test.writes;
        review.volume[0]^=1;
        assert(!kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
        assert(!status.passed && strstr(status.message,"same SD card") && test.writes==writes);
        review.volume[0]^=1;
        test.cancel_after=test.progress+2;
        assert(!kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
        assert(status.stopped && review.retryable==1 && c.failed==1 && test.writes==writes);
        test.cancelled=false;
        /* A repeated error remains one failure. */
        assert(kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
        assert(review.count==1 && c.failed==1 && !status.passed);
        test.fail_user=false;
        if(changed) {
            /* Leave the selector itself untouched. Change only the identity
             * inside the sector of the same-size backing track. */
            test.active=false;mounted(true);
            FIL file;UINT put;
            assert(f_open(&file,"0:/Games/User Art/track03.bin",FA_WRITE)==FR_OK);
            assert(f_lseek(&file,16+64)==FR_OK && f_write(&file,"X",1,&put)==FR_OK && put==1);
            assert(f_close(&file)==FR_OK);
            mounted(false);test.active=true;
        }
        writes=test.writes;
        assert(kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
        assert(status.done==1 && status.total==1 && !review.retryable && c.games==9 && c.disc==5 && c.none==3);
        if(changed)assert(!status.passed && c.failed==1 && review.count==1 && test.writes==writes &&
            strstr(status.lines[KUI_GAMES_SCAN_DETAIL_START],"Check"));
        else assert(status.passed && !c.failed && c.user==1 && !review.count && test.writes>writes);
    }
    unsigned connects=test.connects;
    assert(!kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
    assert(connects==test.connects); /* Empty review must never mean a full scan. */
    kui_games_scan_forget(&review);kui_games_scan_forget(&review);
    assert(!review.items && !review.count);
    test.retry_only=test.unreadable=false;
}
static void check_replacement(const char *host) {
    const char *png = KUI_GAMES_COVERS_FOLDER "/User Art.png";
    const char *primary = KUI_GAMES_COVERS_FOLDER "/User Art.kcv";
    const char *backup = KUI_GAMES_COVERS_FOLDER "/User Art.kcb";
    struct kui_games_scan_counts counts;
    scan(&counts, true);
    assert(counts.user == 1 && !counts.failed);
    static uint16_t original[KUI_COVER_PIXELS];
    struct kui_games_page page;
    list(KUI_GAMES_VIEW_SAVED, &page);
    selected(&page, "User Art", KUI_COVER_SIZE_LARGE);
    unsigned row;
    assert(entry(&page, "User Art", &row)->cover);
    memcpy(original, pixels[row], sizeof(original));
    /* A damaged replacement has no usable disc fallback. Retain the
     * previous cover byte-for-byte across a cold lookup, then repair it. */
    mounted(true);
    write_file(png,"truncated",9);
    mounted(false);
    test.writes=0;
    scan(&counts,true);
    assert(counts.failed==1 && !counts.none && counts.unchanged==8 && !test.writes);
    kui_games_covers_cache_clear();
    list(KUI_GAMES_VIEW_SAVED,&page);
    selected(&page,"User Art",KUI_COVER_SIZE_LARGE);
    assert(entry(&page,"User Art",&row)->cover && !memcmp(original,pixels[row],sizeof(original)));
    char path[1024];
    snprintf(path, sizeof(path), "%s/extra/User Art.png", host);
    size_t bytes;
    uint8_t *data = host_file(path, &bytes);
    mounted(true);
    write_file(png, data, bytes);
    free(data);
    mounted(false);

    const char *faults[] = {"backup", "header-sync", "body", "body-sync", "commit"};
    for(size_t i = 0; i <= sizeof(faults) / sizeof(faults[0]); ++i) {
        bool retry = i == sizeof(faults) / sizeof(faults[0]);
        test.cover_fault = retry ? NULL : faults[i];
        scan(&counts, true);
        assert(counts.failed == !retry && counts.user == retry);
        test.cover_fault = NULL;
        /* Even an interrupted full-size replacement must display the entire
         * previous image after caches are dropped and the card is remounted. */
        kui_games_covers_cache_clear();
        list(KUI_GAMES_VIEW_SAVED, &page);
        selected(&page, "User Art", KUI_COVER_SIZE_LARGE);
        const struct kui_games_entry *e = entry(&page, "User Art", &row);
        assert(e->cover && !strcmp(e->title, "USER ART GAME"));
        if(retry) {
            for(size_t n = 0; n < KUI_COVER_PIXELS; ++n) assert(pixels[row][n] == rgb565(200, 60, 30));
        } else assert(!memcmp(original, pixels[row], sizeof(original)));
        FILINFO info;
        mounted(true);
        assert(f_stat(primary, &info) == FR_OK && info.fsize == KUI_COVER_FILE_BYTES);
        if(retry) assert(f_stat(backup, &info) == FR_NO_FILE);
        mounted(false);
    }
    test.writes = 0;
    scan(&counts, true);
    assert(!test.writes && counts.unchanged == counts.games);
}
static void check_scan(const char *host) {
    struct kui_games_scan_counts c;
    scan(&c, true);
    assert(c.games == 9 && c.disc == 5 && c.user == 1 && c.none == 3 && c.unchanged == 0 &&
        c.failed == 0 && c.duplicates == 1);
    assert(records() == 8);
    struct kui_games_page page;
    unsigned row;
    list(KUI_GAMES_VIEW_SAVED, &page);
    assert(page.view == KUI_GAMES_VIEW_LIST);
    const struct kui_games_entry *e = entry(&page, "Fighting", &row);
    assert(e->directory && !e->cover && !strcmp(e->title, "Fighting"));
    e = entry(&page, "Pair", &row);
    assert(e->directory && !e->cover);
    e = entry(&page, "Twiddled Game", &row);
    selected(&page,"Twiddled Game",KUI_COVER_SIZE_LARGE);
    assert(e->cover && !strcmp(e->title, "TWIDDLED GAME"));
    check_split(pixels[row], KUI_COVER_LARGE);
    e = entry(&page, "VQ Game", &row);
    selected(&page,"VQ Game",KUI_COVER_SIZE_LARGE);
    assert(e->cover && !strcmp(e->title, "VQ GAME") && at(pixels[row], 160, 80, 80) == green);
    e = entry(&page, "Loose.gdi", &row);
    selected(&page,"Loose.gdi",KUI_COVER_SIZE_LARGE);
    assert(e->cover && !strcmp(e->title, "LOOSE GAME"));
    assert(at(pixels[row], 160, 80, 80) == magenta && at(pixels[row], 160, 80, 20) == navy);
    e = entry(&page, "User Art", &row);
    selected(&page,"User Art",KUI_COVER_SIZE_LARGE);
    assert(e->cover && !strcmp(e->title, "USER ART GAME"));
    assert(at(pixels[row], 160, 80, 80) == rgb565(30, 60, 200) && at(pixels[row], 160, 5, 80) == navy);
    /* The other same-name game has its own exact-path record and title. */
    e = entry(&page, "Plain Game", &row);
    selected(&page,"Plain Game",KUI_COVER_SIZE_LARGE);
    assert(!e->cover && !strcmp(e->title, "PLAIN GAME"));
    art_cache_checks(&page);
    /* Listing with the saved view writes nothing; a new view is saved. */
    test.writes = 0;
    list(KUI_GAMES_VIEW_LIST, &page);
    assert(!test.writes);
    list(KUI_GAMES_VIEW_GALLERY, &page);
    assert(test.writes && page.view == KUI_GAMES_VIEW_GALLERY);
    entry(&page, "Twiddled Game", &row);
    selected(&page,"Twiddled Game",KUI_COVER_SIZE_MEDIUM);
    check_split(pixels[row], KUI_COVER_MEDIUM);
    test.writes = 0;
    list(KUI_GAMES_VIEW_SAVED, &page);
    assert(!test.writes && page.view == KUI_GAMES_VIEW_GALLERY);
    list(KUI_GAMES_VIEW_FLOW, &page);
    assert(page.view == KUI_GAMES_VIEW_FLOW && !strcmp(kui_games_view_name(page.view),"flow") &&
        kui_games_view_size(page.view)==KUI_COVER_SIZE_LARGE);
    kui_games_covers_cache_clear();
    test.writes=0;
    list(KUI_GAMES_VIEW_SAVED,&page);
    assert(!test.writes && page.view==KUI_GAMES_VIEW_FLOW);
    entry(&page,"Twiddled Game",&row);
    selected(&page,"Twiddled Game",KUI_COVER_SIZE_LARGE);
    check_split(pixels[row],KUI_COVER_LARGE);
    kui_games_covers_content_clear();
    list(KUI_GAMES_VIEW_SAVED,&page);
    assert(page.view==KUI_GAMES_VIEW_FLOW);
    list(KUI_GAMES_VIEW_COMPACT, &page);
    entry(&page, "Twiddled Game", &row);
    selected(&page,"Twiddled Game",KUI_COVER_SIZE_SMALL);
    check_split(pixels[row], KUI_COVER_SMALL);
    assert(page.view == KUI_GAMES_VIEW_COMPACT);
    /* Image details show the large cover for exactly that GDI. */
    struct kui_games_detail detail;
    static uint16_t large[KUI_COVER_PIXELS];
    assert(kui_games_inspect_cover("/Games/Twiddled Game/disc.gdi", &detail, large, log_line, cancel));
    assert(detail.valid && detail.cover && !strcmp(detail.title, "TWIDDLED GAME"));
    check_split(large, KUI_COVER_LARGE);
    assert(kui_games_inspect_cover("/Games/Loose.gdi", &detail, large, log_line, cancel) && detail.cover);
    assert(at(large, 160, 80, 80) == magenta);
    assert(kui_games_inspect_cover("/Games/Plain Game/disc.gdi", &detail, large, log_line, cancel) && !detail.cover);
    assert(kui_games_inspect_cover("/Games/Fighting/Plain Game/disc.gdi",&detail,large,log_line,cancel));
    assert(detail.cover && at(large,160,80,80)==0x07ff && !strcmp(detail.title,"SAME NAME GAME"));
    assert(kui_games_inspect_cover("/Games/Fighting/Category Game/disc.gdi", &detail, large, log_line, cancel));
    assert(detail.cover && at(large, 160, 80, 80) == yellow);
    /* An unchanged library is checked without writing. */
    test.writes = 0;
    scan(&c, true);
    assert(c.unchanged == 9 && c.disc + c.user + c.none + c.failed == 0 && c.duplicates == 1 && !test.writes);
    /* A replaced owner image is used again; a removed one falls back to the disc. */
    char path[1024]; size_t bytes;
    snprintf(path, sizeof(path), "%s/extra/User Art.png", host);
    uint8_t *data = host_file(path, &bytes);
    test.active = false; mounted(true);
    write_file(KUI_GAMES_COVERS_FOLDER "/User Art.png", data, bytes);
    mounted(false); test.active = true;
    free(data);
    scan(&c, true);
    assert(c.user == 1 && c.unchanged == 8);
    list(KUI_GAMES_VIEW_LIST, &page);
    entry(&page, "User Art", &row);
    selected(&page,"User Art",KUI_COVER_SIZE_LARGE);
    assert(at(pixels[row], 160, 80, 80) == rgb565(200, 60, 30));
    test.active = false; mounted(true);
    assert(f_unlink(KUI_GAMES_COVERS_FOLDER "/User Art.png") == FR_OK);
    mounted(false); test.active = true;
    scan(&c, true);
    assert(c.none == 1 && c.unchanged == 8);
    list(KUI_GAMES_VIEW_LIST, &page);
    e = entry(&page, "User Art", &row);
    selected(&page,"User Art",KUI_COVER_SIZE_LARGE);
    assert(!e->cover && !strcmp(e->title, "USER ART GAME"));
    assert(records() == 8);
    /* A usable disc fallback still wins over a damaged owner image. */
    mounted(true);
    write_file(KUI_GAMES_COVERS_FOLDER "/Twiddled Game.png","bad",3);
    mounted(false);
    scan(&c,true);
    assert(c.disc==1 && c.unchanged==8 && !c.failed);
    list(KUI_GAMES_VIEW_LIST,&page);
    selected(&page,"Twiddled Game",KUI_COVER_SIZE_LARGE);
    assert(entry(&page,"Twiddled Game",&row)->cover);
    check_split(pixels[row],KUI_COVER_LARGE);
}
/* The RAM-only lookup, and what it is for: covers it was asked about are the
 * last to go when one more is stored. Uses the records "Cache 00" to "32". */
static void cache_name(struct kui_games_entry *e,unsigned n) {
    snprintf(e->name,sizeof(e->name),n<40u?"Cache %02u":"Missing %02u",n);
}
static void check_cached_lookup(const struct kui_games_entry *base) {
    struct kui_games_cover_result result;
    struct kui_games_entry game=*base,other;
    kui_games_covers_cache_clear();cache_name(&game,0);
    unsigned reads=test.block_reads,opened=test.opened,connects=test.connects;
    assert(!kui_games_cover_cached(&game,KUI_COVER_SIZE_LARGE) && !kui_games_cover_cached(NULL,KUI_COVER_SIZE_LARGE));
    assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(test.block_reads>reads && test.opened>opened);
    other=game;cache_name(&other,50);
    assert(kui_games_selected_cover(&other,KUI_COVER_SIZE_SMALL,pixels[0],&result,log_line,cancel) && !result.cover);
    reads=test.block_reads;opened=test.opened;connects=test.connects;
    assert(kui_games_cover_cached(&game,KUI_COVER_SIZE_LARGE) && !kui_games_cover_cached(&game,KUI_COVER_SIZE_MEDIUM));
    assert(kui_games_cover_cached(&other,KUI_COVER_SIZE_SMALL) && !kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    for(unsigned kind=0;kind<2u;kind++) {
        other=game;cache_name(&other,1);other.directory=!kind;other.disabled=kind;
        assert(kui_games_selected_cover(&other,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
        assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    }
    other=game;memset(other.name,'n',sizeof(other.name));assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    other=game;memset(other.path,'p',sizeof(other.path));assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    other=game;memset(other.group,'g',sizeof(other.group));assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    other=game;memset(other.cover_path,'c',sizeof(other.cover_path));assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    other=game;other.custom_title=true;memset(other.title,'t',sizeof(other.title));
    assert(!kui_games_cover_cached(&other,KUI_COVER_SIZE_LARGE));
    assert(test.block_reads==reads && test.opened==opened && test.connects==connects);
    /* Eight covers on screen, then a full cache of others, then one more. The
     * last case mixes sizes and games without a cover. */
    for(unsigned kind=0;kind<4u;kind++) for(unsigned marked=0;marked<2u;marked++) {
        static const unsigned full[]={10u,24u,32u,26u};
        enum kui_cover_size size=kind<3u?(enum kui_cover_size)kind:KUI_COVER_SIZE_MEDIUM;
        kui_games_covers_cache_clear();
        for(unsigned i=0;i<=full[kind];i++) {
            enum kui_cover_size with=size;
            unsigned n=i;
            if(kind==3u && i>=8u && i<full[kind]) {
                if(i%3u==0) n=40u+i;
                with=i%3u==1u?KUI_COVER_SIZE_SMALL:KUI_COVER_SIZE_LARGE;
            }
            if(marked && i==full[kind]) for(unsigned k=0;k<8u;k++) {
                cache_name(&game,k);assert(kui_games_cover_cached(&game,size));
            }
            cache_name(&game,n);
            assert(kui_games_selected_cover(&game,with,pixels[0],&result,log_line,cancel) && result.cover==(n<40u));
        }
        unsigned kept=0;
        for(unsigned k=0;k<8u;k++) {cache_name(&game,k);kept+=kui_games_cover_cached(&game,size);}
        assert(marked?kept==8u:kept<8u);
    }
    puts("PASS cached-cover lookup: no card access, exact size, missing covers known, eight covers in use are kept");
}
static void check_selected_cache(void) {
    struct kui_games_scan_counts counts;scan(&counts,true);
    struct kui_games_page page;list(KUI_GAMES_VIEW_SAVED,&page);
    unsigned row;const struct kui_games_entry *base=entry(&page,"Twiddled Game",&row);
    struct kui_games_cover_result result;
    /* A record-open fault and a failed close must not cache missing artwork. */
    for(unsigned fault_kind=0;fault_kind<3;fault_kind++) {
        kui_games_covers_cache_clear();
        if(fault_kind==0) test.art_open_fail=true;
        if(fault_kind==1) test.art_close_fail=true;
        if(fault_kind==2) test.art_cancel_open=true;
        assert(!kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
        assert(!result.cover && result.stopped==(fault_kind==2) && !test.files && !test.connected);
        test.cancelled=false;
        unsigned opens=test.record_opens;
        assert(kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
        assert(result.cover && test.record_opens==opens+1u);check_split(pixels[0],KUI_COVER_LARGE);
    }
    /* A genuinely absent record is a negative hit; explicit refresh retries. */
    struct kui_games_entry missing=*base;strcpy(missing.name,"Not scanned");
    assert(kui_games_selected_cover(&missing,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && !result.cover);
    unsigned reads=test.block_reads,opens=test.record_opens,connects=test.connects;
    assert(kui_games_selected_cover(&missing,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && !result.cover);
    assert(reads==test.block_reads && opens==test.record_opens && connects==test.connects);
    kui_games_covers_cache_clear();
    assert(kui_games_selected_cover(&missing,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && !result.cover);
    assert(test.record_opens==opens+1u);
    /* Independent records exercise the pixel budget rather than slot count.
     * Their image identity remains a real game; each record has actual pixels. */
    uint8_t *data=malloc(KUI_COVER_FILE_BYTES);assert(data);
    test.active=false;mounted(true);
    FIL file;UINT got;
    assert(f_open(&file,KUI_GAMES_COVERS_FOLDER "/Twiddled Game.kcv",FA_READ)==FR_OK);
    assert(f_read(&file,data,KUI_COVER_FILE_BYTES,&got)==FR_OK && got==KUI_COVER_FILE_BYTES);
    assert(f_close(&file)==FR_OK);
    for(unsigned i=0;i<33;i++) {
        char path[128];snprintf(path,sizeof(path),KUI_GAMES_COVERS_FOLDER "/Cache %02u.kcv",i);
        write_file(path,data,KUI_COVER_FILE_BYTES);
    }
    mounted(false);test.active=true;free(data);kui_games_covers_cache_clear();
    struct kui_games_entry chosen=*base;
    for(unsigned i=0;i<15;i++) {
        snprintf(chosen.name,sizeof(chosen.name),"Cache %02u",i);
        assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
        check_split(pixels[0],KUI_COVER_LARGE);
    }
    opens=test.record_opens;reads=test.block_reads;connects=test.connects;
    assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(opens==test.record_opens && reads==test.block_reads && connects==test.connects);
    strcpy(chosen.name,"Cache 00");
    assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(test.record_opens==opens+1u);check_split(pixels[0],KUI_COVER_LARGE);
    kui_games_covers_cache_clear();
    for(unsigned i=0;i<40;i++) {
        snprintf(chosen.name,sizeof(chosen.name),"Missing %02u",i);
        assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_SMALL,pixels[0],&result,log_line,cancel) && !result.cover);
    }
    opens=test.record_opens;reads=test.block_reads;connects=test.connects;
    assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_SMALL,pixels[0],&result,log_line,cancel) && !result.cover);
    assert(opens==test.record_opens && reads==test.block_reads && connects==test.connects);
    strcpy(chosen.name,"Missing 00");
    assert(kui_games_selected_cover(&chosen,KUI_COVER_SIZE_SMALL,pixels[0],&result,log_line,cancel) && !result.cover);
    assert(test.record_opens==opens+1u);
    check_cached_lookup(base);
    puts("PASS selected artwork failures/cancellation, negative refresh and bounded positive eviction");
}

/* Held browsing: one connect and mount serve the listing, every row's box
 * art, an inspection and a view change. A stop keeps the session; a storage
 * error releases it and the next job reconnects; release and unheld jobs
 * connect and disconnect per job exactly as before. */
static void check_session(void) {
    struct kui_games_scan_counts counts;scan(&counts,true);
    kui_games_cache_clear();kui_games_covers_cache_clear();
    const unsigned connects=test.connects,disconnects=test.disconnects;
    kui_games_storage_hold(true);
    struct kui_games_page page;
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel) && page.count==7);
    assert(test.connects==connects+1u && test.connected && kui_games_storage_active());
    unsigned covers=0,jobs=kui_games_storage_jobs();
    for(unsigned row=0;row<page.count;row++) {
        const struct kui_games_entry *e=&page.entries[row];
        if(e->directory || e->disabled) continue;
        struct kui_games_cover_result result;
        assert(kui_games_selected_cover(e,KUI_COVER_SIZE_LARGE,pixels[row],&result,log_line,cancel));
        covers+=result.cover;
    }
    assert(covers && kui_games_storage_jobs()>jobs);
    unsigned row;const struct kui_games_entry *base=entry(&page,"Twiddled Game",&row);
    struct kui_games_detail detail;static uint16_t large[KUI_COVER_PIXELS];
    assert(kui_games_inspect_cover_codec(base->path,KUI_ZSO_LZ4,&detail,large,log_line,cancel) && detail.valid);
    struct kui_games_page other;
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_GALLERY,&other,log_line,cancel));
    assert(test.connects==connects+1u && test.disconnects==disconnects && test.connected && !test.files);
    struct kui_games_cover_result result;
    kui_games_covers_cache_clear();test.art_cancel_open=true;
    assert(!kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
    assert(result.stopped && test.connected && test.connects==connects+1u);
    test.cancelled=false;
    kui_games_covers_cache_clear();test.art_open_fail=true;
    assert(!kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
    assert(!test.connected && !kui_games_storage_active() && test.disconnects==disconnects+1u);
    assert(kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(test.connected && test.connects==connects+2u);
    /* Another job that mounts, unmounts and disconnects clears the session's
     * work area; the next browsing job reconnects rather than use it. */
    FATFS reused;test.active=false;
    assert(f_mount(&reused,"0:",1)==FR_OK && f_mount(NULL,"0:",0)==FR_OK);
    kui_sd_disconnect();test.stale_mount=true;test.active=true;kui_games_covers_cache_clear();
    assert(kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(!test.stale_mount && test.connected && kui_games_storage_active() && test.connects==connects+3u);
    assert(kui_games_storage_release() && !test.connected && !kui_games_storage_active());
    assert(kui_games_storage_release() && test.disconnects==disconnects+3u);
    kui_games_storage_hold(false);kui_games_covers_cache_clear();
    assert(kui_games_selected_cover(base,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
    assert(!test.connected && test.connects==connects+4u && test.disconnects==disconnects+4u);
    /* The same browsing, unheld and then held, from cold caches. */
    unsigned cost[2][2];
    for(unsigned held=0;held<2;held++) {
        kui_games_cache_clear();kui_games_covers_cache_clear();kui_games_storage_hold(held);
        const unsigned c0=test.connects,r0=test.block_reads;
        assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel));
        for(unsigned i=0;i<page.count;i++) if(!page.entries[i].directory && !page.entries[i].disabled)
            assert(kui_games_selected_cover(&page.entries[i],KUI_COVER_SIZE_LARGE,pixels[i],&result,log_line,cancel));
        assert(kui_games_inspect_cover_codec(base->path,KUI_ZSO_LZ4,&detail,large,log_line,cancel));
        assert(kui_games_list_rows("/Games",0,held?KUI_GAMES_VIEW_LIST:KUI_GAMES_VIEW_GALLERY,&other,log_line,cancel));
        assert(kui_games_storage_release());
        cost[held][0]=test.connects-c0;cost[held][1]=test.block_reads-r0;
    }
    kui_games_storage_hold(false);
    assert(cost[1][0]==1u && cost[0][0]>cost[1][0] && cost[0][1]>cost[1][1]);
    printf("Browse sequence: unheld %u connects, %u block reads; held %u connect, %u block reads\n",
        cost[0][0],cost[0][1],cost[1][0],cost[1][1]);
    puts("PASS held Games storage session: one connect for listing, art, inspection and view; stop keeps, error releases");
}

static void put_download(const char *game,uint16_t colour) {
    static uint8_t file[KUI_COMPACT_COVER_BYTES];
    char path[128];
    memcpy(file,"KCT1",4);
    for(size_t i=KUI_COMPACT_COVER_HEADER;i<sizeof(file);i+=2) {
        file[i]=(uint8_t)colour;file[i+1]=(uint8_t)(colour>>8);
    }
    for(unsigned z=0;z<3;z++) {
        enum kui_cover_size size=(enum kui_cover_size)z;
        uint32_t crc=kui_crc32_capture(0,file+KUI_COMPACT_COVER_HEADER+kui_cover_offset(size)-KUI_COVER_HEADER_BYTES,
            2u*kui_cover_edge(size)*kui_cover_edge(size));
        for(unsigned i=0;i<4;i++) file[4+4*z+i]=(uint8_t)(crc>>(8*i));
    }
    assert(kui_games_media_path(game,KUI_DOWNLOADED_COVERS,"kct",path,sizeof(path)));
    write_file(path,file,sizeof(file));
}
static void damage(const char *path,FSIZE_t at) {
    FIL file;UINT n;uint8_t b;
    assert(f_open(&file,path,FA_READ|FA_WRITE)==FR_OK && f_lseek(&file,at)==FR_OK && f_read(&file,&b,1,&n)==FR_OK && n==1);
    b^=0x5a;
    assert(f_lseek(&file,at)==FR_OK && f_write(&file,&b,1,&n)==FR_OK && n==1 && f_close(&file)==FR_OK);
}
/* Too little memory for a disc's artwork is a failure of its own: counted and
 * named apart from card errors, retried like them, and never cached. */
static void check_memory(void) {
    struct kui_games_scan_review review={0};
    struct kui_games_scan_counts c;
    struct kui_app_status status;
    /* Only VQ Game holds a 256x256 texture: its decoded pixels, then its file. */
    const size_t sizes[]={256u*256u*4u,20480u};
    for(unsigned i=0;i<2;i++) {
        test.active=false;mounted(true);
        FRESULT r=f_unlink(KUI_GAMES_COVERS_FOLDER "/VQ Game.kcv");
        assert(r==FR_OK || r==FR_NO_FILE);
        mounted(false);test.active=true;
        test.fail_bytes=sizes[i];
        assert(kui_games_scan_reviewed(&status,&c,&review,false,progress,log_line,cancel));
        assert(c.failed==1 && c.memory==1 && !status.passed && status.errors==1 && strstr(status.message,"1 failed"));
        assert(!strcmp(status.lines[4],"Read or save failures: 0   Out of memory: 1"));
        assert(review.count==1 && review.retryable==1 && strstr(status.lines[KUI_GAMES_SCAN_DETAIL_START],"VQ Game"));
    }
    unsigned disc=c.disc;
    /* Stopped, still short of memory, then a card error instead. */
    test.cancel_after=test.progress+2;
    assert(!kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
    assert(status.stopped && c.failed==1 && c.memory==1);
    test.cancelled=false;
    assert(kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
    assert(c.failed==1 && c.memory==1 && review.retryable==1);
    test.fail_bytes=0;test.fail_save=KUI_GAMES_COVERS_FOLDER "/VQ Game.new";
    assert(kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
    assert(c.failed==1 && !c.memory && review.retryable==1 && !strcmp(status.lines[4],"Read or save failures: 1"));
    test.fail_save=NULL;
    assert(kui_games_scan_reviewed(&status,&c,&review,true,progress,log_line,cancel));
    assert(status.passed && !c.failed && !c.memory && c.disc==disc+1u && !review.count);
    kui_games_scan_forget(&review);
    /* Outside the scan it stays an ordinary failure, tried again next time. */
    struct kui_games_page page;struct kui_games_cover_result result;unsigned row;bool present;
    char download[128];
    assert(kui_games_media_path("/Games/VQ Game/disc.gdi",KUI_DOWNLOADED_COVERS,"kct",download,sizeof(download)));
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel));
    struct kui_games_entry game=*entry(&page,"VQ Game",&row);
    test.active=false;mounted(true);
    assert(f_unlink(KUI_GAMES_COVERS_FOLDER "/VQ Game.kcv")==FR_OK && f_mkdir(KUI_DOWNLOADED_COVERS)==FR_OK);
    mounted(false);test.active=true;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    test.fail_bytes=sizes[0];
    assert(!kui_games_prepare_media_cover(&game,&present,NULL,log_line,cancel) && !present);
    test.fail_bytes=0;
    assert(kui_games_prepare_media_cover(&game,&present,NULL,log_line,cancel) && !present && kui_games_storage_release());
    /* A download whose file and saved disc copy have gone reads the disc. */
    test.active=false;mounted(true);put_download("/Games/VQ Game/disc.gdi",0x1234);mounted(false);test.active=true;
    scan(&c,true);assert(c.downloaded==1 && !c.failed);
    test.active=false;mounted(true);
    assert(f_unlink(download)==FR_OK && f_unlink(KUI_GAMES_COVERS_FOLDER "/VQ Game.kcd")==FR_OK);
    mounted(false);test.active=true;
    test.fail_bytes=sizes[0];
    for(unsigned i=0;i<2;i++)
        assert(!kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
    test.fail_bytes=0;
    assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) &&
        result.cover && pixels[0][0]==green);
}
/* A game whose cover file is damaged or missing shows no cover: one log line,
 * a cached answer and the same storage session. A card fault still reports a
 * failure, is not cached and releases the session. */
static void check_damaged(void) {
    struct kui_games_scan_counts counts;
    char plain[128],twiddled[128];
    const char *plain_game="/Games/Plain Game/disc.gdi",*twiddled_game="/Games/Twiddled Game/disc.gdi";
    assert(kui_games_media_path(plain_game,KUI_DOWNLOADED_COVERS,"kct",plain,sizeof(plain)));
    assert(kui_games_media_path(twiddled_game,KUI_DOWNLOADED_COVERS,"kct",twiddled,sizeof(twiddled)));
    test.active=false;mounted(true);
    assert(f_mkdir(KUI_DOWNLOADED_COVERS)==FR_OK);
    put_download(plain_game,0x1234);put_download(twiddled_game,0x1234);
    mounted(false);test.active=true;
    scan(&counts,true);
    assert(!counts.failed && !strcmp(covers_line,"New covers: 7   Downloaded: 2   Disc: 4   Yours: 1"));
    static const char *const kinds[]={"header","magic","plane","short","missing","record","disc-first"};
    for(unsigned kind=0;kind<sizeof(kinds)/sizeof(kinds[0]);kind++) {
        bool record=!strcmp(kinds[kind],"record");
        kui_games_cache_clear();kui_games_covers_cache_clear();
        test.active=false;mounted(true);
        put_download(plain_game,0x1234);
        mounted(false);test.active=true;
        kui_games_storage_hold(true);
        struct kui_games_page page;struct kui_games_cover_result result;unsigned row;
        assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel));
        struct kui_games_entry game=*entry(&page,record?"VQ Game":"Plain Game",&row);
        assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
        assert(pixels[0][0]==(record?green:0x1234));
        /* The card itself failing is still an error, and is retried. */
        for(unsigned fault=0;!record && fault<2;fault++) {
            kui_games_covers_cache_clear();
            if(fault) test.compact_read_fail=true; else test.compact_open_fail=true;
            const unsigned lines=test.damaged,disconnects=test.disconnects;
            assert(!kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
            assert(!result.cover && !test.connected && test.disconnects==disconnects+1u && test.damaged==lines);
            assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && result.cover);
        }
        test.active=false;
        if(!strcmp(kinds[kind],"header")) damage(plain,5);
        if(!strcmp(kinds[kind],"magic")) damage(plain,0);
        if(!strcmp(kinds[kind],"plane")) damage(plain,4000);
        if(!strcmp(kinds[kind],"short")) write_file(plain,"KCT1",4);
        if(!strcmp(kinds[kind],"missing") || !strcmp(kinds[kind],"disc-first")) assert(f_unlink(plain)==FR_OK);
        if(record) damage(KUI_GAMES_COVERS_FOLDER "/VQ Game.kcv",70);
        test.active=true;
        kui_games_covers_cache_clear();
        if(!strcmp(kinds[kind],"disc-first"))
            assert(kui_games_art_preference_save(KUI_GAMES_ART_DISC_FIRST,log_line));
        const unsigned connects=test.connects,disconnects=test.disconnects,lines=test.damaged;
        assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel));
        assert(!result.cover && !result.stopped && !strcmp(result.path,game.path) && test.damaged==lines+1u);
        assert(test.connected && test.connects==connects && test.disconnects==disconnects && !test.files);
        const unsigned reads=test.block_reads;
        assert(kui_games_selected_cover(&game,KUI_COVER_SIZE_LARGE,pixels[0],&result,log_line,cancel) && !result.cover);
        assert(test.block_reads==reads && test.damaged==lines+1u);
        /* Its neighbour is unaffected, on the same session. */
        assert(kui_games_selected_cover(entry(&page,"Loose.gdi",&row),KUI_COVER_SIZE_LARGE,pixels[0],
            &result,log_line,cancel) && result.cover && test.connects==connects);
        assert(kui_games_storage_release());kui_games_storage_hold(false);
        printf("PASS damaged cover (%s): no cover, one log line, cached, session kept\n",kinds[kind]);
    }
    assert(kui_games_art_preference_save(KUI_GAMES_ART_DOWNLOADED_FIRST,log_line));
    /* A disc with its own artwork still shows it instead. */
    test.active=false;mounted(true);assert(f_unlink(twiddled)==FR_OK);mounted(false);test.active=true;
    struct kui_games_page page;struct kui_games_cover_result result;unsigned row;
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel));
    assert(kui_games_selected_cover(entry(&page,"Twiddled Game",&row),KUI_COVER_SIZE_LARGE,pixels[0],
        &result,log_line,cancel) && result.cover);
    check_split(pixels[0],KUI_COVER_LARGE);
}

/* Titles come from record headers alone; a later listing shows them with no
 * media reads; a second pass reads nothing; artwork reads still work. */
static void check_titles(void) {
    struct kui_games_scan_counts counts;scan(&counts,true);
    kui_games_cache_clear();kui_games_covers_cache_clear();kui_games_storage_hold(true);
    struct kui_games_page page;
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&page,log_line,cancel) && page.count==7);
    unsigned row;assert(strcmp(entry(&page,"Twiddled Game",&row)->title,"TWIDDLED GAME"));
    unsigned reads=test.block_reads,opens=test.record_opens,rows=0;
    for(unsigned i=0;i<page.count;i++) rows+=!page.entries[i].directory && !page.entries[i].disabled;
    assert(kui_games_prefetch_titles(&page,log_line,cancel));
    assert(test.record_opens-opens<=rows+1 && test.connected && !test.files);
    const unsigned header_reads=test.block_reads-reads;
    reads=test.block_reads;opens=test.record_opens;
    assert(!kui_games_prefetch_titles(&page,log_line,cancel));
    assert(reads==test.block_reads && opens==test.record_opens);
    struct kui_games_page again;
    assert(kui_games_list_rows("/Games",0,KUI_GAMES_VIEW_LIST,&again,log_line,cancel));
    assert(reads==test.block_reads && !strcmp(entry(&again,"Twiddled Game",&row)->title,"TWIDDLED GAME"));
    for(unsigned i=0;i<again.count;i++) assert(again.entries[i].title[0] && !again.entries[i].cover);
    struct kui_games_cover_result result;
    assert(kui_games_selected_cover(entry(&again,"Twiddled Game",&row),KUI_COVER_SIZE_LARGE,pixels[0],
        &result,log_line,cancel) && result.cover && test.block_reads-reads>header_reads/rows);
    assert(kui_games_storage_release());kui_games_storage_hold(false);
    printf("Title prefetch: %u rows, %u block reads for headers\n",rows,header_reads);
    puts("PASS title prefetch: headers only, later rows need no I/O, repeat reads nothing");
}

static void check_layout_save(void) {
    static const char *const faults[]={"open","write","short","sync","close","read","substitute"};
    assert(kui_games_library_save_view(KUI_GAMES_VIEW_LIST,log_line,cancel));
    for(unsigned i=0;i<sizeof(faults)/sizeof(faults[0]);i++) {
        test.view_fault=faults[i];
        assert(!kui_games_library_save_view(KUI_GAMES_VIEW_FLOW,log_line,cancel));
        assert(!test.files && !test.dirs && !test.connected);
        test.view_fault=NULL;
        assert(kui_games_library_save_view(KUI_GAMES_VIEW_FLOW,log_line,cancel));
        kui_games_covers_cache_clear();
        assert(kui_games_library_view(KUI_GAMES_VIEW_SAVED,log_line,cancel)==KUI_GAMES_VIEW_FLOW);
    }
    unsigned writes=test.writes;
    test.cancelled=true;
    assert(!kui_games_library_save_view(KUI_GAMES_VIEW_COMPACT,log_line,cancel));
    test.cancelled=false;
    assert(!kui_games_library_save_view(KUI_GAMES_VIEW_COUNT,log_line,cancel));
    assert(test.writes==writes && !test.files && !test.dirs && !test.connected);
    puts("PASS layout-only persistence: exact cold readback, open/write/short/sync/close/read/substitution failures and no-write cancel");
}
#if KUI_SCI2_NETWORK_GUI
static void check_sci2(bool stop) {
    struct kui_games_scan_review review={0};
    struct kui_games_scan_counts counts;
    struct kui_app_status status;
    if(stop)test.cancel_after=4;
    assert(kui_games_scan_begin(log_line) && kui_games_scan_active());
    assert(kui_games_scan_reviewed(&status,&counts,&review,false,progress,log_line,cancel)==!stop);
    assert(status.complete && status.stopped==stop && status.passed==!stop);
    assert(!kui_games_storage_active() && guarded && test.connected && !test.files && !test.dirs);
    if(!stop) {
        assert(counts.games==9 && counts.disc==5 && counts.user==1 && counts.none==3 && !counts.failed);
        kui_games_cache_clear();
        assert(kui_games_library_scan(KUI_GAMES_SCAN_ROOT,false,log_line,cancel));
        assert(kui_games_library_ready(KUI_GAMES_SCAN_ROOT));
        assert(kui_games_library_refresh("/Games/Fighting",log_line,cancel));
        assert(kui_games_library_ready("/Games/Fighting") && !test.files && !test.dirs);
    }
    assert(guarded && test.connects==1 && !test.disconnects);
    assert(!kui_games_scan_end() && !kui_games_scan_active() && !guarded);
    assert(!test.connected && test.disconnects==1 && !local_opens);
    kui_games_scan_forget(&review);
    unsigned kept=records();
    assert(stop ? kept>0 && kept<8 : kept==8);
}
static void check_local(void) {
    struct kui_games_scan_counts counts;
    struct kui_app_status status;
    assert(!kui_games_scan_active());
    if(!strcmp(test.fault,"local-busy")) {
        struct kui_storage_session other={0};
        assert(!kui_storage_session_open_media(&other,true));
        assert(!kui_games_scan(&status,&counts,progress,log_line,cancel));
        assert(status.complete && !status.passed && !status.stopped);
        assert(local_opens==1 && test.connects==1 && guarded && !test.disconnects && !test.writes);
        assert(!kui_storage_session_close(&other) && !guarded && test.disconnects==1);
        return;
    }
    if(!strcmp(test.fault,"local-early-stop")) {
        test.cancel_after=1;
        assert(!kui_games_scan(&status,&counts,progress,log_line,cancel));
        assert(status.complete && status.stopped && !status.passed);
        assert(!local_opens && !test.connects && !test.writes);
        return;
    }
    bool refuse=!strcmp(test.fault,"local-refused");
    bool release=!strcmp(test.fault,"local-release");
    bool stop=!strcmp(test.fault,"local-stop");
    if(stop || release)test.cancel_after=4;
    assert(kui_games_scan(&status,&counts,progress,log_line,cancel)==!(stop || release || refuse));
    assert(!kui_games_storage_active() && !guarded && !test.connected && !test.files && !test.dirs);
    assert(local_opens==1 && test.connects==1 && test.disconnects==1);
    assert(status.complete && status.stopped==stop && status.passed==!(stop || release || refuse));
    if(refuse)assert(!test.writes && !test.block_reads);
    else if(release) {
        assert(test.cancelled && status.errors && strstr(status.message,"release"));
        test.cancelled=false;
        assert(!kui_games_scan(&status,&counts,progress,log_line,cancel));
        assert(local_opens==1 && test.connects==1 && test.disconnects==1);
    } else if(!stop)assert(counts.games==9 && counts.disc==5 && counts.user==1 && !counts.failed);
}
#endif
static void check(const char *host) {
#if KUI_SCI2_NETWORK_GUI
    if(!strncmp(test.fault,"sci2",4)) {check_sci2(!strcmp(test.fault,"sci2-cancel"));return;}
    if(!strncmp(test.fault,"local",5)) {check_local();return;}
#endif
    if(!strncmp(test.fault,"review",6)) {check_review();return;}
    if(!strcmp(test.fault,"memory")) {check_memory();return;}
    if(!strcmp(test.fault,"replace-fail")) {check_replacement(host);return;}
    if(!strcmp(test.fault,"layout-save")) {check_layout_save();return;}
    if(!strcmp(test.fault,"session")) {check_session();return;}
    if(!strcmp(test.fault,"titles")) {check_titles();return;}
    if(!strcmp(test.fault,"damaged")) {check_damaged();return;}
    if(!strcmp(test.fault,"selected-cache")) {check_selected_cache();return;}
    if(!strncmp(test.fault,"format-",7)) {
        const char *expected_title = "GENERIC BOX ART";
        if(!strcmp(test.fault,"format-japanese")) expected_title = "すし";
        if(!strcmp(test.fault,"format-legacy-japanese")) expected_title = "ｱ";
        if(!strcmp(test.fault,"format-question-mark")) expected_title = "WHAT?";
        struct kui_games_scan_counts c;scan(&c,true);
        if(!strcmp(test.fault,"format-compressed")) {
            assert(c.games==1 && c.failed==1 && !c.disc && !c.none && !c.user && records()==0 && test.imports==1);return;
        }
        bool ambiguous=!strcmp(test.fault,"format-payloads"),lzo=!strcmp(test.fault,"format-zso-lzo");unsigned count=ambiguous?2u:1u;
        assert(c.games==count && c.disc==count && !c.none && !c.user && !c.failed && !c.duplicates && records()==count);
        struct kui_games_page page;
        assert(kui_games_list_covers(ambiguous?"/Games/Ambiguous":"/Games",0,KUI_GAMES_VIEW_LIST,&page,pixels,log_line,cancel));
        assert(page.count==count && page.total==count && !page.has_more);
        for(unsigned i=0;i<page.count;i++) {
            selected(&page,page.entries[i].name,KUI_COVER_SIZE_LARGE);
            assert(!page.entries[i].directory && page.entries[i].cover && !strcmp(page.entries[i].title,expected_title));
            check_split(pixels[i],KUI_COVER_LARGE);
            struct kui_games_detail detail;static uint16_t large[KUI_COVER_PIXELS];
            assert(kui_games_inspect_cover_codec(page.entries[i].path,lzo?KUI_ZSO_LZO1X:KUI_ZSO_LZ4,&detail,large,log_line,cancel));
            assert(detail.valid && detail.cover && detail.native_cd && detail.cd_image);
            assert(!strcmp(detail.title,expected_title));
            check_split(large,KUI_COVER_LARGE);
        }
        test.writes=0;scan(&c,true);
        if(lzo) {
            assert(c.disc==1 && !c.unchanged && !c.failed && test.writes);
            /* Same image/stamp: a changed explicit preference must be reread,
             * and a wrong codec must not trigger fallback to the working one. */
            struct kui_game_launch_settings choice={0};mounted(true);
            assert(kui_game_launch_settings_save("/Games/Format Game/selected.zso",&choice,log_line));mounted(false);
            scan(&c,true);assert(c.none==1 && !c.disc && !c.failed);
            choice.codec=KUI_ZSO_LZO1X;mounted(true);
            assert(kui_game_launch_settings_save("/Games/Format Game/selected.zso",&choice,log_line));mounted(false);
            scan(&c,true);assert(c.disc==1 && !c.none && !c.failed);
        } else assert(c.unchanged==count && !c.disc && !c.failed && !test.writes);
        return;
    }
    if(!strcmp(test.fault, "scan")) { check_scan(host); return; }
    struct kui_games_scan_counts c;
    if(!strcmp(test.fault, "cancel")) {
        test.cancel_after = 4; /* "Finding games", then during the third game. */
        scan(&c, false);
        assert(test.cancelled);
        unsigned kept = records();
        assert(kept >= 1 && kept < 8);
        return;
    }
    if(!strcmp(test.fault, "write-fail")) {
        scan(&c, true);
        assert(c.failed == 9 && c.disc + c.user + c.none == 0);
        struct kui_games_scan_review review={0};
        struct kui_app_status status;
        assert(kui_games_scan_reviewed(&status,&c,&review,false,progress,log_line,cancel));
        assert(c.failed==9 && status.errors==9 && review.count==KUI_GAMES_SCAN_DETAIL_CAP);
        kui_games_scan_forget(&review);
        assert(records() == 0);
        return;
    }
    assert(!strcmp(test.fault, "missing-root"));
    scan(&c, false);
    assert(c.games == 0);
}

int main(int argc, char **argv) {
    if(argc != 5) return 2;
    struct stat st; if(lstat(argv[1], &st) || !S_ISREG(st.st_mode) || st.st_size % 512) return 2;
    test.image = fopen(argv[1], "r+b"); assert(test.image);
    test.blocks = (uint64_t)st.st_size / 512; test.fault = argv[4];
    if(!strcmp(argv[3], "seed")) {
        mounted(true); seed(argv[2]); mounted(false);
    } else {
        assert(!strcmp(argv[3], "check"));
        test.active = true; check(argv[2]);
        assert(!test.files && !test.dirs && !test.connected && test.connects == test.disconnects);
    }
    kui_games_cache_clear();
    kui_games_covers_cache_clear();
    assert(!fclose(test.image));
    printf("PASS Games covers %s %s\n", argv[3], test.fault);
    return 0;
}
