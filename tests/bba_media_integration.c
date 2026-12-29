/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the Games worker, release matching, media conversion, cache and
 * two card filesystems. A synthetic HTTPS origin supplies original test media. */
#define _POSIX_C_SOURCE 200809L
#include "kui/internet.h"
#include "kui/compact_cover.h"
#include "kui/artwork_validators.h"
#include "kui/hover_clip.h"
#include "kui/internet_cover.h"
#include "kui/games_covers.h"
#include "kui/games_media.h"
#include "kui/games_library.h"
#include "kui/games_media_storage.h"
#include "kui/games_storage.h"
#include "kui/media.h"
#include "kui/media_container.h"
#include "kui/media_download.h"
#include "kui/storage.h"
#if KUI_SCI2_NETWORK_GUI
#include "kui/cd_audio.h"
#include "kui/media_scan_report.h"
#include "kui/music.h"
#include "kui/vmu_backing.h"
#include "diskio.h"
#include "platform.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static FILE *card;
static uint64_t sectors;
static bool count_cleanup_reads;
static unsigned read_calls,read_sectors;
/* Reads from "Updating the game list..." to the next progress message. */
static unsigned refresh_from,refresh_reads;
static unsigned cleanup_sectors_read;
static const char *fixtures;
static bool card_open;
/* The card refuses a new game list, so the scan keeps the old one. */
static bool refuse_list;
/* Every read fails, for an answer that is not "no such file". */
static bool fail_reads;
#if KUI_SCI2_NETWORK_GUI
static struct {
    bool active, paused;
    unsigned opens, closes, pauses;
    unsigned connects, reads, writes, legacy_writes;
    struct kui_vmu_sd_identity pin;
    bool failed, armed, after_network;
    unsigned timeouts;
    bool preview, delayed, late, cancel_clip, stall_clip, block_next, blocked;
    unsigned preview_calls;
} guard;
#endif
static const char *blocked_preview_unlink;
FRESULT __real_f_unlink(const TCHAR *path);
FRESULT __wrap_f_unlink(const TCHAR *path) {
    if(count_cleanup_reads) assert(!kui_media_read_cache_active());
    if(blocked_preview_unlink && !strcmp(path,blocked_preview_unlink)) return FR_DENIED;
    return __real_f_unlink(path);
}
static unsigned covers, small_requests, pages, clips, connections;
static unsigned art_revision, conditional_bodies, unchanged_responses;
static bool used_small, large_source;
static size_t origin_bytes;
static const char opaque_url[]="https://fixtures.invalid/covers/13284?region=us";

bool __real_kui_internet_cover_url(const struct kui_games_disc_identity *id, char *url, size_t cap);
bool __wrap_kui_internet_cover_url(const struct kui_games_disc_identity *id, char *url, size_t cap) {
    if(!large_source) return __real_kui_internet_cover_url(id,url,cap);
    if(sizeof(opaque_url)>cap) return false;
    memcpy(url,opaque_url,sizeof(opaque_url));
    return true;
}
void kui_test_start_scan_heap(void);
size_t kui_test_stop_scan_heap(void);
static bool stall_page;
static bool revolt,bmx,bmx_stall,observed_stall,observed_wait;
static bool bmx_exhaust,bmx_resume,observed_resume;
static unsigned direct_pages;
static unsigned manual_retries,manual_copies;
static bool stopping,cancel_page,completed_prefix,missing_pages,fail_clip;
static unsigned pdfs, damaged_sources;
/* One file of the origin fails after some bytes, or the card is truly full. */
static struct {
    bool on, card_full;
    const char *url;
    enum kui_http_result result;
    unsigned at, requests;
} origin_fault;
static const char *release_url, *book_url;
static unsigned page_count;

static void log_line(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    putchar('\n');
}
static uint64_t blocks(void *unused) { (void)unused; return sectors; }
static int read_blocks(void *ctx, uint32_t block, size_t count, uint8_t *data) {
#if KUI_SCI2_NETWORK_GUI
    if(guard.active) {
        assert(!guard.failed);
        ++guard.reads;
        /* Fail the physical read inside the asset's directory lookup.
         * Use the real diskio error path, including mount invalidation. */
        if(guard.armed && guard.timeouts && kui_media_read_cache_active()) {
            --guard.timeouts;
            guard.failed=true;
            return -1;
        }
    }
#endif
    if(fail_reads) return -1;
    ++read_calls;read_sectors+=(unsigned)count;
    if(count_cleanup_reads) {
        if(count>1) assert(!kui_media_read_cache_active());
        cleanup_sectors_read+=(unsigned)count;
    }
    return fseeko(ctx, (off_t)block*512, SEEK_SET) || fread(data, 512, count, ctx) != count;
}
static int write_blocks(void *ctx, uint32_t block, size_t count, const uint8_t *data) {
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.blocked);
    if(guard.active) {
        assert(!guard.failed);
        if(guard.block_next) {
            assert(guard.preview);
            guard.blocked=guard.failed=true;
            return -1;
        }
        if(guard.preview && guard.delayed) guard.late=true;
        ++guard.writes;
    }
    else ++guard.legacy_writes;
#endif
    return fseeko(ctx, (off_t)block*512, SEEK_SET) || fwrite(data, 512, count, ctx) != count;
}
static int sync_blocks(void *ctx) { return fflush(ctx); }
unsigned kui_storage_active(void) { return KUI_STORAGE_SCI; }
bool kui_sd_connect(void) {
    assert(!card_open);
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.active);
    ++guard.connects;
#endif
    card_open = true;
    struct kui_media_ops media = {card, blocks, read_blocks, write_blocks, sync_blocks};
    kui_media_set(&media);
    return true;
}
void kui_sd_disconnect(void) {
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.active);
#endif
    assert(card_open); card_open = false; kui_media_set(NULL);
}

struct kui_internet { bool online; };
static struct kui_internet mock;
#if KUI_SCI2_NETWORK_GUI
/* Only the physical bus and audio hardware are simulated here. The real
 * storage owner, FatFs mount, network worker and publication code run. */
bool kui_cancelled(void) { return stopping; }
unsigned kui_storage_selected(void) { return KUI_STORAGE_SCI; }
bool kui_disc_read_pending(void *ctx) { (void)ctx; return false; }
bool kui_disc_reset_required(void) { return false; }
bool kui_cd_audio_owns_drive(void) { return false; }
void kui_music_status_copy(struct kui_music_status *out) {
    *out=(struct kui_music_status){.enabled=true,.loaded=true,.playing=!guard.paused,.paused=guard.paused};
}
void kui_music_pause(void) {
    assert(guard.blocked && !guard.paused && !guard.active);
    guard.paused=true;
    ++guard.pauses;
}
void kui_music_resume(void) {
    assert(0); /* A retry or Stop must not select or restart a song. */
}
bool kui_sci2_preview_wait(bool enable) {
    assert(guard.active && !guard.paused && guard.preview!=enable);
    guard.preview=enable;
    if(!enable) return guard.late;
    ++guard.preview_calls;
    guard.late=false;
    return false;
}
const char *kui_sci2_failure(void) {
    return guard.blocked?"TX poll timeout w=3361 1500ms":guard.failed?"SCI2 read / timeout":"";
}
void kui_sci2_reset_failure(void) { assert(!guard.active); guard.failed=false; }
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {
    return guard.active?&guard.pin:NULL;
}
bool kui_sci2_storage_blocked(void) { return guard.active || guard.blocked; }
bool kui_sci2_ftp_open(void) {
    assert(card_open && !guard.paused && !guard.active && !mock.online);
    kui_sd_disconnect(); /* The gate consumes the original connection. */
    struct kui_media_ops media={card,blocks,read_blocks,write_blocks,sync_blocks};
    kui_media_set(&media);
    card_open=guard.active=true;
    guard.pin=(struct kui_vmu_sd_identity){.cid={0x54,0x31},.sectors=sectors,.high_capacity=true};
    assert(!disk_initialize(0)); /* Real gate returns with the volume selected. */
    ++guard.opens;
    return true;
}
bool kui_sci2_capture_close(void) {
    assert(guard.active && card_open && !guard.paused && !mock.online && !guard.preview);
    assert(f_mount(NULL,"0:",0)==FR_OK && !fflush(card));
    kui_media_set(NULL);
    card_open=guard.active=false;
    ++guard.closes;
    return !guard.failed; /* Failed session, but a safe release and restore. */
}
#endif
struct kui_internet *kui_internet_open(enum kui_internet_route route,kui_log_fn log,kui_cancel_fn cancel,char problem[128]) {
    (void)log;(void)problem;
#if KUI_SCI2_NETWORK_GUI
    assert(guard.active && !guard.paused);
    assert(route==(bmx?KUI_INTERNET_BBA:KUI_INTERNET_AUTO));
#else
    assert(route==KUI_INTERNET_AUTO);
#endif
    assert(!cancel() && card_open && !mock.online);
    ++connections;
    mock.online=true;
    return &mock;
}
const char *kui_internet_adapter(const struct kui_internet *s) {assert(s==&mock && s->online);return "Fixture";}
const char *kui_internet_problem(const struct kui_internet *s) {assert(s==&mock && s->online);
    return !origin_fault.on?"":origin_fault.card_full?"Cannot save downloaded media to storage":"Website returned HTTP 403";}
void kui_internet_close(struct kui_internet *s) {
#if KUI_SCI2_NETWORK_GUI
    assert(guard.active && !guard.paused);
#endif
    assert(s==&mock && s->online);s->online=false;
}

enum kui_http_result kui_internet_get_prefix(struct kui_internet *s,const char *url,uint32_t limit,
        kui_http_write_fn write,void *ctx,kui_http_progress_fn progress,void *progress_ctx,
        bool (*complete)(void *ctx)) {
    assert(!revolt && !bmx); /* These scans must use only the page requests below. */
    assert(s==&mock && s->online && card_open && !stopping && !strncmp(url,"https://",8));
#if KUI_SCI2_NETWORK_GUI
    assert(guard.preview==(strstr(url,".ogv")!=NULL));
#endif
    const char *asset=NULL;
    if(large_source && !strcmp(url,opaque_url)) {
        asset="origin"; ++covers;
    } else if(strstr(url,"_thumb.jpg")) {
        char path[4096];
        ++small_requests;
        assert(snprintf(path,sizeof(path),"%s/small.jpg",fixtures) < (int)sizeof(path));
        if(access(path,R_OK)) return KUI_HTTP_MISSING;
        used_small=true;
        asset="small.jpg"; ++covers;
    } else if(strstr(url,"Named_Boxarts/") && strstr(url,release_url) && strstr(url,".png")) {
        asset=art_revision==2?"custom.png":"box.png";++covers;
    } else if(strstr(url,book_url) && strstr(url,"_w512.jpg")) {
        ++pages;
        if(missing_pages) return KUI_HTTP_MISSING;
        asset="page.jpg";
    } else if(strstr(url,"skies_arcadia.pdf")) {
        asset="original.pdf"; ++pdfs;
    } else if(origin_fault.on && strstr(url,"/SegaDreamcastVideoSnaps/") && strstr(url,"Evolution%202")) {
        asset="clip.ogv";++origin_fault.requests;
    } else if(strstr(url,"/SegaDreamcastVideoSnaps/") && strstr(url,"Evolution%202") && strstr(url,".ogv")) {
        /* A successful, complete HTTP response containing unplayable media. */
        static const char broken[]="OggS truncated response saved by the provider";
        assert(write(ctx,broken,sizeof(broken)) && complete && !complete(ctx));
        ++damaged_sources;
        return KUI_HTTP_OK;
    } else if(strstr(url,"/SegaDreamcastVideoSnaps/") && strstr(url,release_url) && strstr(url,".ogv")) {
        asset="clip.ogv";++clips;
        if(fail_clip) return KUI_HTTP_CONNECT_FAILED;
    }
    if(!asset)fprintf(stderr,"Unexpected origin URL: %s\n",url);
    assert(asset);
    char path[4096];
    int n=snprintf(path,sizeof(path),"%s/%s",fixtures,asset);
    assert(n>0 && (size_t)n<sizeof(path));
    FILE *f=fopen(path,"rb");
    struct stat st;
    assert(f && !fstat(fileno(f),&st) && st.st_size>0);
    if((uint64_t)st.st_size>limit) {
        assert(!fclose(f));
        return KUI_HTTP_TOO_LARGE;
    }
    if(large_source) origin_bytes=(size_t)st.st_size;
    uint32_t received=0,total=(uint32_t)st.st_size;
    unsigned char bytes[317];
    while(received<total) {
        if(origin_fault.url && strstr(url,origin_fault.url) && received>=origin_fault.at) {
            assert(!fclose(f));
            return origin_fault.result;
        }
        size_t size=fread(bytes,1,sizeof(bytes),f);
        assert(size);
        if(!write(ctx,bytes,size)) {
            if(origin_fault.card_full) {
                assert(!fclose(f));
                return KUI_HTTP_WRITE_FAILED;
            }
#if KUI_SCI2_NETWORK_GUI
            assert(guard.blocked && received && guard.preview && !fclose(f));
            return KUI_HTTP_WRITE_FAILED;
#else
            assert(0);
#endif
        }
        received+=(uint32_t)size;
        if(progress)progress(progress_ctx,received,total);
#if KUI_SCI2_NETWORK_GUI
        if(guard.preview && guard.stall_clip) guard.block_next=true;
        if(guard.preview && guard.cancel_clip) {
            stopping=true;
            assert(!fclose(f));
            return KUI_HTTP_STOPPED;
        }
#endif
        if(complete && complete(ctx)) {
            assert(asset && !strcmp(asset,"clip.ogv") && received<total);
            completed_prefix=true;
            break;
        }
        /* The previous run cancelled page 1. Stall the next run halfway
         * through page 2, across a sector, then retry the same URL. */
        if(stall_page && pages==3 && !strcmp(asset,"page.jpg") && received>512) {
            assert(received<total && strstr(url,"/n1_w512.jpg"));
            stall_page=false;
            assert(!fclose(f));
            return KUI_HTTP_IDLE_TIMEOUT;
        }
        if(cancel_page && asset[0]=='p') {
            cancel_page=false;stopping=true;
            assert(!fclose(f));
            return KUI_HTTP_STOPPED;
        }
    }
    assert(!fclose(f));
    return KUI_HTTP_OK;
}
enum kui_http_result kui_internet_get(struct kui_internet *s,const char *url,uint32_t limit,
        kui_http_write_fn write,void *ctx,kui_http_progress_fn progress,void *progress_ctx) {
    return kui_internet_get_prefix(s,url,limit,write,ctx,progress,progress_ctx,NULL);
}
bool kui_internet_page_close(struct kui_http_page_link **link) {
    assert(link && !*link);
    return true;
}
enum kui_http_result kui_internet_get_manual_page(struct kui_internet *s,const char *url,uint32_t limit,
        kui_http_write_fn write,void *ctx,kui_http_progress_fn progress,void *progress_ctx,
        struct kui_http_page *page) {
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.preview);
#endif
    if(!revolt && !bmx) {
        enum kui_http_result result=kui_internet_get(s,url,limit,write,ctx,progress,progress_ctx);
        if(page && page->final_url && page->capacity)page->final_url[0]=0;
        return result;
    }
    assert(s==&mock && s->online && card_open && !stopping && page);
    /* Only the interrupted page can repeat. A failed direct request must
     * return to the canonical route, without skipping any earlier pages. */
    unsigned interrupted=revolt?2:bmx_stall?11:0;
    unsigned index=bmx_resume ? pages+10 : pages-(interrupted && pages>=interrupted);
    bool direct=bmx && pages && (!bmx_stall || pages<11);
    assert(index<(revolt?12u:17u) && page->direct==direct);
    if(interrupted && pages==interrupted) assert(!page->retryable);
    if(direct) {assert(page->retryable);++direct_pages;}
    ++pages;
    const char *prefix="https://ia800809.us.archive.org/BookReader/BookReaderImages.php?"
        "id=Dave_Mirra_Freestyle_BMX_2000_U&itemPath=%2F13%2Fitems%2FDave_Mirra_Freestyle_BMX_2000_U"
        "&server=ia800809.us.archive.org&page=";
    char expected[320],path[4096];
    snprintf(expected,sizeof(expected),"%sn%u_w512.jpg",direct?prefix:bmx?
        "https://archive.org/download/Dave_Mirra_Freestyle_BMX_2000_U/page/":
        "https://archive.org/download/Re-Volt_1999_U/page/",index);
    assert(!strcmp(url,expected));
    assert(snprintf(path,sizeof(path),"%s/%s-%u.jpg",fixtures,bmx?"bmx":"revolt",index)<(int)sizeof(path));
    FILE *file=fopen(path,"rb");
    struct stat st;
    assert(file && !fstat(fileno(file),&st) && st.st_size>0 && st.st_size<=limit && progress);
    const unsigned size=(unsigned)st.st_size;
    if(revolt) assert(size==56410);
    if(bmx && index==10) assert(size==65186);
    const unsigned delivered=(pages==interrupted || (bmx_exhaust && pages==12)) ?
        (revolt?17796:1024) : size;
    if(bmx) {
        assert(page->status);
        page->status(progress_ctx,KUI_HTTP_PAGE_WAIT,7);
    }
    unsigned char bytes[2048];
    for(unsigned pos=0;pos<delivered;) {
        unsigned n=delivered-pos;
        if(n>sizeof(bytes))n=sizeof(bytes);
        assert(fread(bytes,1,n,file)==n && write(ctx,bytes,n));
        pos+=n;
        progress(progress_ctx,pos,size);
    }
    assert(delivered<size || fgetc(file)==EOF);
    assert(!fclose(file));
    if(bmx) {
        /* No saved final URL for this simulated stall. Exercise the public
         * retry and its final-attempt counters in the durable report. */
        assert(page->stats);
        *page->stats=(struct kui_http_page_stats){
            .host="ia800809.us.archive.org",.bytes=delivered,.total=size,
            .elapsed_ms=delivered<size?(page->retryable?22000:52000):7000,.reused=direct};
    }
    if(page->final_url && page->capacity) {
        page->final_url[0]=0;
        if(bmx && (pages==1 || direct) && delivered==size) {
            int n=snprintf(page->final_url,page->capacity,"%sn%u_w512.jpg",prefix,index);
            assert(n>0 && (size_t)n<page->capacity);
        }
    }
    if(bmx && delivered<size) page->status(progress_ctx,KUI_HTTP_PAGE_RECEIVE,20);
    return delivered<size ? KUI_HTTP_IDLE_TIMEOUT : KUI_HTTP_OK;
}
enum kui_http_result kui_internet_get_conditional(struct kui_internet *s,const char *url,uint32_t limit,
        kui_http_write_fn sink,void *ctx,kui_http_progress_fn progress,void *progress_ctx,
        const struct kui_http_validators *known,struct kui_http_validators *received) {
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.preview);
#endif
    memset(received,0,sizeof(*received));
    if(art_revision) {
        if(strstr(url,"_thumb.jpg")) return KUI_HTTP_MISSING;
        const char *tag=art_revision==2?"\"green\"":"\"original\"";
        strcpy(received->etag,tag);
        struct kui_sha256 hash;kui_sha256_init(&hash);kui_sha256_update(&hash,url,strlen(url));
        kui_sha256_digest(&hash,received->resource);
        if(known && !strcmp(known->etag,tag) && !memcmp(known->resource,received->resource,sizeof(known->resource))) {
            ++unchanged_responses; return KUI_HTTP_NOT_MODIFIED;
        }
        ++conditional_bodies;
    }
    return kui_internet_get(s,url,limit,sink,ctx,progress,progress_ctx);
}
static bool cancelled(void) { return stopping; }
static void report(const struct kui_app_status *s) {
    static char previous[sizeof(s->message)];
    if(revolt && s->done==17796 && s->total==56410) {
        assert(strstr(s->message,"Manual page 2 of 12"));
        observed_stall=true;
    }
    if(bmx && pages==11 && !s->done && !s->total && strstr(s->lines[1],"7s elapsed")) {
        assert(strstr(s->message,"Manual page 11 of 17"));
        observed_wait=true;
    }
    if(bmx_stall && pages==11 && strstr(s->lines[1],"20s elapsed")) {
        assert(observed_wait && s->done==1024 && s->total==65186);
        assert(strstr(s->message,"Manual page 11 of 17"));
        observed_stall=true;
    }
    if(strcmp(previous,s->message)) {
        if(!strcmp(previous,"Updating the game list...")) refresh_reads=read_calls-refresh_from;
        refresh_from=read_calls;
        if((revolt && strstr(s->message,"Retrying page 2 of 12")) ||
           (bmx && strstr(s->message,"Retrying page 11 of 17"))) {
            assert(observed_stall && !s->done && !s->total);
            ++manual_retries;
        }
        if(strstr(s->message,"Resuming page")) {
            assert(bmx_resume && !pages && !observed_resume && !s->done && !s->total);
            assert(strstr(s->message,"Resuming page 11 of 17"));
            observed_resume=true;
        }
        if(revolt && strstr(s->message,"Copying manual")) ++manual_copies;
        snprintf(previous,sizeof(previous),"%s",s->message);
        puts(previous);
    }
}
static void scan_media(const struct kui_games_media_job *job,struct kui_app_status *out,
                       kui_app_progress_fn progress) {
#if KUI_SCI2_NETWORK_GUI
    /* Match the worker's release of the browsing session before this job. */
    assert(kui_games_storage_release() && !card_open && !guard.active && !guard.paused);
    unsigned before=guard.opens, pauses=guard.pauses, connects=guard.connects, reads=guard.reads;
    unsigned writes=guard.writes, reports=guard.legacy_writes, before_pages=pages;
    unsigned attempts=guard.preview_calls;
#endif
    kui_games_media_run(job,out,log_line,cancelled,progress);
#if KUI_SCI2_NETWORK_GUI
    assert(!mock.online && !card_open && !guard.active && !guard.paused);
    assert(guard.opens==before+1 && guard.closes==guard.opens);
    assert(guard.pauses==pauses);
    assert(guard.reads>reads);
    if(!(job->kinds & KUI_GAMES_MEDIA_PREVIEW)) assert(guard.preview_calls==attempts);
    if(out->passed && pages>before_pages) assert(guard.writes>writes);
    /* Exactly two legacy connections through this mock: one consumed by
     * the guard and one for the report after restoring the original bus. */
    assert(guard.connects==connects+2 && guard.legacy_writes>reports && kui_media_report_saved());
#endif
}
static void verify_media(const struct kui_games_entry *e, enum kui_media_kind kind, unsigned count) {
    char owner[KUI_GAMES_FILE_CAP],path[KUI_GAMES_FILE_CAP];
    FIL file;
    struct kui_media_index index;
    assert(kui_media_file_path(e,kind,owner) && kui_media_resolve(owner,path)==FR_OK);
    assert(f_open(&file,path,FA_READ)==FR_OK);
    assert(kui_media_container_index(&file,kind==KUI_MEDIA_MANUAL,&index));
    assert(index.count==count && f_close(&file)==FR_OK);
}

/* The test fixture has one ungrouped game named "Local Game". */
#define RECORD_PATH KUI_GAMES_COVERS_FOLDER "/Local Game.kcv"
#define LOOSE_PATH KUI_GAMES_COVERS_FOLDER "/Local Game.png"
#define PIXEL_BYTES (KUI_COVER_FILE_BYTES - KUI_COVER_HEADER_BYTES)

static void copy_fixture(const char *name, const char *to) {
    char path[4096];
    assert(snprintf(path,sizeof(path),"%s/%s",fixtures,name) < (int)sizeof(path));
    FILE *src=fopen(path,"rb");
    FIL dst;
    assert(src && f_open(&dst,to,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK);
    uint8_t buf[4096];
    size_t n;
    while((n=fread(buf,1,sizeof(buf),src))) {
        UINT wrote=0;
        assert(f_write(&dst,buf,(UINT)n,&wrote)==FR_OK && wrote==n);
    }
    assert(!ferror(src) && !fclose(src) && f_close(&dst)==FR_OK);
}

static void cover_only(struct kui_games_media_job *job, bool expect_fetch) {
    unsigned previous=covers, attempts=small_requests, opens=connections;
    struct kui_app_status status;
    job->all=false;
    job->kinds=KUI_GAMES_MEDIA_ART;
    scan_media(job,&status,report);
    assert(status.passed && covers==previous+(expect_fetch?1u:0u) && !card_open && !mock.online);
    if(!expect_fetch) assert(small_requests==attempts);
    assert(connections==opens+(expect_fetch?1u:0u));
}

static void offline_scan(void) {
    struct kui_app_status status;
    struct kui_games_scan_counts counts;
    kui_games_covers_cache_clear();
    assert(kui_games_scan(&status,&counts,report,log_line,cancelled) && counts.games==1u);
}

static void visible_pixels(const struct kui_games_entry *game, uint16_t *all) {
    struct kui_games_cover_result cover;
    for(enum kui_cover_size size=KUI_COVER_SIZE_LARGE;size<=KUI_COVER_SIZE_SMALL;++size) {
        unsigned edge=kui_cover_edge(size);
        assert(kui_games_selected_cover(game,size,all,&cover,log_line,cancelled) && cover.cover);
        all+=edge*edge;
    }
}

static void assert_new_layout(const struct kui_games_entry *game, const uint16_t *pixels) {
    char compact[KUI_GAMES_FILE_CAP], legacy[KUI_GAMES_FILE_CAP];
    FILINFO info;
    assert(kui_media_file_path(game,KUI_MEDIA_COVER,compact) && strstr(compact,".kct"));
    assert(kui_games_media_path(game->path,KUI_DOWNLOADED_COVERS,"png",legacy,sizeof(legacy)));
    assert(f_stat(legacy,&info)==FR_NO_FILE);
    assert(f_stat(RECORD_PATH,&info)==FR_OK && info.fsize==KUI_COVER_HEADER_BYTES);
    DIR directory;
    unsigned assets=0;
    assert(f_opendir(&directory,KUI_DOWNLOADED_COVERS)==FR_OK);
    while(true) {
        assert(f_readdir(&directory,&info)==FR_OK);
        if(!info.fname[0]) break;
        assert(!strcmp(info.fname,strrchr(compact,'/')+1));
        ++assets;
    }
    assert(assets==1 && f_closedir(&directory)==FR_OK);
    FIL file;
    uint8_t head[16], sample[1024];
    UINT got;
    assert(f_open(&file,compact,FA_READ)==FR_OK && f_size(&file)==sizeof(head)+PIXEL_BYTES);
    assert(f_read(&file,head,sizeof(head),&got)==FR_OK && got==sizeof(head));
    assert(!memcmp(head,"KCT1",4));
    for(unsigned at=0;at<PIXEL_BYTES;) {
        UINT n=PIXEL_BYTES-at<sizeof(sample) ? PIXEL_BYTES-at : sizeof(sample);
        assert(f_read(&file,sample,n,&got)==FR_OK && got==n);
        for(unsigned i=0;i<n;i+=2)
            assert((uint16_t)(sample[i] | sample[i+1]<<8)==pixels[(at+i)/2]);
        at+=n;
    }
    assert(f_close(&file)==FR_OK);
}

/* Model an installed, complete old-format download. Send no new request when
 * migrating the full-sized source, even if a valid old cache already exists. */
static void seed_old_download(const struct kui_games_entry *game) {
    char compact[KUI_GAMES_FILE_CAP], legacy[KUI_GAMES_FILE_CAP];
    FIL source, record;
    UINT n;
    uint8_t header[KUI_COVER_HEADER_BYTES], bytes[4096];
    struct kui_cover_record old;
    assert(kui_games_media_path(game->path,KUI_DOWNLOADED_COVERS,"png",legacy,sizeof(legacy)));
    assert(kui_media_file_path(game,KUI_MEDIA_COVER,compact));
    copy_fixture("box.png",legacy);
    FILINFO info;
    assert(f_stat(legacy,&info)==FR_OK);
    assert(f_open(&record,RECORD_PATH,FA_READ|FA_WRITE)==FR_OK);
    assert(f_read(&record,header,sizeof(header),&n)==FR_OK && n==sizeof(header));
    assert(kui_cover_header_decode(&old,header));
    old.source=KUI_COVER_SOURCE_USER;
    old.user=(struct kui_cover_stamp){info.fsize,info.fdate,info.ftime};
    assert(kui_cover_header_encode(header,&old) && f_lseek(&record,0)==FR_OK);
    assert(f_write(&record,header,sizeof(header),&n)==FR_OK && n==sizeof(header));
    assert(f_open(&source,compact,FA_READ)==FR_OK && f_lseek(&source,16)==FR_OK);
    do {
        UINT wrote;
        assert(f_read(&source,bytes,sizeof(bytes),&n)==FR_OK);
        assert(f_write(&record,bytes,n,&wrote)==FR_OK && wrote==n);
    } while(n==sizeof(bytes));
    assert(f_size(&record)==KUI_COVER_FILE_BYTES);
    assert(f_close(&source)==FR_OK && f_close(&record)==FR_OK && f_unlink(compact)==FR_OK);
    printf("Previous on-card cover %lu bytes; compact cover %u bytes including metadata\n",
           (unsigned long)(info.fsize+KUI_COVER_FILE_BYTES), (unsigned)(16u+PIXEL_BYTES+KUI_COVER_HEADER_BYTES));
}

static void art_preference(enum kui_games_art_preference value) {
    enum kui_games_art_preference loaded;
    assert(kui_games_art_preference_save(value,log_line));
    assert(kui_games_storage_release());
    kui_games_covers_cache_clear();
    assert(kui_games_art_preference_get(&loaded,log_line) && loaded == value);
}

static void check_sources(const struct kui_games_entry *game,const uint16_t *download) {
    static uint16_t actual[PIXEL_BYTES/2];
    unsigned mid=KUI_COVER_PIXELS/2+KUI_COVER_LARGE/2;
    enum kui_games_art_preference loaded;
    assert(kui_games_art_preference_get(&loaded,log_line) && loaded==KUI_GAMES_ART_DOWNLOADED_FIRST);
    /* Model an existing card with only the internet download and its header. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FRESULT r=f_unlink(KUI_GAMES_COVERS_FOLDER "/Local Game.kcd");
    assert((r==FR_OK || r==FR_NO_FILE) && kui_games_storage_release());
    art_preference(KUI_GAMES_ART_DISC_FIRST);
    visible_pixels(game,actual);
    assert(actual[mid]==0x001f && memcmp(actual,download,sizeof(actual)));
    struct kui_games_detail detail;
    assert(kui_games_inspect_cover(game->path,&detail,actual,log_line,cancelled));
    assert(detail.cover && actual[mid]==0x001f);

    /* Remove the synthetic texture directory entry, as on a disc without
     * 0GDTEX, then restore its exact original bytes. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL track;
    UINT got;
    const FSIZE_t root_at=20u*2352u+16u;
    uint8_t sector[2048];
    assert(f_open(&track,"0:/Games/Local Game/track03.bin",FA_READ|FA_WRITE)==FR_OK);
    assert(f_lseek(&track,root_at)==FR_OK && f_read(&track,sector,sizeof(sector),&got)==FR_OK && got==sizeof(sector));
    unsigned offset=0;
    while(offset+10<sizeof(sector) && memcmp(sector+offset,"0GDTEX.PVR",10)) offset++;
    assert(offset+10<sizeof(sector) && f_lseek(&track,root_at+offset)==FR_OK);
    assert(f_write(&track,"X",1,&got)==FR_OK && got==1 && f_close(&track)==FR_OK);
    assert(f_unlink(KUI_GAMES_COVERS_FOLDER "/Local Game.kcd")==FR_OK && kui_games_storage_release());
    kui_games_covers_content_clear();
    visible_pixels(game,actual);
    assert(!memcmp(actual,download,sizeof(actual)));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FILINFO info;
    assert(f_stat(KUI_GAMES_COVERS_FOLDER "/Local Game.kcd",&info)==FR_OK && info.fsize==KUI_COVER_HEADER_BYTES);
    assert(f_open(&track,"0:/Games/Local Game/track03.bin",FA_WRITE)==FR_OK && f_lseek(&track,root_at+offset)==FR_OK);
    assert(f_write(&track,"0",1,&got)==FR_OK && got==1 && f_close(&track)==FR_OK);
    assert(f_unlink(KUI_GAMES_COVERS_FOLDER "/Local Game.kcd")==FR_OK && kui_games_storage_release());

    art_preference(KUI_GAMES_ART_DOWNLOADED_FIRST);
    visible_pixels(game,actual);
    assert(!memcmp(actual,download,sizeof(actual)));
    assert(kui_games_inspect_cover(game->path,&detail,actual,log_line,cancelled));
    assert(detail.cover && !memcmp(actual,download,KUI_COVER_PIXELS*2u));
    /* Regional sets can both contain a selector named "Local Game".
     * The second is scanned independently and cannot change the first. */
    struct kui_games_entry second=*game;
    strcpy(second.path,"/KUI/Regional/Local Game/disc.gdi");
    bool present=true;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_games_prepare_media_cover(&second,&present,NULL,log_line,cancelled) && !present);
    assert(kui_games_storage_release());
    visible_pixels(&second,actual);
    assert(actual[mid]==0xffe0);
    assert(kui_games_inspect_cover(second.path,&detail,actual,log_line,cancelled) && detail.cover);
    assert(actual[mid]==0xffe0 && !strcmp(detail.title,"OTHER REGION"));
    visible_pixels(game,actual);
    assert(!memcmp(actual,download,sizeof(actual)));
    /* Temporarily missing master: show disc art, then pick up the restored
     * preferred source even when the console's art cache is warm. */
    char master[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(game,KUI_MEDIA_COVER,master));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename(master,KUI_DOWNLOADED_COVERS "/held.kct")==FR_OK && kui_games_storage_release());
    kui_games_covers_content_clear();
    visible_pixels(game,actual);
    assert(actual[mid]==0x001f);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename(KUI_DOWNLOADED_COVERS "/held.kct",master)==FR_OK && kui_games_storage_release());
    visible_pixels(game,actual);
    assert(!memcmp(actual,download,sizeof(actual)));
}

static void expect_cover_owner(const struct kui_games_entry *entry,enum kui_games_media_cover_state expected) {
    enum kui_games_media_cover_state state;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_games_prepare_media_cover_state(entry,&state,NULL,log_line,cancelled) && state==expected);
    assert(kui_games_storage_release());
}

static void exercise_cover(struct kui_games_media_job *job, const char *thumbs) {
    static uint16_t reference[PIXEL_BYTES/2], after[PIXEL_BYTES/2];
    const struct kui_games_entry *game=&job->selected;
    visible_pixels(game,reference);
    expect_cover_owner(game,KUI_GAMES_MEDIA_COVER_MANAGED);
    check_sources(game,reference);
    if(thumbs) {
        FILE *out=fopen(thumbs,"wb");
        assert(out);
        for(unsigned i=0;i<PIXEL_BYTES/2;++i)
            assert(fputc(reference[i]&255,out)!=EOF && fputc(reference[i]>>8,out)!=EOF);
        assert(!fclose(out));
    } else assert(reference[KUI_COVER_PIXELS/2+KUI_COVER_LARGE/2]==0xf800);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert_new_layout(game,reference);
    assert(f_unlink(RECORD_PATH)==FR_OK && kui_games_storage_release());
    offline_scan();
    visible_pixels(game,after);
    assert(!memcmp(reference,after,sizeof(after)));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert_new_layout(game,reference);
    if(!used_small) {
        seed_old_download(game);
        assert(kui_games_storage_release());
        art_preference(KUI_GAMES_ART_DISC_FIRST);
        visible_pixels(game,after);
        assert(after[KUI_COVER_PIXELS/2+KUI_COVER_LARGE/2]==0x001f);
        cover_only(job,false);
        art_preference(KUI_GAMES_ART_DOWNLOADED_FIRST);
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        assert_new_layout(game,reference);
    }
    copy_fixture("custom.png",LOOSE_PATH);
    assert(kui_games_storage_release());
    offline_scan();
    expect_cover_owner(game,KUI_GAMES_MEDIA_COVER_OWNER);
    art_preference(KUI_GAMES_ART_DISC_FIRST);
    visible_pixels(game,after);
    assert(after[KUI_COVER_PIXELS/2+KUI_COVER_LARGE/2]==0x07e0);
    art_preference(KUI_GAMES_ART_DOWNLOADED_FIRST);
    cover_only(job,false);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_unlink(LOOSE_PATH)==FR_OK && kui_games_storage_release());
    offline_scan();
    visible_pixels(game,after);
    assert(!memcmp(reference,after,sizeof(after)));
    art_preference(KUI_GAMES_ART_DISC_FIRST);
    strcpy(job->selected.cover_path,"/kui/owner-removed.png");
    expect_cover_owner(game,KUI_GAMES_MEDIA_COVER_OWNER);
    strcpy(job->selected.cover_path,"/kui/owner.png");
    kui_games_covers_cache_clear();
    cover_only(job,false);
    visible_pixels(game,after);
    assert(after[KUI_COVER_PIXELS/2+KUI_COVER_LARGE/2]==0x07e0);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert_new_layout(game,reference);
    assert(kui_games_storage_release());

    /* A second game's explicit cover assignment can point at the managed PNG
     * created by the prior version. Its on-card path must still open. */
    struct kui_games_entry assigned=*game;
    strcpy(assigned.name,"Second game");
    strcpy(assigned.path,"/Games/Second game/disc.gdi");
    char legacy[KUI_GAMES_FILE_CAP];
    assert(kui_games_media_path(game->path,KUI_DOWNLOADED_COVERS,"png",legacy,sizeof(legacy)));
    char normalized[KUI_GAME_LAUNCH_SETTINGS_PATH_CAP];
    assert(kui_game_launch_settings_normalize(normalized,legacy));
    assert(strlen(normalized)<sizeof(assigned.cover_path));
    strcpy(assigned.cover_path,normalized);
    visible_pixels(&assigned,after);
    assert(!memcmp(reference,after,sizeof(after)));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);

    /* Explicit scans repair the managed pixels if the metadata survives a
     * missing master or a damaged block in the middle plane. */
    char compact[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(game,KUI_MEDIA_COVER,compact));
    job->selected.cover_path[0]=0;
    for(unsigned missing=0;missing<2;++missing) {
        if(missing) {
            assert(f_unlink(compact)==FR_OK);
        } else {
            FIL f;
            uint8_t b;
            UINT n;
            FSIZE_t position=16u+KUI_COVER_LARGE*KUI_COVER_LARGE*2u+6;
            assert(f_open(&f,compact,FA_READ|FA_WRITE)==FR_OK);
            assert(f_lseek(&f,position)==FR_OK && f_read(&f,&b,1,&n)==FR_OK && n==1);
            b^=0xff;
            assert(f_lseek(&f,position)==FR_OK && f_write(&f,&b,1,&n)==FR_OK && n==1 && f_close(&f)==FR_OK);
        }
        assert(kui_games_storage_release());
        kui_games_covers_cache_clear();
        cover_only(job,true);
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        assert_new_layout(game,reference);
    }
    assert(kui_games_storage_release());
}
static bool scan_discs(const struct kui_games_entry *disc,unsigned kinds,bool all) {
    struct kui_games_media_job job={.selected=*disc,.kinds=kinds,.all=all};
    struct kui_app_status status;
    scan_media(&job,&status,report);
    assert(!card_open && !mock.online);
    return status.passed;
}

static void verify_legacy_bytes(const char *path) {
    FIL file;
    struct kui_media_index index;
    static uint16_t pixels[KUI_PREVIEW_FRAME_BYTES/2u];
    assert(f_open(&file,path,FA_READ)==FR_OK && kui_media_container_index(&file,false,&index));
    assert(index.version==1 && index.count==1 && index.audio_rate==0);
    assert(kui_preview_read_frame(&file,index.count,0,pixels,NULL));
    for(unsigned i=0; i<KUI_PREVIEW_FRAME_BYTES/2u; ++i) assert(pixels[i]==0xa55a);
    assert(f_close(&file)==FR_OK);
}

static uint64_t preview_free_bytes(void) {
    FATFS *fs;
    DWORD clusters;
    assert(f_getfree("0:",&clusters,&fs)==FR_OK);
    return (uint64_t)clusters*fs->csize*512u;
}
static struct kui_internet *unexpected_preview_connection(void *ctx) {
    (void)ctx; assert(!"Cleanup of an installed preview must work offline"); return NULL;
}

static void card_digest(const char *path,uint8_t digest[32]) {
    FIL file;
    uint8_t buf[8192];
    struct kui_sha256 hash;
    kui_sha256_init(&hash);
    assert(f_open(&file,path,FA_READ)==FR_OK);
    while(f_tell(&file)<f_size(&file)) {
        UINT got;
        assert(f_read(&file,buf,sizeof(buf),&got)==FR_OK && got);
        kui_sha256_update(&hash,buf,got);
    }
    assert(f_close(&file)==FR_OK);
    kui_sha256_digest(&hash,digest);
}

static void move_game(const char *from,const char *to) {
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename(from,to)==FR_OK && kui_games_storage_release());
    assert(kui_games_library_scan("/Games",true,log_line,cancelled) && kui_games_storage_release());
}

static void change_card_byte(const char *path,unsigned offset);
static void report_digest(uint8_t digest[32]);

/* Reproduce full copies left by the previous scanner at a second selector. */
static void seed_media_copy(const char *src,const char *dst) {
    FIL in,out;
    uint8_t block[8192];
    assert(f_open(&in,src,FA_READ)==FR_OK && f_open(&out,dst,FA_CREATE_NEW|FA_WRITE)==FR_OK);
    while(f_tell(&in)<f_size(&in)) {
        UINT got,wrote;
        assert(f_read(&in,block,sizeof(block),&got)==FR_OK && got);
        assert(f_write(&out,block,got,&wrote)==FR_OK && got==wrote);
    }
    assert(f_close(&in)==FR_OK && f_close(&out)==FR_OK);
}

static void check_shared_media(const struct kui_games_entry *entry,char originals[][KUI_GAMES_FILE_CAP]) {
    char owner[KUI_GAMES_FILE_CAP],target[KUI_GAMES_FILE_CAP];
    FILINFO info;
    for(unsigned k=KUI_MEDIA_MANUAL;k<=KUI_MEDIA_PREVIEW;k++) {
        assert(kui_media_file_path(entry,k,owner) && kui_media_resolve(owner,target)==FR_OK);
        assert(!strcmp(target,originals[k]));
        if(strcmp(owner,target)) assert(f_stat(owner,&info)==FR_NO_FILE);
        verify_media(entry,k,k==KUI_MEDIA_MANUAL?16:100);
    }
}

static void expect_missing_preview(const struct kui_games_entry *entry,const char *owner) {
    char target[KUI_GAMES_FILE_CAP];
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_media_resolve(owner,target)==FR_NO_FILE && kui_games_storage_release());
    struct kui_hover_clip hover={0};
    assert(!kui_hover_clip_open(&hover,entry,log_line,cancelled) && kui_games_storage_release());
}

static void check_preview_link(const struct kui_games_entry *entry,const char *source) {
    const char *away="0:/KUI/away.kpv";
    char owner[KUI_GAMES_FILE_CAP],link[KUI_GAMES_FILE_CAP],target[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(entry,KUI_MEDIA_PREVIEW,owner) && strcmp(owner,source));
    assert(kui_games_media_path(entry->path,"0:/KUI/media","kpl",link,sizeof(link)));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    /* A copied, checksum-valid link belongs to its original selector only. */
    struct kui_games_entry foreign={.path="/Games/Another title/disc.gdi"};
    char wrong[KUI_GAMES_FILE_CAP],other[KUI_GAMES_FILE_CAP];
    assert(kui_games_media_path(foreign.path,"0:/KUI/media","kpl",wrong,sizeof(wrong)));
    assert(kui_media_file_path(&foreign,KUI_MEDIA_PREVIEW,other));
    seed_media_copy(link,wrong);
    assert(kui_media_resolve(other,target)==FR_NO_FILE && f_unlink(wrong)==FR_OK);
    assert(f_rename(source,away)==FR_OK && kui_games_storage_release());
    /* First the target is missing. Then it is present with a bad link.
     * Check both on a fresh mount, before any new scan can repair it. */
    expect_missing_preview(entry,owner);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename(away,source)==FR_OK);
    change_card_byte(link,0);
    assert(kui_games_storage_release());
    expect_missing_preview(entry,owner);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    change_card_byte(link,0);
    assert(kui_media_resolve(owner,target)==FR_OK && !strcmp(target,source) && kui_games_storage_release());
}

static void stop_comparison(const struct kui_app_status *s) {
    assert(!strstr(s->message,"Requesting "));
    if(strstr(s->message,"Comparing")) stopping=true;
}

static void check_cold_hover(const struct kui_games_entry *entry,const char *source) {
    static uint16_t pixels[KUI_PREVIEW_FRAME_BYTES/2u];
    struct kui_hover_clip hover={0};
    assert(kui_hover_clip_open(&hover,entry,log_line,cancelled) && hover.frames==100);
    assert(kui_hover_clip_read(&hover,0,pixels,cancelled));
    DWORD start=hover.file.obj.sclust;
    kui_hover_clip_close(&hover);
    assert(kui_games_storage_release() && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL file;
    assert(f_open(&file,source,FA_READ)==FR_OK && file.obj.sclust==start);
    assert(f_close(&file)==FR_OK && kui_games_storage_release());
}

/* A shared upgrade must leave the older standalone clip intact on repeat
 * scans. A newly installed local KPV2 then takes priority over the link. */
static void frogger_legacy_upgrade(const char *source) {
    const char *folder="0:/Games/FROGGER 2 (6)";
    move_game("0:/KUI/Same",folder);
    struct kui_games_page list;
    assert(kui_games_list("/Games",0,&list,log_line,cancelled) && list.count==2);
    struct kui_games_entry *copy=strstr(list.entries[0].path,"(6)")?list.entries:list.entries+1;
    char local[KUI_GAMES_FILE_CAP],upgrade[KUI_GAMES_FILE_CAP],resolved[KUI_GAMES_FILE_CAP];
    assert(strstr(copy->path,"(6)") && kui_media_file_path(copy,KUI_MEDIA_PREVIEW,local));
    assert(kui_games_media_path(copy->path,"0:/KUI/media","kp2",upgrade,sizeof(upgrade)));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    copy_fixture("legacy.kpv",local);
    assert(kui_games_storage_release());
    for(unsigned i=0;i<2;i++) {
        assert(scan_discs(copy,KUI_GAMES_MEDIA_PREVIEW,false) && connections==1);
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        verify_legacy_bytes(local);
        assert(kui_media_resolve(upgrade,resolved)==FR_OK && !strcmp(source,resolved));
        assert(kui_games_storage_release());
        check_cold_hover(copy,source);
    }
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK && f_unlink(local)==FR_OK);
    seed_media_copy(source,local);
    change_card_byte(local,KUI_PREVIEW_HEADER_BYTES);
    assert(kui_games_storage_release());
    check_cold_hover(copy,local);
    assert(scan_discs(copy,KUI_GAMES_MEDIA_PREVIEW,false) && connections==1);
    check_cold_hover(copy,local);
    move_game(folder,"0:/KUI/Same");
    puts("PASS Frogger 2 shared upgrade, retained KPV1 and local KPV2 hover priority");
}

static void frogger_duplicates(char originals[][KUI_GAMES_FILE_CAP]) {
    const char *twin="0:/Games/FROGGER 2 (5)";
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_ART};
    struct kui_app_status out;
    struct kui_games_page list;
    char manual[KUI_GAMES_FILE_CAP],preview[KUI_GAMES_FILE_CAP],target[KUI_GAMES_FILE_CAP];
    move_game("0:/KUI/Same",twin);
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && kui_games_list("/Games",0,&list,log_line,cancelled) && list.count==2);
    struct kui_games_entry *copy=strstr(list.entries[0].path,"(5)")?list.entries:list.entries+1;
    assert(strstr(copy->path,"(5)") && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_media_file_path(copy,KUI_MEDIA_MANUAL,manual) && kui_media_file_path(copy,KUI_MEDIA_PREVIEW,preview));
    seed_media_copy(originals[KUI_MEDIA_MANUAL],manual);
    seed_media_copy(originals[KUI_MEDIA_PREVIEW],preview);
    assert(kui_games_storage_release());

    job.kinds=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
    scan_media(&job,&out,stop_comparison);
    assert(stopping && out.stopped && connections==1);
    stopping=false;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned k=KUI_MEDIA_MANUAL;k<=KUI_MEDIA_PREVIEW;k++) {
        uint8_t source[32],duplicate[32];
        card_digest(originals[k],source);
        card_digest(k==KUI_MEDIA_MANUAL?manual:preview,duplicate);
        assert(!memcmp(source,duplicate,sizeof(source)));
    }
    uint64_t before=preview_free_bytes();
    assert(kui_games_storage_release());

    uint64_t after=0;
    for(unsigned pass=0;pass<2;pass++) {
        scan_media(&job,&out,report);
        assert(out.passed && connections==1 && pages==16 && clips==1);
        const char *reclaimed=NULL;
        for(unsigned i=0;i<out.line_count;i++) if(strstr(out.lines[i],"Reclaimed")) reclaimed=out.lines[i];
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        for(unsigned i=0;i<list.count;i++) check_shared_media(&list.entries[i],originals);
        uint64_t free_now=preview_free_bytes();
        if(!pass) {
            assert(free_now>before+100u*KUI_PREVIEW_FRAME_BYTES);
            after=free_now;
            char expected[80];
            snprintf(expected,sizeof(expected),"Reclaimed %lu%s KiB from 2 duplicates",
                (unsigned long)((after-before)/1024u),(after-before)%1024u?".5":"");
            assert(reclaimed && strstr(reclaimed,expected));
        } else assert(!reclaimed && free_now>=after);
        assert(kui_games_storage_release());
    }

    /* An owner can override a shared clip. A one-byte difference at the end
     * keeps this KPV2 valid while defeating size or prefix comparisons. */
    FILINFO info;
    uint8_t custom[32],actual[32];
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    seed_media_copy(originals[KUI_MEDIA_PREVIEW],preview);
    assert(f_stat(preview,&info)==FR_OK && info.fsize>1);
    change_card_byte(preview,(unsigned)info.fsize-1);
    card_digest(preview,custom);
    assert(kui_games_storage_release());
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_media_resolve(preview,target)==FR_OK && !strcmp(target,preview));
    verify_media(copy,KUI_MEDIA_PREVIEW,100);
    card_digest(preview,actual);
    assert(!memcmp(actual,custom,sizeof(actual)));
    /* Model interruption after publication but before the physical file
     * goes away. Both copies remain readable and a later scan can finish. */
    change_card_byte(preview,(unsigned)info.fsize-1);
    assert(kui_games_storage_release());
    blocked_preview_unlink=preview;
    scan_media(&job,&out,report);
    blocked_preview_unlink=NULL;
    assert(!out.passed && connections==1 && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_media_resolve(preview,target)==FR_OK && !strcmp(preview,target));
    card_digest(originals[KUI_MEDIA_PREVIEW],custom);
    card_digest(preview,actual);
    assert(!memcmp(actual,custom,sizeof(actual)) && kui_games_storage_release());
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    check_shared_media(copy,originals);
    assert(kui_games_storage_release());
    move_game(twin,"0:/KUI/Same");
    printf("PASS Frogger 2 simultaneous folders, %lu bytes freed, stable repeat and custom preview kept\n",
        (unsigned long)(after-before));
}

/* A fresh rip may get a numbered folder even though the IP and release
 * still match. The original game need not be mounted at scan time. */
static void stop_preview_share(const struct kui_app_status *s) {
    assert(!strstr(s->message,"Requesting "));
    if(strstr(s->message,"Reusing Preview on SD:")) stopping=true;
}
static void frogger_reuse(void) {
    const char *original="0:/Games/FROGGER 2", *away="0:/KUI/Away";
    const char *second="0:/Games/FROGGER 2 (2)", *third="0:/Games/FROGGER 2 (3)";
    release_url="Frogger%202";
    book_url="/Frogger_2_Swampys_Revenge_2000_U/page/n";
    const unsigned all=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
    struct kui_games_media_job job={.all=true,.kinds=all};
    struct kui_app_status out;
    struct kui_games_page list;
    char files[3][KUI_GAMES_FILE_CAP];
    uint8_t expected[3][32],actual[32];
    static uint16_t art[PIXEL_BYTES/2],pixels[PIXEL_BYTES/2];
    kui_games_storage_hold(true);
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && covers==1 && pages==16 && clips==1);
    assert(kui_games_list("/Games",0,&list,log_line,cancelled) && list.count==1);
    visible_pixels(list.entries,art);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned k=0;k<3;k++) {
        assert(kui_media_file_path(list.entries,k,files[k]));
        card_digest(files[k],expected[k]);
    }
    assert(kui_games_storage_release());

    const char *folders[]={original,away,original,second,second,third,third};
    for(unsigned i=0;i<sizeof(folders)/sizeof(*folders);++i) {
        if(i && strcmp(folders[i],folders[i-1])) move_game(folders[i-1],folders[i]);
        if(i && !strcmp(folders[i],third) && strcmp(folders[i-1],third)) {
            job.kinds=KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
            scan_media(&job,&out,stop_preview_share);
            assert(stopping && out.stopped && connections==1 && pages==16 && clips==1);
            stopping=false;
            assert(kui_games_list("/Games",0,&list,log_line,cancelled) && list.count==1);
            assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
            char partial[KUI_GAMES_FILE_CAP],target[KUI_GAMES_FILE_CAP];FILINFO info;
            assert(kui_media_file_path(list.entries,KUI_MEDIA_PREVIEW,partial));
            assert(kui_media_resolve(partial,target)==FR_NO_FILE);
            assert(f_stat(partial,&info)==FR_NO_FILE && f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE);
            verify_media(list.entries,KUI_MEDIA_MANUAL,16);
            assert(kui_games_storage_release());
        }
        scan_media(&job,&out,report);
        assert(out.passed && connections==1 && covers==1 && pages==16 && clips==1);
        assert(kui_games_list("/Games",0,&list,log_line,cancelled));
        if(i && !strcmp(folders[i],second) && strcmp(folders[i-1],second)) {
            assert(strstr(out.lines[0],"Installed: 0") && strstr(out.lines[0],"Already present: 3"));
            assert(strstr(out.lines[2],"Reused from other game paths on SD: 3"));
        }
        if(!strcmp(folders[i],away)) {
            assert(!list.count);
            continue;
        }
        char path[KUI_GAMES_FILE_CAP];
        snprintf(path,sizeof(path),"%s/FROGGER 2.gdi",folders[i]+2);
        assert(list.count==1 && !strcmp(list.entries[0].path,path));
        if(job.kinds & KUI_GAMES_MEDIA_ART) {
            kui_games_covers_cache_clear();
            visible_pixels(list.entries,pixels);
            assert(!memcmp(art,pixels,sizeof(art)));
        }
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        check_shared_media(list.entries,files);
        assert(kui_games_storage_release());
        if(!strcmp(folders[i],second) && strcmp(folders[i-1],second))
            check_preview_link(list.entries,files[KUI_MEDIA_PREVIEW]);
        check_cold_hover(list.entries,files[KUI_MEDIA_PREVIEW]);
    }
    move_game(third,original);
    frogger_duplicates(files);
    frogger_legacy_upgrade(files[KUI_MEDIA_PREVIEW]);
    move_game(original,away);
    move_game("0:/KUI/Other","0:/Games/FROGGER 2 (4)");
    job.kinds=all;
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && kui_games_list("/Games",0,&list,log_line,cancelled) && list.count==1);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned k=0;k<3;k++) {
        char wrong[KUI_GAMES_FILE_CAP],target[KUI_GAMES_FILE_CAP];FILINFO info;
        assert(kui_media_file_path(list.entries,k,wrong) && f_stat(wrong,&info)==FR_NO_FILE);
        if(k!=KUI_MEDIA_COVER) assert(kui_media_resolve(wrong,target)==FR_NO_FILE);
        card_digest(files[k],actual);
        assert(!memcmp(expected[k],actual,sizeof(actual)));
    }
    /* Even byte-identical files with different regional IDs stay independent. */
    char local[3][KUI_GAMES_FILE_CAP],resolved[KUI_GAMES_FILE_CAP];
    for(unsigned k=KUI_MEDIA_MANUAL;k<=KUI_MEDIA_PREVIEW;++k) {
        assert(kui_media_file_path(list.entries,k,local[k]));
        seed_media_copy(files[k],local[k]);
    }
    assert(kui_games_storage_release());
    job.kinds=KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
    scan_media(&job,&out,report);
    assert(out.passed && connections==1 && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned k=KUI_MEDIA_MANUAL;k<=KUI_MEDIA_PREVIEW;++k) {
        assert(kui_media_resolve(local[k],resolved)==FR_OK && !strcmp(local[k],resolved));
        card_digest(resolved,actual);
        assert(!memcmp(expected[k],actual,sizeof(actual)));
    }
    assert(kui_games_storage_release());
    puts("PASS Frogger 2 moved, restored, numbered rip and media-only reuse, original bytes kept, other region isolated");
}

static void change_card_byte(const char *path,unsigned offset) {
    FIL f;
    UINT got;
    uint8_t byte;
    assert(f_open(&f,path,FA_READ|FA_WRITE)==FR_OK && f_lseek(&f,offset)==FR_OK);
    assert(f_read(&f,&byte,1,&got)==FR_OK && got==1);
    byte^=0x20;
    assert(f_lseek(&f,offset)==FR_OK && f_write(&f,&byte,1,&got)==FR_OK && got==1 && f_close(&f)==FR_OK);
}

static unsigned validator_count(void) {
    DIR directory;FILINFO info;unsigned count=0;
    assert(f_opendir(&directory,"0:/KUI/media/art-checks")==FR_OK);
    for(;;) {
        assert(f_readdir(&directory,&info)==FR_OK);
        if(!info.fname[0])break;
        const char *ext=strrchr(info.fname,'.');
        if(ext && !strcmp(ext,".kav"))++count;
    }
    assert(f_closedir(&directory)==FR_OK);return count;
}

static void validators_on_card(const char *master) {
    const char *release="Validator fixture (Europe)", *first="https://fixture.invalid/front.jpg#kui-tile-00001000-ab123456";
    const char *second="https://fixture.invalid/front.png";
    struct kui_http_validators a={.etag="\"a\"", .modified="Fri, 20 Nov 2026 05:01:13 GMT",.resource={1}},
        b={.etag="W/\"b\"",.resource={2}}, out;
    assert(!kui_artwork_validators_load(release,true,master,first,&out) && !out.etag[0]);
    FRESULT dir=f_mkdir("0:/KUI/media");assert(dir==FR_OK || dir==FR_EXIST);
    dir=f_mkdir("0:/KUI/media/art-checks");assert(dir==FR_OK || dir==FR_EXIST);
    unsigned before=validator_count();
    /* Old KAV1 files bound their source hash to a specific native filename. */
    uint8_t old[324]={'K','A','V','1'};
    struct kui_sha256 hash;
    kui_sha256_init(&hash);kui_sha256_update(&hash,master,strlen(master)+1u);
    kui_sha256_update(&hash,first,strlen(first));kui_sha256_digest(&hash,old+4);
    card_digest(master,old+36);memcpy(old+68,a.resource,32);
    memcpy(old+100,a.etag,strlen(a.etag));memcpy(old+228,a.modified,strlen(a.modified));
    kui_sha256_init(&hash);kui_sha256_update(&hash,old,292);kui_sha256_digest(&hash,old+292);
    char old_path[96],hex[33];kui_hex(old+4,16,hex);
    snprintf(old_path,sizeof(old_path),"0:/KUI/media/art-checks/%s.kav",hex);
    FIL f;UINT n;
    assert(f_open(&f,old_path,FA_WRITE|FA_CREATE_NEW)==FR_OK);
    assert(f_write(&f,old,sizeof(old),&n)==FR_OK && n==sizeof(old) && f_close(&f)==FR_OK);
    assert(kui_artwork_validators_load(release,true,master,first,&out) && !memcmp(&a,&out,sizeof(a)));
    assert(kui_artwork_validators_save(release,true,master,first,&a) && kui_artwork_validators_save(release,false,master,second,&b));
    FILINFO fi;
    assert(f_stat(old_path,&fi)==FR_NO_FILE && validator_count()==before+2);
    assert(kui_artwork_validators_load(release,true,master,first,&out) && !memcmp(&out,&a,sizeof(out)));
    assert(kui_artwork_validators_load(release,false,master,second,&out) && !memcmp(&out,&b,sizeof(out)));
    /* A stale ETag must not skip a request after other KCT pixels were
     * committed or damaged, even if the KCT header has its original CRCs. */
    change_card_byte(master,10000);
    assert(!kui_artwork_validators_load(release,true,master,first,&out) && !out.etag[0]);
    change_card_byte(master,10000);
    assert(kui_artwork_validators_load(release,true,master,first,&out));
    uint8_t pixels[32],after[32],source[32];
    card_digest(master,pixels);
    /* Make a metadata write fail before publication; the cover and its prior
     * validator are still readable. */
    const char *temp="0:/KUI/media/art-checks/write.tmp";
    assert(f_mkdir(temp)==FR_OK && !kui_artwork_validators_save(release,true,master,first,&b));
    assert(f_unlink(temp)==FR_OK && kui_artwork_validators_load(release,true,master,first,&out) && !strcmp(out.etag,a.etag));
    /* Locate this specific sidecar even if the real downloader has already
     * stored other source validators in the same directory. */
    uint8_t role=1;
    kui_sha256_init(&hash);kui_sha256_update(&hash,"KAV2",4);
    kui_sha256_update(&hash,release,strlen(release)+1u);kui_sha256_update(&hash,&role,1);
    kui_sha256_digest(&hash,source);
    char side[96]; kui_hex(source,16,hex);
    assert(snprintf(side,sizeof(side),"0:/KUI/media/art-checks/%s.kav",hex)<(int)sizeof(side));
    change_card_byte(side,50);
    assert(!kui_artwork_validators_load(release,true,master,first,&out));
    assert(kui_artwork_validators_load(release,false,master,second,&out));
    FIL file;
    assert(f_open(&file,side,FA_WRITE)==FR_OK && f_lseek(&file,9)==FR_OK);
    assert(f_truncate(&file)==FR_OK && f_close(&file)==FR_OK);
    assert(!kui_artwork_validators_load(release,true,master,first,&out));
    assert(kui_artwork_validators_save(release,true,master,first,&a) && kui_artwork_validators_load(release,true,master,first,&out));
    /* Both a changed URL/pin and changed native bytes must invalidate the
     * previous condition. Five different native revisions use those same
     * two slots. Restoring the test master leaves the scan fixture intact. */
    for(unsigned i=0;i<5;i++) {
        char moved[96],source_url[100];
        snprintf(moved,sizeof(moved),"0:/KUI/media/validator-revision-%u.kct",i);
        snprintf(source_url,sizeof(source_url),"https://fixture.invalid/front.jpg#kui-tile-00002000-%08x",i);
        assert(f_rename(master,moved)==FR_OK);
        change_card_byte(moved,512+i);
        assert(!kui_artwork_validators_load(release,true,moved,source_url,&out));
        assert(kui_artwork_validators_save(release,true,moved,source_url,&a));
        assert(kui_artwork_validators_load(release,true,moved,source_url,&out) && !memcmp(&out,&a,sizeof(a)));
        assert(!kui_artwork_validators_load(release,true,moved,first,&out));
        assert(validator_count()==before+2);
        change_card_byte(moved,512+i);
        assert(!kui_artwork_validators_load(release,true,moved,source_url,&out));
        assert(f_rename(moved,master)==FR_OK);
    }
    memset(&a,0,sizeof(a));
    assert(kui_artwork_validators_save(release,true,master,first,&a) && !kui_artwork_validators_load(release,true,master,first,&out));
    assert(kui_artwork_validators_load(release,false,master,second,&out) && !strcmp(out.etag,b.etag));
    card_digest(master,after); assert(!memcmp(pixels,after,sizeof(pixels)));
    puts("PASS bounded artwork validators, legacy migration, changed source/pin, interrupted writes and corrupt records");
}

#include "artwork_publish_faults.inc"
#include "media_scan_report_card.inc"
#include "artwork_cleanup_card.inc"

static void refresh_disc_art(const struct kui_games_entry *e,enum kui_artwork_mode mode,bool all) {
    struct kui_games_media_job job={.selected=*e,.kinds=KUI_GAMES_MEDIA_ART,.all=all,.artwork_mode=mode};
    struct kui_app_status status;
    scan_media(&job,&status,report);
    assert(status.passed && !mock.online && !card_open);
}
static void grouped_front_covers(const struct kui_games_entry *one,const struct kui_games_entry *two) {
    assert(scan_discs(two,KUI_GAMES_MEDIA_ART,false) && covers);
    unsigned attempts=connections;
    assert(scan_discs(one,KUI_GAMES_MEDIA_ART,false) && connections==attempts);
    char master[KUI_GAMES_FILE_CAP], member[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(one,KUI_MEDIA_COVER,master) && kui_media_file_path(two,KUI_MEDIA_COVER,member));
    assert(strcmp(master,member) && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL file;
    FILINFO info;
    assert(f_stat(master,&info)==FR_OK && info.fsize==KUI_COMPACT_COVER_BYTES);
    validators_on_card(master);
    char link[36];
    UINT got;
    assert(f_open(&file,member,FA_READ)==FR_OK && f_size(&file)==sizeof(link));
    assert(f_read(&file,link,sizeof(link),&got)==FR_OK && got==sizeof(link) && f_close(&file)==FR_OK);
    assert(!memcmp(link,"KCL1",4) && !memcmp(link+4,strrchr(master,'/')+1,32));
    assert(kui_games_storage_release());
    static uint16_t primary[(KUI_COMPACT_COVER_BYTES-KUI_COMPACT_COVER_HEADER)/2u];
    static uint16_t secondary[(KUI_COMPACT_COVER_BYTES-KUI_COMPACT_COVER_HEADER)/2u];
    visible_pixels(one,primary);
    visible_pixels(two,secondary);
    assert(!memcmp(primary,secondary,sizeof(primary)));
    artwork_publish_faults(one,two,primary,master);
    art_revision=1;conditional_bodies=unchanged_responses=0;
    refresh_disc_art(two,KUI_ART_CHECK,false);
    assert(conditional_bodies==1 && unchanged_responses==0);
    refresh_disc_art(two,KUI_ART_CHECK,false);
    assert(conditional_bodies==1 && unchanged_responses==1);
    refresh_disc_art(two,KUI_ART_REDOWNLOAD,false);
    assert(conditional_bodies==2 && unchanged_responses==1);
    art_revision=2;
    refresh_disc_art(one,KUI_ART_CHECK,true);
    assert(conditional_bodies==3 && unchanged_responses==1);
    visible_pixels(one,primary);
    visible_pixels(two,secondary);
    assert(!memcmp(primary,secondary,sizeof(primary)) && primary[80u*160u+80u]==0x07e0);
    unsigned checked=connections;
    refresh_disc_art(one,KUI_ART_MISSING,true);
    assert(connections==checked && conditional_bodies==3);
    refresh_disc_art(one,KUI_ART_CHECK,true);
    assert(conditional_bodies==3 && unchanged_responses==2);
    art_revision=0;
    puts("PASS legacy cover validation, no-body 304, forced transfer and one changed regional cover for both discs");
}
static void multidisc_media(void) {
    kui_games_storage_hold(true);
    struct kui_games_page rows, members;
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    assert(kui_games_library_rows("/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled));
    assert(rows.count==2);
    struct kui_games_entry *group=rows.entries, *unrelated=rows.entries+1;
    if(!group->group[0]) { group=rows.entries+1; unrelated=rows.entries; }
    assert(group->group[0] && !unrelated->group[0]);
    assert(kui_games_library_rows("/Games",group->group,0,KUI_GAMES_VIEW_LIST,&members,log_line,cancelled));
    assert(members.count==2 && members.entries[0].disc==1 && members.entries[1].disc==2);
    struct kui_games_entry *one=members.entries,*two=members.entries+1;
    grouped_front_covers(one,two);
    char kdm[KUI_GAMES_FILE_CAP],kpv[KUI_GAMES_FILE_CAP],pdf[KUI_GAMES_FILE_CAP],path[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(one,KUI_MEDIA_MANUAL,kdm) && kui_media_file_path(two,KUI_MEDIA_MANUAL,path) && !strcmp(kdm,path));
    assert(kui_media_file_path(one,KUI_MEDIA_PREVIEW,kpv) && kui_media_file_path(two,KUI_MEDIA_PREVIEW,path) && !strcmp(kpv,path));
    assert(kui_media_original_path(one,KUI_MEDIA_MANUAL,pdf) && kui_media_original_path(two,KUI_MEDIA_MANUAL,path) && !strcmp(pdf,path));
    assert(kui_games_media_path(one->path,"0:/KUI/media","kpv",path,sizeof(path)) && !strcmp(kpv,path));
    assert(kui_media_file_path(unrelated,KUI_MEDIA_PREVIEW,path) && strcmp(kpv,path));
    assert(kui_media_file_path(unrelated,KUI_MEDIA_MANUAL,path) && strcmp(kdm,path));
    assert(kui_media_original_path(unrelated,KUI_MEDIA_MANUAL,path) && strcmp(pdf,path));
    /* Request Disc 2 before its sibling. A missing page source falls back to
     * the original PDF. Both siblings subsequently find the same file offline. */
    missing_pages=true;
    assert(scan_discs(two,KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW,false));
    assert(pages==1 && clips==1 && pdfs==1);
    unsigned opens=connections;
    assert(scan_discs(one,KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW,false));
    assert(connections==opens);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FILINFO info;
    assert(f_stat(pdf,&info)==FR_OK && info.fsize>64);
    verify_media(one,KUI_MEDIA_PREVIEW,100);
    struct kui_hover_clip hover={0};
    assert(kui_hover_clip_open(&hover,one,log_line,cancelled) && hover.audio_rate==16000);
    int16_t *pcm=kui_preview_load_audio(&hover.file,hover.frames,hover.audio_rate,NULL);
    assert(pcm);
    unsigned audible=0;
    for(unsigned i=0;i<160000u;++i) if(pcm[i]>32 || pcm[i]<-32) ++audible;
    assert(audible>100000u);
    free(pcm);
    kui_hover_clip_close(&hover);
    assert(f_unlink(pdf)==FR_OK);
    char peer[KUI_GAMES_FILE_CAP],other[KUI_GAMES_FILE_CAP];
    assert(kui_games_media_path(two->path,"0:/KUI/media","kpv",peer,sizeof(peer)) && strcmp(peer,kpv));
    assert(kui_media_file_path(unrelated,KUI_MEDIA_PREVIEW,other));
    copy_fixture("legacy.kpv",kpv);
    assert(f_rename(kpv,peer)==FR_OK);
    verify_legacy_bytes(peer);
    assert(kui_games_storage_release());
    /* New readable pages share the same group cache; the unrelated title
     * has its own key and has no matching catalogue assets. */
    missing_pages=false;
    assert(scan_discs(two,KUI_GAMES_MEDIA_MANUAL,false));
    assert(pages==page_count+1 && pdfs==1);
    opens=connections;
    assert(scan_discs(one,KUI_GAMES_MEDIA_MANUAL,false));
    assert(connections==opens && clips==1);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    verify_media(one,KUI_MEDIA_MANUAL,page_count);
    verify_legacy_bytes(peer);
    assert(kui_games_storage_release());
    /* A whole-library scan attempts the older preview once for the set.
     * On failure it remains playable, and on the next scan both discs
     * receive the new soundtrack without any per-disc selection. */
    fail_clip=true;
    assert(!scan_discs(one,KUI_GAMES_MEDIA_PREVIEW,true) && clips==2);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    verify_legacy_bytes(peer);
    assert(f_stat(kpv,&info)==FR_NO_FILE);
    assert(kui_hover_clip_open(&hover,two,log_line,cancelled) && hover.frames==1 && !hover.audio_rate);
    kui_hover_clip_close(&hover);
    assert(kui_games_storage_release());
    fail_clip=false;
    assert(scan_discs(one,KUI_GAMES_MEDIA_PREVIEW,true) && clips==3);
    opens=connections;
    assert(scan_discs(one,KUI_GAMES_MEDIA_PREVIEW,true) && connections==opens && clips==3);
    assert(scan_discs(one,KUI_GAMES_MEDIA_PREVIEW,false) && connections==opens && clips==3);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_stat(kpv,&info)==FR_NO_FILE && f_stat(peer,&info)==FR_NO_FILE);
    assert(kui_hover_clip_open(&hover,one,log_line,cancelled) && hover.frames==100 && hover.audio_rate==16000);
    kui_hover_clip_close(&hover);
    /* Model an earlier build (or a reset just after installing KPV2) with
     * legacy copies in both member slots plus a separate title's clip. */
    copy_fixture("legacy.kpv",kpv); copy_fixture("legacy.kpv",peer); copy_fixture("legacy.kpv",other);
    uint64_t with_obsolete=preview_free_bytes();
    assert(kui_games_storage_release());
    struct kui_media_game retry={.entry=two};
    blocked_preview_unlink=kpv;
    assert(kui_media_fetch_internet(&retry,KUI_MEDIA_PREVIEW,unexpected_preview_connection,log_line,
        cancelled,NULL,NULL)==KUI_MEDIA_EXISTING && retry.preview_cleanup_pending && !retry.previews_removed);
    assert(kui_games_storage_release());
    blocked_preview_unlink=NULL;
    assert(kui_media_fetch_internet(&retry,KUI_MEDIA_PREVIEW,unexpected_preview_connection,log_line,
        cancelled,NULL,NULL)==KUI_MEDIA_EXISTING && !retry.preview_cleanup_pending && retry.previews_removed==2);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_stat(kpv,&info)==FR_NO_FILE && f_stat(peer,&info)==FR_NO_FILE);
    verify_legacy_bytes(other);
    uint64_t reclaimed=preview_free_bytes()-with_obsolete;
    assert(reclaimed>=2u*(KUI_PREVIEW_HEADER_BYTES+KUI_PREVIEW_FRAME_BYTES));
    printf("PASS reclaimed %llu bytes across two superseded previews on an offline retry\n",
           (unsigned long long)reclaimed);
    assert(kui_games_storage_release());
    /* Older builds may have downloaded both assets only for Disc 2. Model
     * that card, then scan Disc 1 first without any shared file to find. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    char shared[2][KUI_GAMES_FILE_CAP], old[2][KUI_GAMES_FILE_CAP];
    uint8_t before[2][32], after[32];
    const char *formats[]={"kdm","kp2"};
    for(unsigned i=0;i<2;++i) {
        assert(kui_games_media_path(one->path,"0:/KUI/media",formats[i],shared[i],sizeof(shared[i])));
        assert(kui_games_media_path(two->path,"0:/KUI/media",formats[i],old[i],sizeof(old[i])));
        assert(strcmp(old[i],shared[i]) && f_rename(shared[i],old[i])==FR_OK);
        card_digest(old[i],before[i]);
        assert(f_stat(shared[i],&info)==FR_NO_FILE);
    }
    assert(kui_games_storage_release());
    opens=connections;
    assert(scan_discs(one,KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW,false));
    assert(connections==opens && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned i=0;i<2;++i) {
        card_digest(shared[i],after);
        assert(!memcmp(before[i],after,sizeof(after)) && f_stat(old[i],&info)==FR_NO_FILE);
    }
    verify_media(one,KUI_MEDIA_MANUAL,page_count);
    assert(kui_hover_clip_open(&hover,one,log_line,cancelled) && hover.frames==100 && hover.audio_rate==16000);
    kui_hover_clip_close(&hover);
    assert(kui_games_storage_release());
    puts("PASS grouped disc media, PDF fallback, offline reuse, interrupted and successful legacy audio refresh");
}

static void preview_batch(void) {
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_page rows;
    assert(kui_games_library_rows("/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled));
    assert(rows.count==2 && strstr(rows.entries[0].name,"Evolution 2") && strstr(rows.entries[1].name,"Skies"));
    char old[KUI_GAMES_FILE_CAP], upgraded[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(&rows.entries[0],KUI_MEDIA_PREVIEW,old));
    strcpy(upgraded,old);
    upgraded[strlen(upgraded)-1]='2';
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_mkdir("0:/KUI/media")==FR_OK);
    copy_fixture("legacy.kpv",old);
    assert(kui_games_storage_release());
    uint8_t installed_digest[32], after[32];
    for(unsigned local=0;local<=2;++local) {
        assert(scan_discs(&rows.entries[0],KUI_GAMES_MEDIA_PREVIEW,true));
        struct kui_media_report_page page;
        assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK &&
            page.total==(local==1 ? 0u : 1u) && !strcmp(page.status,"Completed"));
        if(local!=1) {
            assert(strstr(page.entries[0].title,"Evolution 2"));
            assert(!strcmp(page.entries[0].asset,"Preview") && !strcmp(page.entries[0].category,"Unavailable") &&
                !strcmp(page.entries[0].reason,kui_media_reason_text(local ?
                    KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW : KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW)));
        }
        assert(damaged_sources==1 && clips==1 && connections==1);
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        if(local!=2) verify_legacy_bytes(old);
        verify_media(&rows.entries[1],KUI_MEDIA_PREVIEW,100);
        FILINFO info;
        assert(f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE && f_stat("0:/KUI/media/video.tmp",&info)==FR_NO_FILE);
        if(!local) {
            assert(f_stat(upgraded,&info)==FR_NO_FILE);
            copy_fixture("original.pdf",upgraded);
            card_digest(upgraded,installed_digest);
        } else {
            card_digest(upgraded,after);
            assert(!memcmp(installed_digest,after,sizeof(after)));
            struct kui_hover_clip hover={0};
            if(local==1) {
                /* Despite a broken upgrade, the legacy clip really opens
                 * offline. Now exercise the case with no playable copy. */
                assert(kui_hover_clip_open(&hover,&rows.entries[0],log_line,cancelled));
                assert(hover.frames==1 && !hover.audio_rate);
                kui_hover_clip_close(&hover);
                assert(f_rename(old,"0:/KUI/media/legacy.bak")==FR_OK);
            } else {
                assert(!kui_hover_clip_open(&hover,&rows.entries[0],log_line,cancelled));
                verify_legacy_bytes("0:/KUI/media/legacy.bak");
            }
        }
        assert(kui_games_storage_release());
    }
    puts("PASS damaged Evolution 2 preview reported; later Skies preview installed; local clips preserved");
}
/* One bad file costs one row. The next game is still scanned, Retry asks
 * for exactly that file, and a card with no room left still ends the scan. */
static void failed_files(void) {
    const char *const fill="0:/fill.bin";
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_page rows;
    assert(kui_games_library_rows("/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled) && rows.count==2);
    char clip[2][KUI_GAMES_FILE_CAP];
    for(unsigned i=0;i<2;i++) assert(kui_media_file_path(&rows.entries[i],KUI_MEDIA_PREVIEW,clip[i]));
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_PREVIEW};
    struct kui_media_report_page page;
    struct kui_app_status s;
    FILINFO info;
    origin_fault.on=true;origin_fault.result=KUI_HTTP_ERROR;
    /* Refused before the first byte, then dropped in the middle of the file. */
    for(unsigned at=0;at<=2000;at+=2000) {
        for(unsigned retry=0;retry<2;retry++) {
            unsigned asked=origin_fault.requests,others=clips;
            origin_fault.url=retry?NULL:"Evolution%202";
            origin_fault.at=at;
            job.retry_failed=retry!=0;
            scan_media(&job,&s,report);
            assert(!s.stopped && s.passed==(retry!=0) && s.errors==1u-retry);
            assert(origin_fault.requests==asked+1 && clips==others+1u-retry);
            assert(!strcmp(s.message,retry?"Retry finished.":"Scan finished. Retry 1 failed connection."));
            assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==1u-retry);
            assert(!strcmp(page.status,retry?"Completed":"Completed with errors"));
            if(!retry) {
                const struct kui_media_report_entry *e=&page.entries[0];
                assert(!strcmp(e->path,rows.entries[0].path) && !strcmp(e->category,"Connection failure") &&
                    !strcmp(e->asset,"Preview") && !strcmp(e->reason,"Website returned HTTP 403"));
            }
            assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
            verify_media(&rows.entries[1],KUI_MEDIA_PREVIEW,100);
            assert(f_stat(clip[0],&info)==(retry?FR_OK:FR_NO_FILE));
            assert(f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE && f_stat("0:/KUI/media/video.tmp",&info)==FR_NO_FILE);
            if(retry) for(unsigned i=0;i<2;i++) assert(f_unlink(clip[i])==FR_OK);
            assert(kui_games_storage_release());
        }
    }
    job.retry_failed=false;
    /* Leave a few clusters, so the report fits but no clip does. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL file;
    FATFS *volume;
    DWORD clusters;
    assert(f_open(&file,fill,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK && f_getfree("0:",&clusters,&volume)==FR_OK);
    unsigned keep=65536u/(volume->csize*512u);
    if(keep<4) keep=4;
    assert(clusters>keep);
    FSIZE_t bytes=(FSIZE_t)(clusters-keep)*volume->csize*512u;
    assert(f_lseek(&file,bytes)==FR_OK && f_tell(&file)==bytes && f_close(&file)==FR_OK);
    assert(kui_games_storage_release());
    unsigned asked=origin_fault.requests,others=clips;
    origin_fault.url=NULL;origin_fault.card_full=true;
    scan_media(&job,&s,report);
    assert(!s.passed && !s.stopped && s.errors==1 && !strcmp(s.message,"Cannot save downloaded media to storage"));
    assert(origin_fault.requests==asked+1 && clips==others); /* The second game is not tried. */
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==1 &&
        !strcmp(page.status,"Incomplete") && !strcmp(page.entries[0].category,"Failed"));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE && f_stat("0:/KUI/media/video.tmp",&info)==FR_NO_FILE);
    assert(f_unlink(fill)==FR_OK && kui_games_storage_release());
    puts("PASS a refused and a dropped file are skipped and retried alone; a full card ends the scan");
}
/* What a computer does to the card between two scans. */
static void delete_tree(const char *path) {
    DIR dir;
    FILINFO info;
    char child[KUI_GAMES_FILE_CAP];
    assert(f_opendir(&dir,path)==FR_OK);
    while(f_readdir(&dir,&info)==FR_OK && info.fname[0]) {
        assert(snprintf(child,sizeof(child),"%s/%s",path,info.fname)<(int)sizeof(child));
        if(info.fattrib & AM_DIR) delete_tree(child);
        else assert(f_unlink(child)==FR_OK);
    }
    assert(f_closedir(&dir)==FR_OK && f_unlink(path)==FR_OK);
}
static void new_session(void) {
    assert(kui_games_storage_release());
    kui_games_library_clear();
    kui_games_covers_cache_clear();
}
static bool cover_on_card(const char *path) {
    struct kui_games_entry entry={0};
    char cover[KUI_GAMES_FILE_CAP];
    FILINFO info;
    assert(strlen(path)<sizeof(entry.path));
    strcpy(entry.path,path);
    assert(kui_media_file_path(&entry,KUI_MEDIA_COVER,cover));
    return f_stat(cover,&info)==FR_OK;
}
/* The saved list still names a deleted game, a renamed game and a deleted
 * folder. A scan of all games reads the folders first and does not end there. */
static void changed_card(void) {
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_ART};
    struct kui_media_report_page page;
    struct kui_app_status s;
    for(unsigned i=0;i<2;i++) {
        new_session();
        unsigned calls=read_calls,count=read_sectors;
        scan_media(&job,&s,report);
        assert(s.passed && !s.stopped && strstr(s.lines[0],"Games checked: 6 ") &&
            strstr(s.lines[0],i?"Already present: 6":"Installed: 1 "));
        printf("EVIDENCE %s scan of 6 games, one folder: %u reads, %u sectors\n",i?"repeat":"first",
            read_calls-calls,read_sectors-count);
    }
    new_session();
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    delete_tree("0:/Games/Alpha");
    delete_tree("0:/Games/Shelf");
    assert(f_rename("0:/Games/Beta","0:/Games/New name")==FR_OK);
    assert(!cover_on_card("/Games/New name/disc.gdi") && cover_on_card("/Games/Beta/disc.gdi"));
    new_session();
    scan_media(&job,&s,report);
    assert(s.passed && !s.stopped && !s.errors && !strcmp(s.message,"Missing-media scan finished."));
    assert(strstr(s.lines[0],"Games checked: 3 ") && strstr(s.lines[0],"Already present: 3"));
    /* The renamed game takes the cover saved for its earlier path. */
    assert(strstr(s.lines[2],"Reused from other game paths on SD: 1") && covers==1);
    assert(strstr(s.lines[1],"Unavailable assets: 0") && strstr(s.lines[1],"Unmatched games: 0"));
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && !page.total && !strcmp(page.status,"Completed"));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK && cover_on_card("/Games/New name/disc.gdi"));
    assert(kui_games_storage_release());
    puts("PASS a deleted game, a renamed game and a deleted folder: the scan reads the folders first and finishes");
}
static void edit_card(const char *gone) {
    new_session();
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    delete_tree(gone);
    new_session();
}
static const struct kui_media_report_entry *report_row(const struct kui_media_report_page *page,const char *path) {
    for(unsigned i=0;i<page->count;i++) if(!strcmp(page->entries[i].path,path)) return &page->entries[i];
    return NULL;
}
static void assert_gone(const struct kui_media_report_page *page,const char *path,const char *asset) {
    const struct kui_media_report_entry *e=report_row(page,path);
    assert(e && !strcmp(e->category,"Not on card") && !strcmp(e->asset,asset));
    assert(!strcmp(e->reason,"No longer on the card. Refresh library updates the list."));
}
#if !KUI_SCI2_NETWORK_GUI
static void fail_at_alpha(const struct kui_app_status *s) {
    if(!strcmp(s->message,"Checking Artwork on SD: Alpha")) fail_reads=true;
}
#endif
/* The refresh failed, so the saved list is really old. What the card no
 * longer has is listed and skipped, down to the last game. */
static void old_list(void) {
    static const char gone[]="This game is no longer on the card. Refresh the library.";
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_ART},one;
    struct kui_media_report_page page;
    struct kui_app_status s;
    scan_media(&job,&s,report);
    assert(s.passed && strstr(s.lines[0],"Games checked: 6 "));
    struct kui_games_page rows;
    assert(kui_games_library_rows("/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled) && rows.count==5);
    one=(struct kui_games_media_job){0};
    for(unsigned i=0;i<rows.count;i++) if(!strcmp(rows.entries[i].path,"/Games/Alpha/disc.gdi")) one.selected=rows.entries[i];
    assert(one.selected.path[0]);
    /* A finished clip is used without opening the game it belongs to. */
    one.kinds=KUI_GAMES_MEDIA_PREVIEW;
    scan_media(&one,&s,report);
    assert(s.passed && clips==1);
    refuse_list=true;
    edit_card("0:/Games/Shelf/One");
    scan_media(&job,&s,report);
    assert(s.passed && !strcmp(s.message,"Missing-media scan finished.") && strstr(s.lines[0],"Games checked: 5 "));
    assert(!strcmp(s.lines[2],"Could not update the game list. Used the saved one.") && !strcmp(s.lines[3],"No longer on the card: 1"));
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==1 && !strcmp(page.status,"Completed"));
    assert_gone(&page,"/Games/Shelf/One/disc.gdi","Game");
    edit_card("0:/Games/Shelf");
    edit_card("0:/Games/Alpha");
    scan_media(&job,&s,report);
    assert(s.passed && !s.errors && strstr(s.lines[0],"Games checked: 3 ") && !strcmp(s.lines[3],"No longer on the card: 2"));
    assert(strstr(s.lines[1],"Unavailable assets: 0") && strstr(s.lines[1],"Unmatched games: 0"));
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==2);
    assert_gone(&page,"/Games/Alpha/disc.gdi","Game");
    assert_gone(&page,"/Games/Shelf","Folder");
    /* Each kind says the same about the missing game, with its cover on the
     * card and its manual not. */
    unsigned asked=connections;
    for(unsigned kind=0;kind<3;kind++) {
        one.kinds=1u<<kind;
        scan_media(&one,&s,report);
        assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK);
        if(one.kinds==KUI_GAMES_MEDIA_PREVIEW) {
            assert(s.passed && !page.total && strstr(s.lines[0],"Already present: 1"));
            continue;
        }
        assert(!s.passed && !s.stopped && s.errors==1 && !strcmp(s.message,gone));
        assert(page.total==1 && !strcmp(page.status,"Incomplete"));
        assert_gone(&page,"/Games/Alpha/disc.gdi","Game");
    }
    /* The same without its clip. */
    char clip[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(&one.selected,KUI_MEDIA_PREVIEW,clip));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FRESULT old=f_unlink(clip);
    clip[strlen(clip)-1]='2';
    FRESULT upgraded=f_unlink(clip);
    assert((old==FR_OK || upgraded==FR_OK) && kui_games_storage_release());
    one.kinds=KUI_GAMES_MEDIA_PREVIEW;
    scan_media(&one,&s,report);
    assert(!s.passed && !strcmp(s.message,gone));
    assert(connections==asked);
#if !KUI_SCI2_NETWORK_GUI
    /* A card that cannot answer proves nothing about the missing game. */
    kui_games_media_run(&job,&s,log_line,cancelled,fail_at_alpha);
    assert(fail_reads);
    fail_reads=false;
    assert(!s.passed && !s.stopped && s.errors==1 && strstr(s.lines[0],"Games checked: 0 "));
    assert(!strcmp(s.message,"Artwork failed for Alpha. Check diagnostics."));
    for(unsigned i=0;i<s.line_count;i++) assert(!strstr(s.lines[i],"No longer"));
#endif
    puts("PASS an old game list: missing games and folders are listed once, the last game is reached, a read error still ends the scan");
}
/* Retry with one deleted game, one replaced by another disc at the same
 * path, one the saved list does not have, and one that is fine. */
static void retry_gone(void) {
    static const char *const names[]={"Alpha","Middle","New name","Zulu"};
    enum { DELETED, REPLACED, UNLISTED, FINE, failures };
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_media_report_entry row[failures];
    struct kui_media_report_writer *w=kui_media_report_begin(true,KUI_GAMES_MEDIA_PREVIEW,log_line);
    assert(w);
    for(unsigned i=0;i<failures;i++) {
        row[i]=(struct kui_media_report_entry){.category="Connection failure",.asset="Preview",
            .product="MK-51052",.reason="Website returned HTTP 403"};
        snprintf(row[i].title,sizeof(row[i].title),"%s",names[i]);
        snprintf(row[i].path,sizeof(row[i].path),"/Games/%s/disc.gdi",names[i]);
        struct kui_media_report_entry other={.category="Unavailable",.asset="Manual",.path="/Games/Beta/disc.gdi",
            .title="Kept",.reason="No source listed for this asset"};
        kui_media_report_add(w,&row[i]);
        kui_media_report_add(w,&other);
    }
    assert(kui_media_report_finish(w,"Completed with errors",true));
    edit_card("0:/Games/Alpha");
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename("0:/Games/Beta","0:/Games/New name")==FR_OK);
    change_card_byte("0:/Games/Middle/track03.bin",16+64);
    new_session();
    struct kui_games_media_job job={.all=true,.retry_failed=true,.kinds=7};
    struct kui_media_report_page page;
    struct kui_app_status s;
    scan_media(&job,&s,report);
    assert(s.passed && !s.errors && !strcmp(s.message,"Retry finished.") && clips==1 && connections==1);
    assert(!strcmp(s.lines[2],"No longer on the card: 1"));
    assert(!strcmp(s.lines[3],"Changed since the last scan: 2. Use Start scan for them."));
    unsigned cursor=0,seen=0;
    do {
        assert(kui_media_report_read_page(cursor,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==7);
        for(unsigned i=0;i<page.count;i++,seen++) {
            const struct kui_media_report_entry *e=&page.entries[i];
            /* The installed game has no row, only the kept one after it. */
            if(seen&1 || seen==6) assert(!strcmp(e->title,"Kept") && !strcmp(e->category,"Unavailable"));
            else if(seen) assert(!memcmp(e,&row[seen/2],sizeof(*e)));
            else assert(!strcmp(e->category,"Not on card") && !strcmp(e->asset,"Game") && !strcmp(e->title,"Alpha") &&
                !strcmp(e->path,row[0].path) && !strcmp(e->product,"MK-51052"));
        }
        cursor=page.next;
    } while(cursor);
    assert(seen==7);
    uint8_t before[32],after[32];
    report_digest(before);
    kui_games_media_run(&job,&s,log_line,cancelled,report);
    assert(!s.passed && !s.stopped && !strcmp(s.message,"Game changed or unavailable. Refresh library and scan again."));
    assert(clips==1 && connections==1 && !kui_media_report_saved());
    report_digest(after);
    assert(!memcmp(before,after,sizeof(before)));
    puts("PASS Retry: a missing game is listed, two changed ones are kept, the last is installed; a second Retry asks for nothing");
}
static void loose_progress(const struct kui_app_status *s) {
    assert(!strstr(s->message,"Checking Manual on SD:") && !strstr(s->message,"Checking Preview on SD:"));
    report(s);
}
static void loose_bins(void) {
    static const char *const paths[]={
        "0:/Games/Known Disc/disc.GDI","0:/Games/Known Disc/track01.bin",
        "0:/Games/Known Disc/track02.raw","0:/Games/Known Disc/track03.bin",
        "0:/Games/Known Disc/Other Game (Japan)17.bin","0:/Games/Standalone17.bin"
    };
    enum { files=sizeof(paths)/sizeof(*paths) };
    uint8_t before[files][32],after[32];
    kui_games_storage_hold(true);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    for(unsigned i=0;i<files;++i)card_digest(paths[i],before[i]);
    assert(kui_games_storage_release());
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_page rows;
    assert(kui_games_library_rows("/Games/Known Disc","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled));
    /* The referenced tracks remain hidden, and neither visible image was removed. */
    assert(rows.count==2);
    unsigned gdi=!strcmp(rows.entries[1].path,paths[0]+2);
    const struct kui_games_entry *disc=&rows.entries[gdi],*extra=&rows.entries[1-gdi];
    assert(!strcmp(disc->path,paths[0]+2) && !strcmp(extra->path,paths[4]+2));
    struct kui_games_media_job job={.selected=*extra,
        .kinds=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW};
    for(unsigned pass=0;pass<3;++pass) {
        /* First select just the loose file, then run a full manual scan twice. */
        if(pass) {job.all=true;job.kinds=KUI_GAMES_MEDIA_MANUAL;}
        struct kui_app_status status;
        scan_media(&job,&status,pass?report:loose_progress);
        assert(status.passed && !card_open && !mock.online);
        assert(connections==(pass?1u:0u) && pages==(pass?page_count:0u) && !pdfs && !covers && !clips);
        assert(strstr(status.lines[0],pass?"Games checked: 2":"Games checked: 0"));
        assert(strstr(status.lines[1],pass?"Unmatched games: 1":"Unmatched games: 0"));
        assert(strstr(status.lines[2],"1 possible extra BIN"));
        struct kui_media_report_page page;
        assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK &&
            page.total==(pass?2u:1u) && page.count==page.total && !strcmp(page.status,"Completed"));
        unsigned warning=strcmp(page.entries[0].path,extra->path)!=0;
        assert(warning<page.count);
        const struct kui_media_report_entry *e=&page.entries[warning];
        assert(!strcmp(e->path,extra->path) && !strcmp(e->title,"Other Game (Japan)17.bin") &&
            !strcmp(e->category,"Check folder") && !strcmp(e->asset,"BIN file") && strstr(e->reason,"GDI/CUE"));
        if(pass) {
            e=&page.entries[1-warning];
            assert(!strcmp(e->path,paths[5]+2) && !strcmp(e->category,"Unmatched") &&
                !strcmp(e->reason,kui_media_reason_text(KUI_MEDIA_REASON_DISC_ID)));
        }
    }
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    verify_media(disc,KUI_MEDIA_MANUAL,page_count);
    for(unsigned i=0;i<files;++i) {
        card_digest(paths[i],after);
        assert(!memcmp(before[i],after,sizeof(after)));
    }
    assert(kui_games_storage_release());
    puts("PASS loose BIN advisory, standalone unmatched, valid GDI manual and all original bytes preserved");
}
/* A recovered timeout remains visible in the text log, while its HTTP
 * attempts must never appear as issues in the console report reader. */
static void trace_report(unsigned issues,char *text,UINT cap) {
    struct kui_media_report_page page;
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK);
    assert(page.total==issues && page.count==issues && !page.next);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL file;
    UINT bytes;
    assert(f_open(&file,KUI_MEDIA_REPORT_PATH,FA_READ)==FR_OK && f_size(&file)<cap);
    assert(f_read(&file,text,cap-1,&bytes)==FR_OK && bytes==f_size(&file));
    assert(f_close(&file)==FR_OK && kui_games_storage_release());
    text[bytes]=0;
}
static void trace_rollover(void) {
    struct kui_media_report_writer *w=kui_media_report_begin(true,KUI_GAMES_MEDIA_MANUAL,log_line);
    assert(w);
    char line[128],text[4096];
    for(unsigned i=1;i<=31;i++) {
        snprintf(line,sizeof(line),"request %u\tfrom\r\nserver\177end",i);
        kui_media_report_trace(w,line);
    }
    assert(kui_media_report_finish(w,"Completed",true));
    trace_report(0,text,sizeof(text));
    /* Only attempts 8 through 31 fit. Embedded controls become spaces and
     * cannot introduce another row, field or page marker. */
    const char *p=strstr(text,"\n# HTTP ");
    assert(p);
    ++p;
    for(unsigned i=8;i<=31;i++) {
        int n=snprintf(line,sizeof(line),"# HTTP request %u from  server end\n",i);
        assert(n>0 && (size_t)n<sizeof(line) && !strncmp(p,line,(size_t)n));
        p+=n;
    }
    assert(!*p);
    puts("PASS media traces: newest 24 of 31, escaped fields, zero findings");
}
static void bmx_trace(bool timeout) {
    char text[4096];
    trace_report((unsigned)timeout,text,sizeof(text));
    const char *p=text;
    unsigned traces=0;
    while((p=strstr(p,"\n# HTTP "))) {++traces;++p;}
    assert(traces==(timeout?12u:18u));
    const char *first=strstr(text,"page=11 timeout ia800809.us.archive.org reused=1 retries=0 22000ms 1024/65186 B");
    assert(first && strstr(first,timeout?
        "page=11 timeout ia800809.us.archive.org reused=0 retries=1 52000ms 1024/65186 B":
        "page=11 ok ia800809.us.archive.org reused=0 retries=1 7000ms 65186/65186 B"));
}
/* Build a paged v1 report with the real failed row away from both ends.
 * Deliberately mix unavailable and unmatched notes with the one retry. */
static void retry_note(unsigned i,struct kui_media_report_entry *note) {
    /* Row 48 in the existing report fixture is its sole unmatched entry. */
    report_test_entry(i==39?48:i,note);
}
static void retry_report(const struct kui_media_report_entry *failure) {
    struct kui_media_report_writer *w=kui_media_report_begin(true,7,log_line);
    assert(w);
    for(unsigned i=0;i<44;i++) {
        if(i==7 && failure) kui_media_report_add(w,failure);
        struct kui_media_report_entry note;
        retry_note(i,&note);
        kui_media_report_add(w,&note);
    }
    assert(kui_media_report_finish(w,failure?"Completed with errors":"Completed",true));
}
static void cancel_retry(const struct kui_app_status *s) {
    if(strstr(s->message,"Checking Manual on SD:")) stopping=true;
}
static void no_retry_download(const struct kui_games_media_job *job,bool cancel) {
    struct kui_app_status status;
    assert(kui_games_storage_release());
    kui_games_media_run(job,&status,log_line,cancelled,cancel?cancel_retry:report);
    assert(status.complete && status.stopped==cancel && !connections && !pages && !mock.online && !card_open);
#if KUI_SCI2_NETWORK_GUI
    assert(!guard.active && !guard.paused && guard.opens==guard.closes);
#endif
    stopping=false;
}
static void report_digest(uint8_t digest[32]) {
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    card_digest(KUI_MEDIA_REPORT_PATH,digest);
    assert(kui_games_storage_release());
}
#if KUI_SCI2_NETWORK_GUI
static unsigned armed_writes;
static void arm_lookup_timeout(const struct kui_app_status *s) {
    const char *asset=guard.after_network?"Checking Manual on SD:":"Checking Artwork on SD:";
    if(!guard.armed && !strncmp(s->message,asset,strlen(asset))) {
        assert(guard.active && !guard.paused && mock.online==guard.after_network);
        guard.armed=true;armed_writes=guard.writes;
    }
}
static bool scan_line(const struct kui_app_status *s,const char *text) {
    for(unsigned i=0;i<s->line_count;i++) if(strstr(s->lines[i],text)) return true;
    return false;
}
static void sci2_lookup_timeouts(struct kui_games_media_job job) {
    /* Reuse the fully populated synthetic card. On the third pass, force
     * one cover request so the timeout during the cached manual lookup
     * also checks network shutdown before the SCI2 handoff. */
    job.all=true;
    for(unsigned pass=0;pass<3;pass++) {
        bool repeat=pass==1,online=pass==2;
        if(online) job.artwork_mode=KUI_ART_REDOWNLOAD;
        uint8_t before[32],after[32];
        report_digest(before);
        unsigned opened=guard.opens,pauses=guard.pauses,reports=guard.legacy_writes;
        unsigned net=connections,art=covers,books=pages,videos=clips;
        guard.after_network=online;
        guard.armed=false;
        guard.timeouts=repeat?2u:1u;
        struct kui_app_status s;
        kui_games_media_run(&job,&s,log_line,cancelled,arm_lookup_timeout);
        assert(guard.armed && !guard.timeouts);
        assert(guard.opens==opened+2 && guard.closes==guard.opens);
        assert(guard.pauses==pauses);
        assert(!mock.online && !card_open && !guard.active && !guard.paused);
        assert(connections==net+online && covers==art+online && pages==books && clips==videos);
        /* The new game list is saved before the first game. After that a
         * local check and its retry write nothing. */
        if(!online) assert(guard.writes==armed_writes);
        assert(s.complete && !s.stopped && s.passed==!repeat && s.errors==(unsigned)repeat);
        assert(strstr(s.lines[1],"Unavailable assets: 0") && strstr(s.lines[1],"Unmatched games: 0"));
        if(repeat) {
            assert(strstr(s.message,"SCI2 SD read timed out") && strstr(s.lines[0],"Games checked: 0"));
            assert(strstr(s.message,"Start scan") && scan_line(&s,"Diagnostics"));
            assert(scan_line(&s,"Stopped at Artwork: Local Game") && !scan_line(&s,"SCI2 read recovered"));
            assert(strstr(s.lines[0],"Installed: 0") && strstr(s.lines[0],"Already present: 0"));
            assert(!kui_media_report_saved() && guard.legacy_writes==reports);
            report_digest(after);
            assert(!memcmp(before,after,sizeof(before)));
        } else {
            assert(strstr(s.lines[0],online?"Games: 1":"Games checked: 1"));
            assert(strstr(s.lines[0],"Installed: 0") && strstr(s.lines[0],"Already present: 3"));
            assert(scan_line(&s,"SCI2 read recovered") && !scan_line(&s,"Failed"));
            assert(kui_media_report_saved() && guard.legacy_writes>reports);
            struct kui_media_report_page page;
            assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK);
            assert(!strcmp(page.status,"Completed (SD retry)") && !page.total);
            assert(kui_games_storage_release());
        }
    }
    guard.armed=false;
    puts("PASS SCI2 read timeout during cached artwork and manual checks, exact counts, one reconnect, prior report retained on repeat failure");
}
static void arm_preview_lookup(const struct kui_app_status *s) {
    if(strstr(s->message,"Checking Preview on SD:")) guard.armed=true;
}
static void sci2_preview_waits(struct kui_games_media_job job) {
    /* A single synthetic game. Keep the completed clip for one offline hit,
     * then interrupt a fresh download after its first progress event. */
    job.all=false;
    job.kinds=KUI_GAMES_MEDIA_PREVIEW;
    char path[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(&job.selected,KUI_MEDIA_PREVIEW,path));
    enum { CANCEL, WAIT, RETRY_WAIT, CACHED, BLOCK };
    for(unsigned pass=CANCEL;pass<=BLOCK;++pass) {
        if(pass!=CACHED && pass!=WAIT) {
            assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
            assert(f_unlink(path)==FR_OK && kui_games_storage_release());
        }
        uint8_t before[32],after[32];
        if(pass==BLOCK) report_digest(before);
        unsigned attempts=guard.preview_calls, opens=guard.opens, reports=guard.legacy_writes, net=connections;
        guard.cancel_clip=pass==CANCEL;
        guard.stall_clip=pass==BLOCK;
        guard.delayed=pass==WAIT || pass==RETRY_WAIT;
        guard.timeouts=pass==RETRY_WAIT;
        struct kui_app_status s;
        kui_games_media_run(&job,&s,log_line,cancelled,arm_preview_lookup);
        guard.armed=false;
        assert(s.complete && !mock.online && !card_open && !guard.active && !guard.preview && !guard.timeouts);
        assert(guard.preview_calls==attempts+1+(pass==RETRY_WAIT));
        assert(guard.opens==opens+1+(pass==RETRY_WAIT) && guard.closes==guard.opens);
        assert(connections==net+(pass!=CACHED));
        assert(scan_line(&s,"SCI2 preview write needed extra time.")==guard.delayed);
        if(pass==BLOCK) {
            assert(guard.blocked && guard.paused && !s.passed && !s.stopped);
            assert(strstr(s.message,"Power off") && strstr(s.message,"TX poll timeout w=3361"));
            assert(scan_line(&s,"Stopped at Preview download") && !kui_media_report_saved());
            assert(guard.legacy_writes==reports);
            /* Simulate a cold start only after checking that no report was written. */
            guard.blocked=guard.failed=guard.block_next=guard.stall_clip=guard.paused=false;
            report_digest(after);
            assert(!memcmp(before,after,sizeof(before)));
        } else {
            assert(!guard.paused && s.stopped==(pass==CANCEL) && s.passed==!s.stopped);
            stopping=false;
            struct kui_media_report_page page;
            assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK);
            assert(!strcmp(page.status,pass==CANCEL?"Stopped":pass==CACHED?"Completed":
                           pass==WAIT?"Completed (SD wait)":"Completed (SD retry + wait)"));
            assert(kui_games_storage_release());
        }
    }
    puts("PASS SCI2 preview waits, fresh scope after read recovery, cache, cancellation and blocked write");
}
#endif
static void retry_bmx(struct kui_games_media_job job,const struct kui_games_entry *game,
                      const uint8_t expected[32],const char *checkpoint) {
    struct kui_media_report_page page;
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==1);
    struct kui_media_report_entry failure=page.entries[0];
    assert(!strcmp(failure.category,"Connection failure") && !strcmp(failure.asset,"Manual page 11"));
    assert(!strcmp(failure.path,game->path) && failure.product[0]);
    assert(strstr(failure.reason,"ia800809.us.archive.org") && strstr(failure.reason,"1024/65186") &&
           strstr(failure.reason,"retries=1") && strstr(failure.reason,"reused=0") &&
           strstr(failure.reason,"52000ms"));
    job.retry_failed=true;
    job.kinds=7;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_rename(KUI_MEDIA_REPORT_PATH,"0:/KUI/media/last-scan.bak")==FR_OK);
    no_retry_download(&job,false); /* Older reports can be viewed but never replayed. */
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_OK && page.total==1);
    assert(!strncmp(page.status,"Previous:",9));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_unlink("0:/KUI/media/last-scan.bak")==FR_OK);
    /* A regular all-games scan would encounter a second, unrelated image. */
    art_write("0:/Games/Unrelated.bin","unrelated",9);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_page rows;
    assert(kui_games_library_rows("/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled) && rows.count==2);
    no_retry_download(&job,false); /* No last scan. */
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_NONE);
    uint8_t before[32],after[32];
    trace_rollover();
    retry_report(NULL);
    report_digest(before);
    no_retry_download(&job,false); /* No connection failures. */
    report_digest(after);
    assert(!memcmp(before,after,sizeof(before)));
    struct kui_media_report_entry stale=failure;
    strcpy(stale.product,"BAD-IDENT");
    retry_report(&stale);
    no_retry_download(&job,false); /* Same path but a different product. */
    retry_report(&failure);
    report_digest(before);
    no_retry_download(&job,true); /* Cancel while the retry is selected. */
    report_digest(after);
    assert(!memcmp(before,after,sizeof(before)));

    struct kui_app_status status;
    scan_media(&job,&status,report);
    assert(status.complete && status.passed && !status.stopped && !status.errors);
    assert(connections==1 && !covers && !small_requests && !pdfs && !clips && !mock.online && !card_open);
    assert(observed_resume && pages==7 && direct_pages==6 && !manual_retries);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    char path[KUI_GAMES_FILE_CAP];
    FILINFO info;
    assert(kui_media_file_path(game,KUI_MEDIA_MANUAL,path) && f_stat(checkpoint,&info)==FR_NO_FILE);
    verify_media(game,KUI_MEDIA_MANUAL,17);
    card_digest(path,after);
    assert(!memcmp(expected,after,sizeof(after)));
    unsigned cursor=0,seen=0;
    do {
        assert(kui_media_report_read_page(cursor,&page,log_line)==KUI_MEDIA_REPORT_OK);
        assert(page.total==44 && page.first==seen);
        for(unsigned i=0;i<page.count;i++) {
            struct kui_media_report_entry note;
            retry_note(seen++,&note);
            const struct kui_media_report_entry *e=&page.entries[i];
            assert(!strcmp(e->title,note.title) && !strcmp(e->product,note.product) &&
                   !strcmp(e->path,note.path) && !strcmp(e->asset,note.asset) &&
                   !strcmp(e->category,note.category) && !strcmp(e->reason,note.reason));
        }
        cursor=page.next;
    } while(cursor);
    assert(seen==44 && kui_games_storage_release());
    puts("PASS Retry failed downloads: one manual resumed, 44 notes preserved, missing/backup/stale/cancelled reports offline");
}
static void regional_manuals(bool retry) {
    kui_games_storage_hold(true);
    assert(kui_games_library_scan("/Games",false,log_line,cancelled));
    struct kui_games_page rows;
    assert(kui_games_library_rows(revolt?"/Games/Group E1":"/Games","",0,KUI_GAMES_VIEW_LIST,&rows,log_line,cancelled));
    if(revolt) {
        assert(rows.count==3 && strstr(rows.entries[0].name,"Europe") &&
            strstr(rows.entries[1].name,"Japan") && strstr(rows.entries[2].name,"USA"));
    } else assert(rows.count==1 && strstr(rows.entries[0].name,"Dave Mirra"));
    char reference[4096],paths[3][KUI_GAMES_FILE_CAP];
    const char *digest_name=revolt?"revolt":bmx_exhaust?"bmx-prefix":"bmx";
    assert(snprintf(reference,sizeof(reference),"%s/%s.sha256",fixtures,digest_name)<(int)sizeof(reference));
    FILE *file=fopen(reference,"rb");
    uint8_t expected[32],digest[32];
    assert(file && fread(expected,1,sizeof(expected),file)==sizeof(expected) && !fclose(file));
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_MANUAL};
#if KUI_SCI2_NETWORK_GUI
    if(bmx) job.route=KUI_INTERNET_BBA;
#endif
    const char item[]="Dave_Mirra_Freestyle_BMX_2000_U";
    char checkpoint[48];
    snprintf(checkpoint,sizeof(checkpoint),"0:/KUI/media/p%08lx.kpr",
        (unsigned long)kui_crc32_capture(0,item,strlen(item)));
    if(retry) {retry_bmx(job,&rows.entries[0],expected,checkpoint);return;}
    if(bmx_exhaust) {
        /* No PDF in this catalogue entry. Fail both page 11 requests and
         * verify exactly ten pages survived, without publishing a KDM. */
        struct kui_app_status status;
        scan_media(&job,&status,report);
        assert(status.complete && !status.passed && !status.stopped && status.errors==1);
        assert(connections==1 && !pdfs && pages==12 && direct_pages==10 && manual_retries==1);
        assert(observed_wait && observed_stall && kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        FILINFO info;
        assert(kui_media_file_path(&rows.entries[0],KUI_MEDIA_MANUAL,paths[0]));
        assert(f_stat(paths[0],&info)==FR_NO_FILE && f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE);
        card_digest(checkpoint,digest);
        assert(!memcmp(expected,digest,sizeof(digest)) && kui_games_storage_release());
        bmx_trace(true);
        puts("PASS Dave Mirra: both page 11 attempts stalled, ten complete pages retained, no partial KDM");
        return;
    }
    for(unsigned repeat=0;repeat<2;++repeat) {
        struct kui_app_status status;
        scan_media(&job,&status,report);
        assert(status.passed && !card_open && !mock.online && connections==1 && !pdfs);
        if(!repeat && bmx_stall)bmx_trace(false);
        if(revolt) {
            assert(pages==13 && manual_retries==1 && manual_copies==2 && strstr(status.lines[0],"Games checked: 3"));
            assert(strstr(status.lines[0],repeat?"Already present: 3":"Installed: 3"));
            if(!repeat)assert(strstr(status.lines[2],"US English manuals used for other regions: 2"));
        } else {
            if(bmx_resume) assert(observed_resume && pages==7 && direct_pages==6 && !manual_retries);
            else {
                assert(pages==(bmx_stall?18u:17u) && direct_pages==(bmx_stall?10u:16u));
                assert(manual_retries==(unsigned)bmx_stall && observed_wait && observed_stall==bmx_stall);
            }
            assert(strstr(status.lines[0],repeat?"Already present: 1":"Installed: 1"));
            if(!repeat)assert(strstr(status.lines[2],"US English manuals used for other regions: 1"));
        }
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        for(unsigned i=0;i<rows.count;++i) {
            const struct kui_games_entry *entry=&rows.entries[i];
            verify_media(entry,KUI_MEDIA_MANUAL,revolt?12:17);
            assert(kui_media_file_path(entry,KUI_MEDIA_MANUAL,paths[i]));
            for(unsigned j=0;j<i;++j)assert(strcmp(paths[i],paths[j]));
            card_digest(paths[i],digest);
            assert(!memcmp(expected,digest,sizeof(digest)));
        }
        FILINFO info;
        if(bmx_resume)assert(f_stat(checkpoint,&info)==FR_NO_FILE);
        assert(f_stat("0:/KUI/media/fetch.tmp",&info)==FR_NO_FILE && kui_games_storage_release());
    }
#if KUI_SCI2_NETWORK_GUI
    puts("PASS one SCI2 session per media scan, network closed before bus, report saved after restore");
#endif
    if(revolt) puts("PASS Re-Volt EU/JP/US: page 2 stalled at 17796/56410, 13 requests, 3 verified manuals, offline repeat");
    else if(bmx_resume) puts("PASS Dave Mirra: cold resume fetched only pages 11-17, verified full KDM and offline repeat");
    else puts(bmx_stall?"PASS Dave Mirra: page 11 stalled at 1024/65186, retried once via original URL, verified 17 pages and offline repeat":
        "PASS Dave Mirra: one canonical page and 16 direct pages, verified 17 pages and offline repeat");
}
int main(int argc,char **argv) {
    fault_card_path=argc>1 ? argv[1] : NULL;
    setvbuf(stdout,NULL,_IOLBF,0); /* A failed check keeps the lines before it. */
    if(argc<3 || argc>5) return 2;
    large_source=argc==5 && !strcmp(argv[4],"4k");
    bool discs=argc==5 && !strcmp(argv[4],"discs");
    bool previews=argc==5 && !strcmp(argv[4],"preview-batch");
    bool skies=discs || previews || (argc==5 && !strcmp(argv[4],"skies"));
    release_url=skies?"Skies%20of%20Arcadia":"Crazy%20Taxi";
    book_url=skies?"/Skies_Of_Arcadia_2000_U/page/n":"/Crazy_Taxi_2000_U/page/n";
    page_count=skies?18:13;
    fixtures=argv[2];
    card=fopen(argv[1],"r+b");
    struct stat st;
    assert(card && !fstat(fileno(card),&st));
    sectors=(uint64_t)st.st_size/512;
    if(argc==5 && !strcmp(argv[4],"frogger")) {
        frogger_reuse();
        assert(!fclose(card));
        return 0;
    }
    if(argc==5 && !strcmp(argv[4],"loose")) {
        loose_bins();
        assert(!fclose(card));
        return 0;
    }
    if(argc==5 && !strcmp(argv[4],"failed-files")) {
        release_url="Skies%20of%20Arcadia";
        failed_files();
        assert(!fclose(card));
        return 0;
    }
    if(argc==5 && (!strcmp(argv[4],"changed-card") || !strcmp(argv[4],"old-list") || !strcmp(argv[4],"retry-gone"))) {
        release_url="Skies%20of%20Arcadia";
        if(!strcmp(argv[4],"old-list")) old_list();
        else if(!strcmp(argv[4],"retry-gone")) retry_gone();
        else changed_card();
        assert(!fclose(card));
        return 0;
    }
    revolt=argc==5 && !strcmp(argv[4],"revolt");
    bmx_exhaust=argc==5 && !strcmp(argv[4],"bmx-exhaust");
    bool retry=argc==5 && !strcmp(argv[4],"bmx-retry");
    bmx_resume=retry || (argc==5 && !strcmp(argv[4],"bmx-resume"));
    bmx_stall=bmx_exhaust || (argc==5 && !strcmp(argv[4],"bmx-stall"));
    bmx=bmx_stall || bmx_resume || (argc==5 && !strcmp(argv[4],"bmx"));
    if(revolt || bmx) {
        regional_manuals(retry);
        assert(!fclose(card));
        return 0;
    }
    if(argc==5 && !strcmp(argv[4],"cleanup")) {
        artwork_cleanup_card();
        assert(!fclose(card));
        return 0;
    }
    if(previews) {
        preview_batch();
        assert(!fclose(card));
        return 0;
    }
    if(discs) {
        media_scan_report_card();
        media_scan_marks_card();
        multidisc_media();
        assert(!fclose(card));
        return 0;
    }
    struct kui_games_page page;
    assert(kui_games_list("/Games",0,&page,log_line,cancelled) && page.count==1);
    struct kui_games_media_job job = {.all=true,.kinds=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW,
        .selected=page.entries[0]};
    struct kui_app_status status;
    /* A rescan first caches the blue disc texture; internet box art supersedes it. */
    struct kui_games_scan_counts counts;
    assert(kui_games_scan(&status,&counts,report,log_line,cancelled) && counts.disc==1);
    kui_games_storage_hold(true);
    /* A fresh cover record can supply the same IP identity as a direct
     * image read. A previously built record cannot vouch for a live IP. */
    struct kui_games_entry probe=job.selected;
    strcpy(probe.name,"Identity test");
    struct kui_games_disc_identity identity={0},direct;
    bool present;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(kui_games_media_identity(probe.path,&direct,log_line,cancelled)==KUI_GAMES_IDENTITY_FOUND);
    assert(kui_games_prepare_media_cover(&probe,&present,&identity,log_line,cancelled) && !present);
    assert(identity.number==1 && identity.total==1 && !strcmp(identity.version,"V1.000"));
    assert(identity.number==direct.number && identity.total==direct.total && !strcmp(identity.version,direct.version));
    assert(identity.product[0] && !strcmp(identity.product,direct.product) &&
        !strcmp(identity.title,direct.title) && !strcmp(identity.region,direct.region));
    memset(&identity,0,sizeof(identity));
    assert(kui_games_prepare_media_cover(&probe,&present,&identity,log_line,cancelled) && !present && !identity.product[0]);
    assert(kui_games_storage_release());
    if(large_source) {
        static uint16_t pixels[PIXEL_BYTES/2];
        job.all=false;
        job.kinds=KUI_GAMES_MEDIA_ART;
        kui_test_start_scan_heap();
        scan_media(&job,&status,report);
        size_t peak=kui_test_stop_scan_heap();
        assert(status.passed && covers==1 && small_requests==1 && origin_bytes>3u*1024u*1024u);
        /* Both streaming decoders fit these 4K fixtures into a 1 MiB scan budget. */
        assert(peak>0 && peak<1024u*1024u);
        kui_games_covers_cache_clear();
        visible_pixels(&job.selected,pixels);
        assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
        assert_new_layout(&job.selected,pixels);
        assert(kui_games_storage_release());
        cover_only(&job,false);
        FILE *out=fopen(argv[3],"wb");
        assert(out);
        for(unsigned i=0;i<PIXEL_BYTES/2;++i)
            assert(fputc(pixels[i]&255,out)!=EOF && fputc(pixels[i]>>8,out)!=EOF);
        assert(!fclose(out) && !fclose(card));
        printf("4K Games scan: %zu input bytes, %zu peak bytes of new heap allocations, %u thumbnail bytes\n",
               origin_bytes,peak,(unsigned)(16+PIXEL_BYTES+KUI_COVER_HEADER_BYTES));
        return 0;
    }
    cancel_page=true;
    scan_media(&job,&status,report);
    assert(status.stopped && covers==1 && pages==1 && !clips && !card_open && !mock.online);
    stopping=false;
    stall_page=true;
    scan_media(&job,&status,report);
    assert(!stall_page);
    log_line("Result: %s",status.message);
    assert(status.passed && small_requests==1 && covers==1 && pages==2+page_count && clips==1);
    char primary[4096];
    assert(snprintf(primary,sizeof(primary),"%s/small.jpg",fixtures)<(int)sizeof(primary));
    assert(used_small==(access(primary,R_OK)==0));
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    verify_media(&job.selected,KUI_MEDIA_MANUAL,page_count);
    verify_media(&job.selected,KUI_MEDIA_PREVIEW,100);
    /* Browse the same saved clip from an open card, then skip to its last
     * frame as a late background reader would. No network session is active. */
    struct kui_hover_clip hover = {0};
    static uint16_t first_frame[KUI_PREVIEW_FRAME_BYTES/2], last_frame[KUI_PREVIEW_FRAME_BYTES/2];
    assert(kui_hover_clip_open(&hover,&job.selected,log_line,cancelled) && hover.frames == 100);
    assert(kui_hover_clip_read(&hover,0,first_frame,cancelled));
    assert(kui_hover_clip_read(&hover,99,last_frame,cancelled));
    assert(memcmp(first_frame,last_frame,sizeof(first_frame)));
    kui_hover_clip_close(&hover);
    assert(!hover.open && !mock.online);
    assert(completed_prefix);
    assert(kui_games_storage_release());
    /* Both scan scopes reuse completed files without opening a connection. */
    unsigned opens=connections;
    for(unsigned scope=0;scope<2;++scope) {
        job.all=scope==0;
        unsigned calls=read_calls,blocks_read=read_sectors;
        refresh_reads=0;
        scan_media(&job,&status,report);
        printf("Warm media %s: %u card reads, %u sectors, %u connections, %u reads for the game list; %s\n",
            job.all?"all":"selected",read_calls-calls,read_sectors-blocks_read,
            connections-opens,refresh_reads,status.lines[0]);
        assert((refresh_reads!=0)==job.all);
        calls+=refresh_reads; /* The game list has its own cost, the same for any number of media. */
        /* Compare only the standard synthetic card geometries. These
         * budgets are below their former 336 and 227 read requests. */
        const char *image=strrchr(argv[1],'/');
        if(argc==5 && image && !strcmp(argv[3],"-") && !skies) {
            if(!strcmp(image,"/fat32.img")) assert(read_calls-calls<=310);
            if(!strcmp(image,"/exfat.img")) assert(read_calls-calls<=150);
        }
        assert(status.passed && connections==opens && small_requests==1 &&
            covers==1 && pages==2+page_count && clips==1 && !card_open);
    }
#if KUI_SCI2_NETWORK_GUI
    sci2_lookup_timeouts(job);
#endif
    exercise_cover(&job,argc>=4 && strcmp(argv[3],"-") ? argv[3] : NULL);
#if KUI_SCI2_NETWORK_GUI
    sci2_preview_waits(job);
#endif
    assert(!card_open && !fclose(card));
    puts("PASS library download, partial page 2 retry, on-card pixels/pages/frames, and selected-game skip");
    return 0;
}
