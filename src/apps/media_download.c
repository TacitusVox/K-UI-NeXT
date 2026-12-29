/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/media_download.h"
#include "kui/media_container.h"
#include "kui/artwork_validators.h"
#include "kui/artwork_cleanup.h"
#include "kui/games_covers.h"
#include "kui/internet_cover.h"
#include "kui/internet_extra.h"
#include "kui/hash.h"
#include "manual_route.h"
#include "kui/internet_preview.h"
#include "kui/preview_prefix.h"
#include "kui/compact_cover.h"
#include "kui/game_cover.h"
#include "kui/game_image.h"
#include "kui/games_library.h"
#include "kui/games_media_storage.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MEDIA_DIR "0:/KUI/media"
#define GUIDE_DIR "0:/KUI/assets/guides/"
/* Owned exclusively by the Games storage worker. A retry reclaims its staging files. */
#define MEDIA_TEMP MEDIA_DIR "/fetch.tmp"
#define VIDEO_TEMP MEDIA_DIR "/video.tmp"
#define SMALL_COVER_MAX (128u * 1024u)
#define SOURCE_VIDEO_MAX (32u * 1024u * 1024u)

static bool stopped(kui_cancel_fn cancel) { return cancel && cancel(); }
const char *kui_artwork_batch_checked(const struct kui_media_game *game,const char *release) {
    const struct kui_artwork_batch *batch = game->artwork_batch;
    if(!batch || !release || !*release || !game->entry->media_disc1_key[0] ||
       strcmp(batch->group,game->entry->media_disc1_key)) return NULL;
    for(unsigned i=0;i<batch->count;i++)
        if(!strcmp(release,batch->checked[i].release)) return batch->checked[i].master;
    return NULL;
}
void kui_artwork_batch_remember(const struct kui_media_game *game,const char *release,const char *master) {
    struct kui_artwork_batch *batch = game->artwork_batch;
    if(!batch || !release || !*release || !master || !*master || !game->entry->media_disc1_key[0] ||
       strlen(master) >= sizeof(batch->checked[0].master)) return;
    const char *group = game->entry->media_disc1_key;
    if(strcmp(batch->group,group)) {
        strcpy(batch->group,group);
        batch->count = 0;
    }
    for(unsigned i=0;i<batch->count;i++)
        if(!strcmp(batch->checked[i].release,release)) {
            if(batch->checked[i].master != master) strcpy(batch->checked[i].master,master);
            return;
        }
    if(batch->count == sizeof(batch->checked)/sizeof(batch->checked[0])) return;
    batch->checked[batch->count].release = release;
    strcpy(batch->checked[batch->count++].master,master);
}
static bool media_path(const struct kui_games_entry *entry, const char *folder, const char *ext,
        char out[KUI_GAMES_FILE_CAP]) {
    return entry && out && memchr(entry->name, 0, sizeof(entry->name)) &&
        memchr(entry->path, 0, sizeof(entry->path)) &&
        kui_games_media_path(entry->path, folder, ext, out, KUI_GAMES_FILE_CAP);
}
static const char *const media_extensions[] = {"kct", "kdm", "kpv"};
static bool set_media_path(const struct kui_games_entry *entry, const char *ext,
        char out[KUI_GAMES_FILE_CAP]) {
    if(!entry || !out) return false;
    const char *key = entry->media_disc1_key;
    if(!key[0]) return media_path(entry, MEDIA_DIR, ext, out);
    if(key[32] || strspn(key,"0123456789abcdef") != 32) return false;
    int n = snprintf(out,KUI_GAMES_FILE_CAP,"%s/%s.%s",MEDIA_DIR,key,ext);
    return n > 0 && n < (int)KUI_GAMES_FILE_CAP;
}
bool kui_media_file_path(const struct kui_games_entry *entry, enum kui_media_kind kind,
        char out[KUI_GAMES_FILE_CAP]) {
    if(kind == KUI_MEDIA_COVER) return media_path(entry,KUI_DOWNLOADED_COVERS,"kct",out);
    return (unsigned)kind <= KUI_MEDIA_PREVIEW && set_media_path(entry,media_extensions[kind],out);
}
bool kui_media_local_fallback(const struct kui_games_entry *entry, enum kui_media_kind kind,
        char out[KUI_GAMES_FILE_CAP]) {
    if(!entry || !entry->media_disc1_key[0] || (kind != KUI_MEDIA_MANUAL && kind != KUI_MEDIA_PREVIEW))
        return false;
    char local[33];
    if(!kui_games_media_key(entry->path,local) || !strcmp(local,entry->media_disc1_key)) return false;
    int n = snprintf(out,KUI_GAMES_FILE_CAP,"%s/%s.%s",MEDIA_DIR,local,media_extensions[kind]);
    return n > 0 && n < (int)KUI_GAMES_FILE_CAP;
}
bool kui_media_original_path(const struct kui_games_entry *entry, enum kui_media_kind kind,
        char out[KUI_GAMES_FILE_CAP]) {
    return kind == KUI_MEDIA_MANUAL && set_media_path(entry, "pdf", out);
}
/* FatFs cannot replace a destination atomically. Keep older locally authored
 * or downloaded clips playable throughout a refresh, including a power cut. */
static bool upgraded_preview_path(const char *path, char out[KUI_GAMES_FILE_CAP]) {
    size_t len = strlen(path);
    if(len < 4 || len >= KUI_GAMES_FILE_CAP || strcmp(path+len-4, ".kpv")) return false;
    memcpy(out, path, len+1);
    out[len-1] = '2';
    return true;
}
/* A selector may borrow one physical asset in the same directory. Never
 * follow references on writes, follow a second link, or read a path supplied
 * by the card. The owner and target must both be media-key filenames. */
#define MEDIA_PREFIX MEDIA_DIR "/"
#define MEDIA_BASE (sizeof(MEDIA_PREFIX)-1u)
#define ASSET_PATH (sizeof(MEDIA_PREFIX)+36u)
struct media_ref {
    char magic[4],owner[36],target[36];
    uint32_t bytes,stamp,crc;
};
_Static_assert(sizeof(struct media_ref)==88,"Media reference size");

static bool absent(FRESULT r) { return r==FR_NO_FILE || r==FR_NO_PATH; }
static const char *link_ext(const char *leaf) {
    if(strlen(leaf)!=36 || leaf[32]!='.' || strspn(leaf,"0123456789abcdef")!=32) return NULL;
    if(!strcmp(leaf+33,"kdm")) return "kml";
    if(!strcmp(leaf+33,"pdf")) return "kfl";
    if(!strcmp(leaf+33,"kpv")) return "kpl";
    if(!strcmp(leaf+33,"kp2")) return "kul";
    return NULL;
}
static bool link_path(const char *owner,char path[ASSET_PATH]) {
    if(strncmp(owner,MEDIA_PREFIX,MEDIA_BASE)) return false;
    const char *ext=link_ext(owner+MEDIA_BASE);
    if(!ext) return false;
    memcpy(path,owner,MEDIA_BASE+33);
    memcpy(path+MEDIA_BASE+33,ext,4);
    return true;
}
static uint32_t file_stamp(const FILINFO *info) {
    return ((uint32_t)info->fdate<<16)|info->ftime;
}
static bool compatible_names(const char *owner,const char *target) {
    if(!link_ext(owner) || !link_ext(target) || !memcmp(owner,target,32)) return false;
    return !strcmp(owner+33,target+33) ||
        (!strncmp(owner+33,"kp",2) && !strncmp(target+33,"kp",2));
}
static FRESULT read_ref(const char *path,struct media_ref *ref) {
    FIL f;
    FRESULT r=f_open(&f,path,FA_READ);
    if(r!=FR_OK) return r;
    UINT got=0;
    if(f_size(&f)==sizeof(*ref)) r=f_read(&f,ref,sizeof(*ref),&got);
    if(f_close(&f)!=FR_OK || r!=FR_OK) return FR_DISK_ERR;
    if(got!=sizeof(*ref) || memcmp(ref->magic,"KMS1",4) ||
       ref->crc!=kui_crc32_capture(0,ref,offsetof(struct media_ref,crc))) return FR_INVALID_OBJECT;
    return FR_OK;
}
static FRESULT shared_path(const char *owner,char *target,kui_cancel_fn cancel) {
    char path[ASSET_PATH],name[37]={0};
    struct media_ref ref;
    if(!link_path(owner,path)) return FR_NO_FILE;
    FRESULT r=read_ref(path,&ref);
    if(r!=FR_OK) return r==FR_INVALID_OBJECT || absent(r)?FR_NO_FILE:r;
    memcpy(name,ref.target,36);
    if(memcmp(ref.owner,owner+MEDIA_BASE,36) || !compatible_names(owner+MEDIA_BASE,name)) return FR_NO_FILE;
    memcpy(target,MEDIA_PREFIX,MEDIA_BASE);
    memcpy(target+MEDIA_BASE,name,sizeof(name));
    /* An upgrade can supersede a legacy silent clip. A real modern
     * preview installed at this selector always wins over a borrowed one. */
    if(!strcmp(owner+MEDIA_BASE+33,"kp2")) {
        char primary[ASSET_PATH];
        memcpy(primary,owner,sizeof(primary));
        primary[sizeof(primary)-2]='v';
        FIL f;
        if(stopped(cancel)) return FR_TIMEOUT;
        r=f_open(&f,primary,FA_READ);
        if(r==FR_OK) {
            struct kui_media_index index;
            enum kui_preview_index_result status=kui_preview_index(&f,&index);
            if(f_close(&f)!=FR_OK || status==KUI_PREVIEW_INDEX_IO_ERROR) return FR_DISK_ERR;
            if(status!=KUI_PREVIEW_INDEX_OK || index.version!=1) return FR_NO_FILE;
        } else if(!absent(r)) return r;
    }
    FILINFO info;
    if(stopped(cancel)) return FR_TIMEOUT;
    r=f_stat(target,&info);
    if(r!=FR_OK) return absent(r)?FR_NO_FILE:r;
    return !(info.fattrib&AM_DIR) && ref.bytes==info.fsize && ref.stamp==file_stamp(&info)?FR_OK:FR_NO_FILE;
}
FRESULT kui_media_resolve(const char *owner,char out[KUI_GAMES_FILE_CAP]) {
    if(!owner || !out || strlen(owner)>=KUI_GAMES_FILE_CAP) return FR_INVALID_NAME;
    FILINFO info;
    FRESULT r=f_stat(owner,&info);
    if(absent(r)) return shared_path(owner,out,NULL);
    if(r!=FR_OK) return r;
    if(info.fattrib&AM_DIR) return FR_INVALID_OBJECT;
    memmove(out,owner,strlen(owner)+1);
    return FR_OK;
}
static FRESULT open_media_read(FIL *file,const char *path,bool *shared,kui_cancel_fn cancel) {
    FRESULT r=f_open(file,path,FA_READ);
    if(!absent(r)) return r;
    if(stopped(cancel)) return FR_TIMEOUT;
    char target[ASSET_PATH];
    r=shared_path(path,target,cancel);
    if(shared) *shared=r==FR_OK;
    if(r==FR_OK && stopped(cancel)) return FR_TIMEOUT;
    return r==FR_OK?f_open(file,target,FA_READ):r;
}

FRESULT kui_media_open_preview(FIL *file, const char *path, struct kui_media_index *index,
        kui_cancel_fn cancel) {
    char upgraded[KUI_GAMES_FILE_CAP];
    bool damaged = false;
    bool upgrade = upgraded_preview_path(path, upgraded);
    for(;;) {
        if(stopped(cancel)) return FR_TIMEOUT;
        FRESULT r = open_media_read(file,upgrade ? upgraded : path,NULL,cancel);
        if(r == FR_OK) {
            enum kui_preview_index_result status = kui_preview_index(file, index);
            if(status == KUI_PREVIEW_INDEX_OK && (!upgrade || index->version == 2))
                return FR_OK;
            if(f_close(file) != FR_OK || status == KUI_PREVIEW_INDEX_IO_ERROR) return FR_DISK_ERR;
            /* A malformed upgrade must not hide a playable original. Keep
             * both files. A card read failure is never treated as a miss. */
            damaged = true;
        } else if(r != FR_NO_FILE && r != FR_NO_PATH) return r;
        if(!upgrade) return damaged ? FR_INVALID_OBJECT : r;
        upgrade = false;
    }
}
static bool ensure_dir(const char *path) {
    FILINFO info;
    FRESULT r = f_stat(path, &info);
    if(r == FR_OK) return (info.fattrib & AM_DIR) != 0;
    return (r == FR_NO_FILE || r == FR_NO_PATH) && f_mkdir(path) == FR_OK;
}
static bool valid_pdf(FIL *file) {
    uint8_t buf[128];
    FSIZE_t size = f_size(file);
    UINT got = 0;
    if(size < 14 || size > KUI_MANUAL_BYTES_MAX || f_lseek(file, 0) != FR_OK ||
       f_read(file, buf, 8, &got) != FR_OK || got != 8 || memcmp(buf,"%PDF-",5) ||
       buf[5] < '1' || buf[5] > '2' || buf[6] != '.' || buf[7] < '0' || buf[7] > '9')
        return false;
    /* A PDF trailer ends in %%EOF, optionally followed by PDF whitespace. */
    UINT n = size < sizeof(buf) ? (UINT)size : (UINT)sizeof(buf);
    if(f_lseek(file, size - n) != FR_OK || f_read(file, buf, n, &got) != FR_OK || got != n) return false;
    while(n && (buf[n-1] == 0 || buf[n-1] == 9 || buf[n-1] == 10 || buf[n-1] == 12 ||
                buf[n-1] == 13 || buf[n-1] == 32)) --n;
    return n >= 5 && !memcmp(buf+n-5,"%%EOF",5);
}

static bool write_data(void *ctx, const void *data, size_t size) {
    FIL *file = ctx;
    UINT n = (UINT)size, actual = 0;
    return n == size && f_write(file,data,n,&actual) == FR_OK && actual == n;
}
enum cache_status { CACHE_FOUND, CACHE_MISSING, CACHE_INVALID_PREVIEW, CACHE_INVALID_GUIDE, CACHE_ERROR };
struct hit_info { bool shared;uint32_t bytes; };
static enum cache_status check_cache(const char *path,enum kui_media_kind kind,bool pdf,
        unsigned *version,struct hit_info *hit) {
    if(hit) *hit=(struct hit_info){0};
    FIL file;
    /* Directory sectors are useful across thousands of path lookups.
     * The container checks below always read the actual file. */
    kui_games_storage_lookup_begin();
    FRESULT r = hit ? open_media_read(&file,path,&hit->shared,NULL) : f_open(&file,path,FA_READ);
    kui_games_storage_lookup_end();
    if(r == FR_NO_FILE || r == FR_NO_PATH) return CACHE_MISSING;
    if(r != FR_OK) return CACHE_ERROR;
    if(hit) hit->bytes=(uint32_t)f_size(&file);
    enum cache_status result = CACHE_ERROR;
    struct kui_media_index index;
    if(kind == KUI_MEDIA_PREVIEW) {
        enum kui_preview_index_result status = kui_preview_index(&file,&index);
        if(status == KUI_PREVIEW_INDEX_OK) {
            if(version) *version = index.version;
            result = CACHE_FOUND;
        } else if(status == KUI_PREVIEW_INDEX_INVALID) result = CACHE_INVALID_PREVIEW;
    } else if(pdf ? valid_pdf(&file) : kui_media_container_index(&file,true,&index)) result = CACHE_FOUND;
    else if(!f_error(&file) && !strncmp(path,GUIDE_DIR,sizeof(GUIDE_DIR)-1)) result = CACHE_INVALID_GUIDE;
    return f_close(&file) == FR_OK ? result : CACHE_ERROR;
}
/* Member adoption, fresh download checks and bundled guides are physical. */
static enum cache_status cached(const char *path,enum kui_media_kind kind,bool pdf,unsigned *version) {
    return check_cache(path,kind,pdf,version,NULL);
}


/* The guide pack is separate from the manual cache. A later catalogue
 * addition, owner manual or imported book always wins. Opening a guide
 * never mounts a network session and does not require a previous scan. */
static enum cache_status quick_guide(const struct kui_games_disc_identity *id,
        char out[KUI_GAMES_FILE_CAP]) {
    static const uint32_t guides[] = {
#include "quick_guides.inc"
    };
    uint32_t key=kui_media_release_key(kui_internet_cover_name(id));
    for(unsigned i=0;i<sizeof(guides)/sizeof(*guides);i++) if(guides[i]==key) {
        snprintf(out,KUI_GAMES_FILE_CAP,GUIDE_DIR "%08lx.kdm",(unsigned long)key);
        return cached(out,KUI_MEDIA_MANUAL,false,NULL);
    }
    return CACHE_MISSING;
}

bool kui_media_guide_fallback(const struct kui_games_entry *entry,const char *manual,
        char out[KUI_GAMES_FILE_CAP],kui_log_fn log,kui_cancel_fn cancel) {
    if(!entry || !manual || !out || entry->media_disc1_key[0] || stopped(cancel) ||
       kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK) return false;
    char resolved[KUI_GAMES_FILE_CAP];
    FRESULT r=kui_media_resolve(manual,resolved);
    if(r!=FR_NO_FILE && r!=FR_NO_PATH) return false;
    struct kui_games_disc_identity id;
    return kui_games_media_identity(entry->path,&id,log,cancel)==KUI_GAMES_IDENTITY_FOUND &&
        !stopped(cancel) && quick_guide(&id,out)==CACHE_FOUND;
}

/* Explicit scans can adopt a valid pre-existing Disc 2/3 cache with a metadata
 * rename on the same card. Viewers can still use its original path until then. */
static enum cache_status cached_for_set(const struct kui_games_entry *entry, const char *path,
        enum kui_media_kind kind, bool pdf, unsigned *version,struct hit_info *hit) {
    enum cache_status result = check_cache(path,kind,pdf,version,hit);
    if(result != CACHE_MISSING || !entry->media_disc1_key[0]) return result;
    const char *suffix = strrchr(path,'.');
    if(!suffix) return CACHE_ERROR;
    char member[KUI_GAMES_FILE_CAP], local[KUI_GAMES_FILE_CAP];
    enum cache_status fallback = CACHE_MISSING;
    for(unsigned i=0;kui_games_library_media_member(entry,i,member);++i) {
        if(!kui_games_media_path(member,MEDIA_DIR,suffix+1,local,sizeof(local))) return CACHE_ERROR;
        if(!strcmp(local,path)) continue;
        result = cached(local,kind,pdf,version);
        /* Do not let an old or malformed member hide a current clip on
         * another disc. Leave it in place until a replacement is durable. */
        if(result == CACHE_INVALID_PREVIEW) {
            if(fallback == CACHE_MISSING) fallback = result;
            continue;
        }
        if(result == CACHE_FOUND && kind == KUI_MEDIA_PREVIEW && version && *version == 1) {
            fallback = CACHE_FOUND;
            continue;
        }
        if(result == CACHE_FOUND && f_rename(local,path) != FR_OK) return CACHE_ERROR;
        if(result != CACHE_MISSING) return result;
    }
    return fallback;
}

static bool complete_preview(const char *path,const uint32_t *expected,kui_cancel_fn cancel) {
    FIL file;
    if(stopped(cancel) || f_open(&file,path,FA_READ)!=FR_OK) return false;
    struct kui_media_index index;
    uint8_t header[KUI_PREVIEW_HEADER_BYTES];
    UINT got=0;
    bool ok=kui_media_container_index(&file,false,&index) && index.version==2 &&
        f_lseek(&file,0)==FR_OK && f_read(&file,header,sizeof(header),&got)==FR_OK && got==sizeof(header);
    /* The validated header gives the exact frame and soundtrack lengths.
     * Read every byte through FatFs before retiring the only older copy. */
    uint8_t block[4096];
    uint32_t crc=0;
    while(ok && f_tell(&file)<f_size(&file)) {
        FSIZE_t left=f_size(&file)-f_tell(&file);
        UINT n=left<sizeof(block)?(UINT)left:(UINT)sizeof(block);
        ok=!stopped(cancel) && f_read(&file,block,n,&got)==FR_OK && got==n;
        if(ok && expected) crc=kui_crc32_capture(crc,block,n);
    }
    if(ok && expected) ok=kui_crc32_capture(crc,header,sizeof(header))==*expected;
    return f_close(&file)==FR_OK && ok && !stopped(cancel);
}

static bool retire_preview(const char *legacy,const char *active,bool *checked,unsigned *removed,kui_cancel_fn cancel) {
    if(!strcmp(legacy,active)) return true;
    FIL file;
    FRESULT r=f_open(&file,legacy,FA_READ);
    if(r==FR_NO_FILE || r==FR_NO_PATH) return true;
    if(r!=FR_OK) return false;
    struct kui_media_index index;
    bool old=kui_media_container_index(&file,false,&index) && index.version==1;
    bool readable=!f_error(&file);
    if(f_close(&file)!=FR_OK || !readable) return false;
    if(!old) return true; /* Keep other formats and independently authored current clips. */
    if(!*checked) *checked=complete_preview(active,NULL,cancel);
    if(!*checked || stopped(cancel)) return false;
    /* Both paths are independent files. The published KPV2 never moves;
     * a stopped or failed unlink can be retried offline on the next scan. */
    if(f_unlink(legacy)!=FR_OK) return false;
    ++*removed;
    return true;
}

static enum kui_media_result finish_preview(struct kui_media_game *game,const char *active,
        enum kui_media_result result,bool checked,kui_cancel_fn cancel) {
    const struct kui_games_entry *entry=game->entry;
    char primary[KUI_GAMES_FILE_CAP],member[KUI_GAMES_FILE_CAP],local[KUI_GAMES_FILE_CAP];
    if(!kui_media_file_path(entry,KUI_MEDIA_PREVIEW,primary)) return KUI_MEDIA_ERROR;
    bool ok=retire_preview(primary,active,&checked,&game->previews_removed,cancel);
    for(unsigned i=0;ok && entry->media_disc1_key[0] && kui_games_library_media_member(entry,i,member);++i) {
        if(!kui_games_media_path(member,MEDIA_DIR,"kpv",local,sizeof(local))) return KUI_MEDIA_ERROR;
        if(strcmp(local,primary)) ok=retire_preview(local,active,&checked,&game->previews_removed,cancel);
    }
    if(!ok) {
        game->preview_cleanup_pending=true;
        if(stopped(cancel)) return KUI_MEDIA_STOPPED;
        if(!checked) return KUI_MEDIA_ERROR;
    }
    return result;
}

struct transfer {
    struct kui_internet *session;
    struct kui_http_page_link *link;
    const struct kui_games_disc_identity *id;
    enum kui_media_reason reason;
    bool provider_responded;
    unsigned failed_page,page_retries;
    struct kui_http_page_stats stats;
    kui_media_attempt_fn attempt;
    uint32_t manual_crc;
    char checkpoint[40];
    unsigned resumed;
    bool keep_prefix;
    bool idle_timeout;
    kui_media_progress_fn progress;
    void *ctx;
    kui_cancel_fn cancel;
    kui_log_fn log;
    char url[768];
};
static enum kui_media_result media_result(struct transfer *t,enum kui_http_result r) {
    t->reason=KUI_MEDIA_REASON_NONE;
    t->idle_timeout=r==KUI_HTTP_IDLE_TIMEOUT;
    /* Keep the first reply across alternate URLs and multi-page manuals. */
    if(r==KUI_HTTP_OK || r==KUI_HTTP_MISSING || r==KUI_HTTP_TOO_LARGE || r==KUI_HTTP_LIMITED)
        t->provider_responded=true;
    switch(r) {
    case KUI_HTTP_OK:        return KUI_MEDIA_INSTALLED;
    case KUI_HTTP_LIMITED:   return KUI_MEDIA_LIMITED;
    case KUI_HTTP_TOO_LARGE: t->reason=KUI_MEDIA_REASON_TOO_LARGE; return KUI_MEDIA_MISSING;
    case KUI_HTTP_MISSING:   t->reason=KUI_MEDIA_REASON_PROVIDER_MISSING; return KUI_MEDIA_MISSING;
    /* A host returning 5xx is unavailable too. Preserve the actual HTTP
     * status in the report and count consecutive outages against the existing
     * batch limit, including when both artwork sites fail. */
    case KUI_HTTP_IDLE_TIMEOUT:
    case KUI_HTTP_SERVER_ERROR:
    case KUI_HTTP_CONNECT_FAILED: return KUI_MEDIA_CONNECT_FAILED;
    case KUI_HTTP_ERROR:     return KUI_MEDIA_TRANSFER_FAILED;
    case KUI_HTTP_STOPPED:   return KUI_MEDIA_STOPPED;
    default:                 return KUI_MEDIA_ERROR;
    }
}
static void received(void *ctx,uint32_t bytes,uint32_t total) {
    struct transfer *t = ctx;
    if(t->progress) t->progress(t->ctx,KUI_MEDIA_RECEIVE,bytes,total);
}
static enum kui_media_result get(struct transfer *t,uint32_t max,FIL *file) {
    return media_result(t,kui_internet_get(t->session,t->url,max,write_data,file,received,t));
}
static enum kui_media_result unavailable(struct transfer *t,enum kui_media_reason reason) {
    t->reason=reason;
    return KUI_MEDIA_MISSING;
}
struct small_image {
    FIL *file;
    uint32_t bytes, crc;
};
static bool write_small_image(void *ctx,const void *data,size_t size) {
    struct small_image *image = ctx;
    if(size > SMALL_COVER_MAX-image->bytes || !write_data(image->file,data,size)) return false;
    image->bytes += (uint32_t)size;
    image->crc = kui_crc32_capture(image->crc,data,size);
    return true;
}
static enum kui_media_result get_cover(struct transfer *t,FIL *file,bool small,
        const struct kui_http_validators *known,struct kui_http_validators *response) {
    struct small_image image={.file=file};
    enum kui_http_result r=kui_internet_get_conditional(t->session,t->url,
        small?SMALL_COVER_MAX:KUI_INTERNET_COVER_MAX_BYTES,small?write_small_image:write_data,
        small?(void *)&image:(void *)file,received,t,known,response);
    if(r==KUI_HTTP_NOT_MODIFIED) {
        if(!known) return KUI_MEDIA_ERROR;
        t->provider_responded=true;
        return KUI_MEDIA_EXISTING;
    }
    enum kui_media_result result=media_result(t,r);
    if(r==KUI_HTTP_OK && small && !kui_internet_cover_small_matches(t->id,image.bytes,image.crc))
        return unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
    return result;
}
static void le32(uint8_t *dst, uint32_t value) {
    for(unsigned i = 0; i < 4; ++i) dst[i] = (uint8_t)(value >> (8*i));
}
/* Leave the SD bus idle while an ordinary page arrives. One scratch
 * allocation per book, independent of the number of pages. If RAM is tight
 * or a page exceeds the buffer, retain bounded streaming to fetch.tmp. */
#define PAGE_BUFFER_BYTES (96u * 1024u)
struct page_sink {
    FIL *file;
    uint8_t *buffer;
    size_t held, bytes;
    uint8_t first[2], last[2];
    uint32_t crc;
    kui_cancel_fn cancel;
};
static bool flush_page(struct page_sink *sink) {
    size_t pos=0;
    while(pos<sink->held) {
        size_t n=sink->held-pos;
        if(n>16384u) n=16384u;
        if(stopped(sink->cancel) || !write_data(sink->file,sink->buffer+pos,n)) return false;
        pos+=n;
    }
    sink->held=0;
    return true;
}
static bool receive_page(void *ctx,const void *data,size_t size) {
    struct page_sink *sink=ctx;
    if(stopped(sink->cancel)) return false;
    if(!size) return true;
    /* The first and last JPEG markers can straddle HTTP chunks or SD
     * flushes. Retain just those bytes for the page server check. */
    const uint8_t *p=data;
    for(size_t i=0;i<size && sink->bytes+i<2;++i) sink->first[sink->bytes+i]=p[i];
    sink->last[0]=size>1?p[size-2]:sink->last[1];
    sink->last[1]=p[size-1];
    sink->bytes+=size;
    sink->crc=kui_crc32_capture(sink->crc,data,size);
    if(!sink->buffer) return write_data(sink->file,data,size);
    if(size>PAGE_BUFFER_BYTES-sink->held && !flush_page(sink)) return false;
    if(size>PAGE_BUFFER_BYTES) return write_data(sink->file,data,size);
    memcpy(sink->buffer+sink->held,data,size);
    sink->held+=size;
    return true;
}
static void page_status(void *ctx,enum kui_http_page_phase phase,unsigned seconds) {
    struct transfer *t=ctx;
    enum kui_media_phase event=phase==KUI_HTTP_PAGE_CONNECT?KUI_MEDIA_PAGE_CONNECT:
                               phase==KUI_HTTP_PAGE_WAIT?KUI_MEDIA_PAGE_WAIT:KUI_MEDIA_PAGE_RECEIVE;
    if(t->progress) t->progress(t->ctx,event,seconds,0);
}
static enum kui_media_result get_page(struct transfer *t,FIL *file,uint32_t limit,uint8_t *buffer,
                                      bool direct,bool retryable) {
    struct page_sink sink={.file=file,.buffer=buffer,.crc=t->manual_crc,.cancel=t->cancel};
    memset(&t->stats,0,sizeof(t->stats));
    struct kui_http_page page={.direct=direct,.retryable=retryable,.status=page_status,.link=&t->link,
        .stats=&t->stats,
        .final_url=t->url,.capacity=sizeof(t->url)};
    enum kui_http_result response=kui_internet_get_manual_page(t->session,t->url,
        limit,receive_page,&sink,received,t,&page);
    if(t->attempt && t->stats.host[0]) {
        t->stats.retries+=t->page_retries;
        t->attempt(t->ctx,t->id->product,t->failed_page,&t->stats,response);
    }
    enum kui_media_result result=media_result(t,response);
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(result==KUI_MEDIA_CONNECT_FAILED && !t->idle_timeout && sink.held) return KUI_MEDIA_ERROR;
    if(result!=KUI_MEDIA_INSTALLED) return result;
    /* A redirected mirror must still name the exact book and page. */
    if(direct && t->page_retries &&
       !kui_manual_route_match(t->url,kui_internet_manual_item(t->id),t->failed_page-1))
        return unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
    /* Keep a verified route across buffer flushes. Preserve the low-memory
     * fallback and the full KDM validation of every page before install. */
    if(!buffer) t->url[0]=0;
    else if(sink.bytes<16 || sink.first[0]!=0xff || sink.first[1]!=0xd8 ||
            sink.last[0]!=0xff || sink.last[1]!=0xd9) {
        t->url[0]=0;
        if(direct) return unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
    }
    if(!flush_page(&sink)) return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR;
    t->manual_crc=sink.crc;
    return KUI_MEDIA_INSTALLED;
}
/* Retain a prefix only at a recoverable stop. KPR1 uses the full KDM
 * table so offsets do not move, stores the completed count at 6, and
 * appends the exact catalogue item (zero padded) and CRC of payload,
 * header and item. The filename is a lookup hint, never proof of identity.
 * No extra writes while a normal book downloads. */
#define PREFIX_LIMIT (4u * 1024u * 1024u)
#define PREFIX_ITEM 64u
#define PREFIX_TRAILER (PREFIX_ITEM + 4u)
static uint32_t prefix_u32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static bool read_prefix_bytes(FIL *f,void *dst,UINT n) {
    UINT got;
    return f_read(f,dst,n,&got)==FR_OK && got==n;
}
static enum kui_media_result restore_prefix(struct transfer *t,FIL *in,FIL *out,
        const char *item,unsigned count,uint8_t *table,uint8_t *buffer) {
    unsigned head=8+4*(count+1);
    if(f_size(in)>PREFIX_LIMIT || f_size(in)<=head+PREFIX_TRAILER) return KUI_MEDIA_MISSING;
    uint32_t end=(uint32_t)f_size(in)-PREFIX_TRAILER;
    uint8_t trailer[PREFIX_TRAILER],expected[PREFIX_ITEM]={0};
    memcpy(expected,item,strlen(item));
    if(!read_prefix_bytes(in,table,head) || f_lseek(in,end)!=FR_OK ||
       !read_prefix_bytes(in,trailer,sizeof(trailer))) return KUI_MEDIA_ERROR;
    unsigned pages=table[6];
    if(memcmp(table,"KPR1",4) || (table[4]+256u*table[5])!=count || !pages ||
       pages>=count || table[7] || memcmp(expected,trailer,PREFIX_ITEM) ||
       prefix_u32(table+8)!=head || prefix_u32(table+8+pages*4)!=end)
        return KUI_MEDIA_MISSING;
    uint32_t pos=head;
    for(unsigned i=0;i<pages;i++) {
        uint32_t next=prefix_u32(table+12+i*4);
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        if(next<=pos || next>end || next-pos>KUI_MANUAL_PAGE_BYTES_MAX ||
           !kui_manual_check_page(in,pos,next,t->cancel))
            return f_error(in)?KUI_MEDIA_ERROR:stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_MISSING;
        pos=next;
    }
    if(f_lseek(in,head)!=FR_OK) return KUI_MEDIA_ERROR;
    uint32_t crc=0;
    for(pos=head;pos<end;) {
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        UINT n=end-pos>16384u?16384u:end-pos;
        if(!read_prefix_bytes(in,buffer,n) || !write_data(out,buffer,n)) return KUI_MEDIA_ERROR;
        crc=kui_crc32_capture(crc,buffer,n);
        pos+=n;
    }
    if(kui_crc32_capture(kui_crc32_capture(crc,table,head),trailer,PREFIX_ITEM)!=
       prefix_u32(trailer+PREFIX_ITEM)) {
        if(f_lseek(out,head)!=FR_OK || f_truncate(out)!=FR_OK || f_size(out)!=head)
            return KUI_MEDIA_ERROR;
        return KUI_MEDIA_MISSING;
    }
    t->resumed=pages;
    t->manual_crc=crc;
    return KUI_MEDIA_EXISTING;
}
static enum kui_media_result resume_book(struct transfer *t,FIL *file,const char *item,
        unsigned count,uint8_t *table,uint8_t *buffer) {
    if(!item || !*item || strlen(item)>=PREFIX_ITEM || !buffer || count<2) return KUI_MEDIA_MISSING;
    snprintf(t->checkpoint,sizeof(t->checkpoint),MEDIA_DIR "/p%08lx.kpr",
        (unsigned long)kui_crc32_capture(0,item,strlen(item)));
    FIL in;
    FRESULT r=f_open(&in,t->checkpoint,FA_READ);
    if(r==FR_NO_FILE || r==FR_NO_PATH) return KUI_MEDIA_MISSING;
    if(r!=FR_OK) return KUI_MEDIA_ERROR;
    enum kui_media_result result=restore_prefix(t,&in,file,item,count,table,buffer);
    if(f_close(&in)!=FR_OK) return KUI_MEDIA_ERROR;
    if(result==KUI_MEDIA_MISSING) {
        /* An unknown or damaged file is never replaced or used as a
         * prefix. All real offsets are regenerated by the page loop. */
        t->checkpoint[0]=0;
        memset(table,0,8+4*(count+1));
    }
    return result;
}
static enum kui_media_result save_prefix(struct transfer *t,FIL *file,const char *item,
        unsigned count,unsigned pages,uint8_t *table,uint32_t end,enum kui_media_result result) {
    /* A known page can also be temporarily missing at the public URL.
     * Only keep the completed pages before it. Do not cache bad assets. */
    bool missing=result==KUI_MEDIA_MISSING && t->reason==KUI_MEDIA_REASON_PROVIDER_MISSING;
    if(!t->checkpoint[0] || pages<=t->resumed || pages>=count ||
       end>PREFIX_LIMIT-PREFIX_TRAILER || (!missing && result!=KUI_MEDIA_CONNECT_FAILED &&
       result!=KUI_MEDIA_STOPPED && result!=KUI_MEDIA_LIMITED)) return result;
    if(f_error(file) || f_size(file)<end || f_lseek(file,end)!=FR_OK ||
       (f_size(file)>end && f_truncate(file)!=FR_OK) || f_size(file)!=end) return KUI_MEDIA_ERROR;
    unsigned head=8+4*(count+1);
    memcpy(table,"KPR1",4);
    table[6]=(uint8_t)pages;
    le32(table+8+4*pages,end);
    uint8_t trailer[PREFIX_TRAILER]={0};
    memcpy(trailer,item,strlen(item));
    uint32_t crc=kui_crc32_capture(t->manual_crc,table,head);
    le32(trailer+PREFIX_ITEM,kui_crc32_capture(crc,trailer,PREFIX_ITEM));
    if(!write_data(file,trailer,sizeof(trailer)) || f_lseek(file,0)!=FR_OK ||
       !write_data(file,table,head) || f_sync(file)!=FR_OK) return KUI_MEDIA_ERROR;
    t->keep_prefix=true;
    return result;
}
struct page_servers {
    char json[192];
    size_t bytes;
    bool checked;
};
static bool receive_servers(void *ctx,const void *data,size_t size) {
    struct page_servers *servers=ctx;
    if(size>sizeof(servers->json)-servers->bytes) return false;
    memcpy(servers->json+servers->bytes,data,size);
    servers->bytes+=size;
    return true;
}

/* Ask for the exact book's available nodes only after a page stalls.
 * Keep the answer for this book. No extra request on an ordinary scan. */
static enum kui_http_result page_servers(struct transfer *t,struct page_servers *servers,const char *item) {
    if(servers->checked) return KUI_HTTP_OK;
    servers->checked=true;
    char name[128],final[sizeof(name)];
    int len=snprintf(name,sizeof(name),"https://archive.org/metadata/%s/workable_servers",item);
    if(len<0 || (size_t)len>=sizeof(name)) return KUI_HTTP_OK;
    struct kui_http_page info={.direct=true,.retryable=true,.status=page_status,
        .final_url=final,.capacity=sizeof(final)};
    enum kui_http_result r=kui_internet_get_manual_page(t->session,name,sizeof(servers->json),
        receive_servers,servers,NULL,t,&info);
    if(r!=KUI_HTTP_OK || strcmp(name,final)) servers->bytes=0;
    return r;
}

static enum kui_media_result receive_book(struct transfer *t,FIL *file,unsigned count,uint8_t *buffer) {
    if(!count || count > KUI_MANUAL_PAGES_MAX) return unavailable(t,KUI_MEDIA_REASON_TOO_LARGE);
    /* Save a contiguous JPEG per page and a small seek table, exactly the format
     * used by the local manual viewer. No page bitmap is needed during a scan. */
    uint8_t header[8 + 4 * (KUI_MANUAL_PAGES_MAX + 1)] = {'K','D','M','1'};
    header[4] = (uint8_t)count;
    header[5] = (uint8_t)(count >> 8);
    size_t header_bytes = 8 + 4 * (count + 1);
    if(!write_data(file,header,header_bytes)) return KUI_MEDIA_ERROR;
    unsigned retries=0;
    struct page_servers servers={0};
    char prefix[320]={0};
    const char *item=kui_internet_manual_item(t->id);
    enum kui_media_result previous=resume_book(t,file,item,count,header,buffer);
    if(previous==KUI_MEDIA_ERROR || previous==KUI_MEDIA_STOPPED) return previous;
    memcpy(header,"KDM1",4);
    le32(header+4,count);
    bool bypass=false;
    for(unsigned i = t->resumed; i < count; ++i) {
        if(stopped(t->cancel))
            return save_prefix(t,file,item,count,i,header,(uint32_t)f_tell(file),KUI_MEDIA_STOPPED);
        t->failed_page=i+1;
        t->page_retries=0;
        bool direct=!bypass && retries<3 && prefix[0] &&
                    kui_manual_route_url(prefix,i,t->url,sizeof(t->url));
        if(!direct && !kui_internet_manual_page_url(t->id,i,t->url,sizeof(t->url)))
            return unavailable(t,KUI_MEDIA_REASON_NOT_LISTED);
        uint32_t begin = (uint32_t)f_tell(file);
        le32(header+8+i*4,begin);
        uint32_t limit = KUI_MANUAL_BYTES_MAX-begin;
        if(limit > KUI_MANUAL_PAGE_BYTES_MAX) limit = KUI_MANUAL_PAGE_BYTES_MAX;
        if(!limit) return unavailable(t,KUI_MEDIA_REASON_TOO_LARGE);
        if(t->log) t->log("Manual: fetching page %u of %u",i+1,count);
        if(t->progress) t->progress(t->ctx,i && i==t->resumed ?
            KUI_MEDIA_MANUAL_RESUME:KUI_MEDIA_MANUAL_PAGE,i+1,count);
        enum kui_media_result result=get_page(t,file,limit,buffer,direct,retries<3);
        /* One sibling attempt on a stall, always reserving room for the
         * public route. The three retries are shared across the book. */
        while(retries<3) {
            bool stale=direct && (result==KUI_MEDIA_CONNECT_FAILED || result==KUI_MEDIA_MISSING);
            if(!stale && !(result==KUI_MEDIA_CONNECT_FAILED && (t->idle_timeout || !retries))) break;
            if(stopped(t->cancel)) return save_prefix(t,file,item,count,i,header,begin,KUI_MEDIA_STOPPED);
            if(f_error(file)) return KUI_MEDIA_ERROR;
            if(f_tell(file)!=begin && ((!t->idle_timeout && !stale) || f_lseek(file,begin)!=FR_OK ||
               f_truncate(file)!=FR_OK || f_size(file)!=begin || f_tell(file)!=begin))
                return KUI_MEDIA_ERROR;
            if(t->progress) t->progress(t->ctx,KUI_MEDIA_MANUAL_RETRY,i+1,count);
            bool alternate=false;
            if(t->idle_timeout && !t->page_retries && retries<2 &&
               kui_manual_route_learn(prefix,sizeof(prefix),item,i,t->url)) {
                enum kui_http_result info=page_servers(t,&servers,item);
                if(info==KUI_HTTP_STOPPED || stopped(t->cancel))
                    return save_prefix(t,file,item,count,i,header,begin,KUI_MEDIA_STOPPED);
                if(info==KUI_HTTP_LIMITED)
                    return save_prefix(t,file,item,count,i,header,begin,KUI_MEDIA_LIMITED);
                if(info==KUI_HTTP_ERROR) return KUI_MEDIA_TRANSFER_FAILED;
                alternate=kui_manual_route_alternate(prefix,item,servers.json,servers.bytes) &&
                          kui_manual_route_url(prefix,i,t->url,sizeof(t->url));
            }
            if(!alternate) {
                if(stale) bypass=true;
                if(!kui_internet_manual_page_url(t->id,i,t->url,sizeof(t->url)))
                    return unavailable(t,KUI_MEDIA_REASON_NOT_LISTED);
            }
            ++retries;
            ++t->page_retries;
            if(t->log) t->log("Manual: retrying page %u of %u via %s",i+1,count,
                              alternate?"alternate server":"original URL");
            direct=alternate;
            result=get_page(t,file,limit,buffer,direct,direct);
            if(!alternate) break;
        }
        if(result==KUI_MEDIA_CONNECT_FAILED && ((!t->idle_timeout && f_tell(file)!=begin) || f_error(file)))
            return KUI_MEDIA_ERROR;
        if(result != KUI_MEDIA_INSTALLED)
            return save_prefix(t,file,item,count,i,header,begin,result);
        if(f_tell(file) <= begin || f_tell(file)-begin > limit) return KUI_MEDIA_ERROR;
        if(!bypass && item && i+1<count) {
            bool learned=kui_manual_route_learn(prefix,sizeof(prefix),item,i,t->url);
            if(learned && !direct && t->log) t->log("Manual: using verified page server for this book");
        }
    }
    t->failed_page=0;
    le32(header+8+count*4,(uint32_t)f_tell(file));
    if(f_lseek(file,0) != FR_OK || !write_data(file,header,header_bytes)) return KUI_MEDIA_ERROR;
    /* The offset table is finalized last. Use the same order on copy. */
    t->manual_crc=kui_crc32_capture(t->manual_crc,header,header_bytes);
    if(kui_manual_check_pages(file,t->cancel)) return KUI_MEDIA_INSTALLED;
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(f_error(file)) return KUI_MEDIA_ERROR;
    return unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
}

static enum kui_media_result fetch_pages(struct transfer *t,FIL *file,unsigned count) {
    uint8_t *buffer=malloc(PAGE_BUFFER_BYTES);
    enum kui_media_result result=receive_book(t,file,count,buffer);
    if(!kui_internet_page_close(&t->link) && result!=KUI_MEDIA_ERROR) result=KUI_MEDIA_TRANSFER_FAILED;
    free(buffer);
    return result;
}

/* Each spread in this specific PDF is a single upright baseline JPEG.
 * Stream those bytes directly into the staged KDM. The entire response,
 * including skipped PDF structure, must match before we publish anything. */
static const struct { uint32_t start, size; } monaco_pages[] = {
    {5272,207107},    {212591,168336},  {381139,204843},  {586194,222399},
    {808805,240184},  {1049201,215795}, {1265208,248972}, {1514392,256744},
    {1771348,273597}, {2045157,219048}, {2264417,206708}, {2471337,193128},
    {2664677,283086}, {2947975,218084}
};
enum { MONACO_PAGES=sizeof(monaco_pages)/sizeof(monaco_pages[0]), MONACO_BYTES=3169673 };
struct monaco_sink {
    struct page_sink output;
    struct kui_sha256 hash;
    unsigned page;
    uint32_t offset;
};
static bool receive_monaco(void *ctx,const void *data,size_t size) {
    struct monaco_sink *sink=ctx;
    if(size>MONACO_BYTES-sink->offset || stopped(sink->output.cancel)) return false;
    kui_sha256_update(&sink->hash,data,size);
    uint32_t end=sink->offset+(uint32_t)size;
    while(sink->page<MONACO_PAGES) {
        uint32_t start=monaco_pages[sink->page].start;
        uint32_t stop=start+monaco_pages[sink->page].size;
        if(start>=end) break;
        uint32_t first=start>sink->offset?start:sink->offset;
        uint32_t last=stop<end?stop:end;
        if(!receive_page(&sink->output,(const uint8_t *)data+(first-sink->offset),last-first))
            return false;
        if(stop>end) break;
        ++sink->page;
    }
    sink->offset=end;
    return true;
}
static enum kui_media_result fetch_monaco(struct transfer *t,FIL *file) {
    static const uint8_t expected[32]={
        0xb4,0xff,0x90,0xcc,0xac,0xad,0xa3,0x2f,0xb0,0xf1,0x7b,0xee,0xc5,0xd5,0xf9,0x41,
        0xe3,0xfb,0x60,0xa7,0x30,0x04,0x61,0x38,0xb8,0x90,0x3d,0x25,0x87,0x58,0x36,0x8b
    };
    uint8_t header[8+4*(MONACO_PAGES+1)]={'K','D','M','1',MONACO_PAGES};
    uint32_t bytes=sizeof(header);
    for(unsigned i=0;i<MONACO_PAGES;i++) {
        le32(header+8+4*i,bytes);
        bytes+=monaco_pages[i].size;
    }
    le32(header+8+4*MONACO_PAGES,bytes);
    if(!write_data(file,header,sizeof(header))) return KUI_MEDIA_ERROR;
    struct monaco_sink sink={.output={.file=file,.cancel=t->cancel,.buffer=malloc(PAGE_BUFFER_BYTES)}};
    kui_sha256_init(&sink.hash);
    if(t->progress) t->progress(t->ctx,KUI_MEDIA_MANUAL_PDF,0,0);
    enum kui_media_result result=media_result(t,kui_internet_get(t->session,t->url,MONACO_BYTES,
        receive_monaco,&sink,received,t));
    if(result==KUI_MEDIA_INSTALLED) {
        uint8_t digest[32];
        kui_sha256_digest(&sink.hash,digest);
        if(sink.offset!=MONACO_BYTES || sink.page!=MONACO_PAGES || memcmp(digest,expected,sizeof(digest)))
            result=unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
        else if(!flush_page(&sink.output) || !kui_manual_check_pages(file,t->cancel))
            result=KUI_MEDIA_ERROR;
    }
    free(sink.output.buffer);
    return stopped(t->cancel)?KUI_MEDIA_STOPPED:result;
}

/* An earlier release may use this exact BookReader item. Compare the
 * complete staged copy against the received book before giving it a new
 * name. Missing or changed sources fall through to the normal download.
 * I/O failures and cancellations never turn into network retries. */
#define COPY_BYTES 16384u
static enum kui_media_result copy_book(struct transfer *t,const struct kui_manual_batch *book,
                                       FIL *out,uint8_t *buffer) {
    FIL in;
    FRESULT r=f_open(&in,book->path,FA_READ);
    if(r==FR_NO_FILE || r==FR_NO_PATH) return KUI_MEDIA_MISSING;
    if(r!=FR_OK) return KUI_MEDIA_ERROR;
    bool matches=f_size(&in)==book->bytes;
    bool ok=true;
    if(matches && t->progress) t->progress(t->ctx,KUI_MEDIA_MANUAL_COPY,0,0);
    for(uint32_t pos=0;matches && pos<book->bytes && !stopped(t->cancel);) {
        UINT n=book->bytes-pos,got=0;
        if(n>COPY_BYTES) n=COPY_BYTES;
        if(f_read(&in,buffer,n,&got)!=FR_OK || got!=n || !write_data(out,buffer,n)) {ok=false;break;}
        pos+=n;
        if(t->progress) t->progress(t->ctx,KUI_MEDIA_RECEIVE,pos,book->bytes);
    }
    if(f_close(&in)!=FR_OK || !ok) return KUI_MEDIA_ERROR;
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(!matches) return KUI_MEDIA_MISSING;
    UINT header=8u+4u*(book->pages+1u),got=0;
    if(f_sync(out)!=FR_OK || f_size(out)!=book->bytes || f_lseek(out,header)!=FR_OK)
        return KUI_MEDIA_ERROR;
    uint32_t crc=0;
    for(uint32_t pos=header;pos<book->bytes;) {
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        UINT n=book->bytes-pos;
        if(n>COPY_BYTES) n=COPY_BYTES;
        if(f_read(out,buffer,n,&got)!=FR_OK || got!=n) return KUI_MEDIA_ERROR;
        crc=kui_crc32_capture(crc,buffer,n);
        pos+=n;
    }
    if(f_lseek(out,0)!=FR_OK || f_read(out,buffer,header,&got)!=FR_OK || got!=header)
        return KUI_MEDIA_ERROR;
    if(kui_crc32_capture(crc,buffer,header)!=book->crc) return KUI_MEDIA_MISSING;
    if(!kui_manual_check_pages(out,t->cancel)) return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR;
    return KUI_MEDIA_INSTALLED;
}

#if KUI_AVC_PREVIEWS
#include "../preview_avc/transfer.inc"
#endif

struct preview_sink {
    FIL *file;
    struct kui_preview_prefix track;
};
static bool write_video(void *ctx,const void *data,size_t size) {
    struct preview_sink *sink = ctx;
    size_t needed = kui_preview_prefix_consume(&sink->track,data,size);
    return needed <= size && write_data(sink->file,data,needed);
}
static bool preview_complete(void *ctx) {
    struct preview_sink *sink = ctx;
    return sink->track.complete;
}
static void ogg_received(void *ctx,uint32_t bytes,uint32_t source_size) {
    /* Content-Length describes the full recording. The Ogg page reader
     * determines the clip boundary as it goes, so show only bytes received. */
    (void)source_size;
    received(ctx,bytes,0);
}
static enum kui_media_result fetch_preview(struct transfer *t, FIL *output, unsigned start, uint32_t *readback_crc) {
    FIL source;
    if(f_open(&source,VIDEO_TEMP,FA_READ|FA_WRITE|FA_CREATE_ALWAYS) != FR_OK) return KUI_MEDIA_ERROR;
    struct preview_sink sink = {.file=&source, .track.start_seconds=start};
    uint32_t limit = start == KUI_PREVIEW_GENERATOR_START ? KUI_PREVIEW_GENERATOR_LIMIT : SOURCE_VIDEO_MAX;
    enum kui_media_result result = media_result(t,kui_internet_get_prefix(t->session,t->url,limit,
        write_video,&sink,ogg_received,t,preview_complete));
    if(result == KUI_MEDIA_INSTALLED) {
        if(t->progress) t->progress(t->ctx,KUI_MEDIA_CONVERTING,0,0);
        switch(kui_internet_preview_convert(&source,output,start,t->cancel,t->log,readback_crc)) {
        case KUI_CONVERSION_OK:
            if(!kui_media_container_check(output,false)) result = KUI_MEDIA_ERROR;
            break;
        case KUI_CONVERSION_UNPLAYABLE: result = unavailable(t,KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW); break;
        case KUI_CONVERSION_STOPPED: result = KUI_MEDIA_STOPPED; break;
        case KUI_CONVERSION_IO_ERROR:
            if(t->log) t->log("Preview: could not read or write the card");
            result = KUI_MEDIA_ERROR;
            break;
        case KUI_CONVERSION_NO_MEMORY:
            if(t->log) t->log("Preview: not enough decoder memory");
            result = unavailable(t,KUI_MEDIA_REASON_PREVIEW_MEMORY);
            break;
        }
    }
    if(f_close(&source) != FR_OK) result = KUI_MEDIA_ERROR;
    if(f_unlink(VIDEO_TEMP) != FR_OK) result = KUI_MEDIA_ERROR;
    return result;
}

/* A grouped selector always keeps its local cover name. Its compact pixels
 * can live under Disc 1 (including an older cached download), or in a second
 * master for an explicitly different catalogue cover within the same set. */
#define COVER_MASTER_CAP (sizeof(KUI_DOWNLOADED_COVERS) + 38u)
static bool cover_master(const struct kui_games_entry *entry,
        const struct kui_games_disc_identity *id, char master[COVER_MASTER_CAP],
        kui_log_fn log, kui_cancel_fn cancel) {
    if(!entry->media_disc1_key[0]) return true;
    char first[KUI_GAMES_FILE_CAP];
    if(!kui_games_library_media_disc1(entry,first) || !strcmp(first,entry->path)) return true;
    const char *name = kui_internet_cover_name(id);
    if(!name) return true;
    struct kui_games_disc_identity other;
    enum kui_games_identity_result result = kui_games_media_identity(first,&other,log,cancel);
    if(result == KUI_GAMES_IDENTITY_ERROR || stopped(cancel)) return false;
    const char *other_name = result == KUI_GAMES_IDENTITY_FOUND ? kui_internet_cover_name(&other) : NULL;
    if(!other_name) return true;
    if(!strcmp(name,other_name))
        return kui_games_media_path(first,KUI_DOWNLOADED_COVERS,"kct",master,COVER_MASTER_CAP);
    struct kui_sha256 hash;
    uint8_t digest[32];
    char key[33];
    static const char domain[] = "K-UI alternate front cover";
    kui_sha256_init(&hash);
    kui_sha256_update(&hash,domain,sizeof(domain));
    kui_sha256_update(&hash,entry->media_disc1_key,32);
    kui_sha256_update(&hash,name,strlen(name));
    kui_sha256_digest(&hash,digest);
    kui_hex(digest,16,key);
    snprintf(master,COVER_MASTER_CAP,KUI_DOWNLOADED_COVERS "/%s.kct",key);
    return true;
}

static enum kui_media_result master_present(char master[COVER_MASTER_CAP], kui_cancel_fn cancel) {
    FIL file;
    char direct[COVER_MASTER_CAP];
    FRESULT r = kui_games_open_compact_target(&file,master,direct,sizeof(direct));
    if(r == FR_NO_FILE || r == FR_NO_PATH) return KUI_MEDIA_MISSING;
    if(r == FR_INVALID_OBJECT) { master[0]=0; return KUI_MEDIA_MISSING; }
    if(r != FR_OK) return KUI_MEDIA_ERROR;
    enum kui_compact_result checked = kui_compact_cover_verify(&file,cancel);
    if(f_close(&file) != FR_OK || checked == KUI_COMPACT_ERROR) return KUI_MEDIA_ERROR;
    if(checked == KUI_COMPACT_INVALID) {
        /* Keep this sibling usable even when the owner's file needs repair.
         * A later scan of that owner can rebuild it in place. */
        master[0] = 0;
        return KUI_MEDIA_MISSING;
    }
    strcpy(master,direct);
    return KUI_MEDIA_EXISTING;
}

/* First compare the header containing the CRCs of all three sizes. Only a
 * candidate with the same header warrants reading its full pixel payload. */
static bool compact_equal(FIL *staged,FIL *other,kui_cancel_fn cancel,bool *equal) {
    *equal=false;
    if(f_size(other)!=KUI_COMPACT_COVER_BYTES) return true;
    if(f_lseek(staged,0)!=FR_OK) return false;
    uint8_t left[512],right[512];
    unsigned count=KUI_COMPACT_COVER_HEADER;
    for(unsigned offset=0;offset<KUI_COMPACT_COVER_BYTES;offset+=count) {
        unsigned remaining=KUI_COMPACT_COVER_BYTES-offset;
        count=offset==0?KUI_COMPACT_COVER_HEADER:remaining<sizeof(left)?remaining:(unsigned)sizeof(left);
        UINT a,b;
        if(stopped(cancel) || f_read(staged,left,count,&a)!=FR_OK || a!=count ||
           f_read(other,right,count,&b)!=FR_OK || b!=count) return false;
        if(memcmp(left,right,count)) return true;
    }
    *equal=true;
    return true;
}

static bool find_existing_pixels(FIL *staged,const struct kui_games_entry *entry,
        char match[COVER_MASTER_CAP],kui_cancel_fn cancel) {
    if(!entry->media_disc1_key[0]) return true;
    char sibling[KUI_GAMES_FILE_CAP], candidate[COVER_MASTER_CAP], direct[COVER_MASTER_CAP];
    for(unsigned i=0;kui_games_library_media_member(entry,i,sibling);++i) {
        if(stopped(cancel)) return false;
        if(!strcmp(sibling,entry->path)) continue;
        if(!kui_games_media_path(sibling,KUI_DOWNLOADED_COVERS,"kct",candidate,sizeof(candidate))) return false;
        FIL file;
        FRESULT r=kui_games_open_compact_target(&file,candidate,direct,sizeof(direct));
        if(r==FR_NO_FILE || r==FR_NO_PATH || r==FR_INVALID_OBJECT) continue;
        if(r!=FR_OK) return false;
        bool equal=false;
        bool ok=compact_equal(staged,&file,cancel,&equal);
        if(f_close(&file)!=FR_OK || !ok) return false;
        if(equal) { strcpy(match,direct); break; }
    }
    return true;
}

static bool publish_cover_link(const char *master, const char *selector, kui_cancel_fn cancel) {
    const char *temp = KUI_DOWNLOADED_COVERS "/cover-ref.tmp";
    char reference[KUI_COMPACT_LINK_BYTES] = {'K','C','L','1'};
    memcpy(reference+4,master+sizeof(KUI_DOWNLOADED_COVERS),32);
    FIL file;
    if(f_open(&file,temp,FA_WRITE|FA_CREATE_ALWAYS) != FR_OK) return false;
    bool ok = write_data(&file,reference,sizeof(reference)) && f_sync(&file) == FR_OK;
    if(f_close(&file) != FR_OK) ok = false;
    if(ok && !stopped(cancel) && kui_games_publish_cover(temp,selector,cancel)) return true;
    (void)f_unlink(temp);
    return false;
}

static bool finish_cover(const struct kui_games_entry *entry, const char *master,
        const char *selector, struct transfer *t) {
    if(master[0] && strcmp(master,selector) && !publish_cover_link(master,selector,t->cancel)) return false;
    bool present = false;
    return kui_games_prepare_media_cover(entry,&present,NULL,t->log,t->cancel) && present;
}

struct cover_update {
    enum kui_games_media_cover_state state;
    char master[COVER_MASTER_CAP], current[COVER_MASTER_CAP], reuse[COVER_MASTER_CAP];
    const char *release;
    struct kui_http_validators response,known;
    bool conditional;
};

/* An installed native file may belong to another selector that previously
 * had identical pixels. Publish a new content-addressed native file on
 * change; the selector's independent overlay can then be replaced safely. */
static bool content_master(FIL *file,char out[COVER_MASTER_CAP],kui_cancel_fn cancel) {
    if(f_lseek(file,0)!=FR_OK || f_size(file)!=KUI_COMPACT_COVER_BYTES) return false;
    struct kui_sha256 hash;
    kui_sha256_init(&hash);
    uint8_t block[1024],digest[32];
    unsigned remaining=KUI_COMPACT_COVER_BYTES;
    while(remaining) {
        UINT count=remaining<sizeof(block)?remaining:sizeof(block),got;
        if(stopped(cancel) || f_read(file,block,count,&got)!=FR_OK || got!=count) return false;
        kui_sha256_update(&hash,block,got);
        remaining-=got;
    }
    char key[33];
    kui_sha256_digest(&hash,digest);
    kui_hex(digest,16,key);
    snprintf(out,COVER_MASTER_CAP,KUI_DOWNLOADED_COVERS "/%s.kct",key);
    return true;
}

static bool compare_native(FIL *staged,const char *path,bool *equal,kui_cancel_fn cancel) {
    FIL stored;
    FRESULT r=kui_games_open_compact_direct(&stored,path);
    *equal=false;
    if(r==FR_NO_FILE || r==FR_NO_PATH) return true;
    if(r!=FR_OK) return false;
    bool ok=compact_equal(staged,&stored,cancel,equal);
    return f_close(&stored)==FR_OK && ok;
}

static bool bind_cover(struct kui_media_game *game,struct transfer *t,struct cover_update *c,
        const char *selector,const char *native) {
    if(!strcmp(c->current,native) && c->state==KUI_GAMES_MEDIA_COVER_MANAGED) return true;
    char overlay[COVER_MASTER_CAP];
    const char *binding=selector;
    if(c->state==KUI_GAMES_MEDIA_COVER_MANAGED) {
        size_t n=strlen(selector);
        if(n>=sizeof(overlay) || n<4 || strcmp(selector+n-4,".kct")) return false;
        memcpy(overlay,selector,n+1);
        overlay[n-1]='u';
        binding=overlay;
    }
    return finish_cover(game->entry,native,binding,t);
}

/* Pinned archive tiles sometimes keep the exact same URL after the compiled
 * expected image changes. Scope cached HTTP evidence to that expectation. */
static const char *cover_source(const struct transfer *t,bool small,char key[800]) {
    uint32_t bytes,crc;
    if(!small || !kui_internet_cover_small_pin(t->id,&bytes,&crc)) return t->url;
    snprintf(key,800,"%s#kui-tile-%08lx-%08lx",t->url,(unsigned long)bytes,(unsigned long)crc);
    return key;
}
static bool load_cover_validator(const struct transfer *t,bool small,struct cover_update *c) {
    char key[800];
    return kui_artwork_validators_load(c->release,small,c->current,cover_source(t,small,key),&c->known);
}

static enum kui_media_result cover_transfer(struct kui_media_game *game,struct transfer *t,
        struct cover_update *c,const char *selector,bool small) {
    FIL staged;
    if(f_open(&staged,MEDIA_TEMP,FA_READ|FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK) return KUI_MEDIA_ERROR;
    memset(&c->response,0,sizeof(c->response));
    enum kui_media_result result=get_cover(t,&staged,small,c->conditional?&c->known:NULL,&c->response);
    if(result==KUI_MEDIA_INSTALLED) {
        if(t->progress) t->progress(t->ctx,KUI_MEDIA_COVER_SCALING,0,0);
        if(f_lseek(&staged,0)!=FR_OK) result=KUI_MEDIA_ERROR;
        else {
            enum kui_compact_result encoded=kui_compact_cover_encode(&staged,&staged,small,t->cancel);
            if(encoded!=KUI_COMPACT_OK) result=encoded==KUI_COMPACT_INVALID?
                unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET):KUI_MEDIA_ERROR;
        }
    }
    char content[COVER_MASTER_CAP]="";
    bool identical=false;
    if(result==KUI_MEDIA_INSTALLED) {
        if(f_sync(&staged)!=FR_OK) result=KUI_MEDIA_ERROR;
        else if(c->current[0] && !compare_native(&staged,c->current,&identical,t->cancel)) result=KUI_MEDIA_ERROR;
        else if(identical) result=KUI_MEDIA_EXISTING;
        else if(!find_existing_pixels(&staged,game->entry,c->reuse,t->cancel)) result=KUI_MEDIA_ERROR;
        else if(c->current[0] && !c->reuse[0]) {
            if(!content_master(&staged,content,t->cancel) ||
               !compare_native(&staged,content,&identical,t->cancel)) result=KUI_MEDIA_ERROR;
            else if(identical) strcpy(c->reuse,content);
        }
    }
    if(f_close(&staged)!=FR_OK) result=KUI_MEDIA_ERROR;
    if(stopped(t->cancel)) result=KUI_MEDIA_STOPPED;
    const char *native=c->current;
    bool promoted=false;
    if(result==KUI_MEDIA_INSTALLED) {
        if(c->reuse[0]) {
            native=c->reuse;
            /* Remember the source-specific file on first publication even
             * when an unrelated source already supplied its exact pixels. */
            if(!c->current[0] && c->master[0] && strcmp(c->master,native) &&
               !publish_cover_link(native,c->master,t->cancel)) result=KUI_MEDIA_ERROR;
        } else {
            native=content[0]?content:c->master[0]?c->master:selector;
            promoted=kui_games_publish_cover(MEDIA_TEMP,native,t->cancel);
            if(!promoted) result=KUI_MEDIA_ERROR;
        }
    }
    if(!promoted && f_unlink(MEDIA_TEMP)!=FR_OK) return KUI_MEDIA_ERROR;
    if(result!=KUI_MEDIA_INSTALLED && result!=KUI_MEDIA_EXISTING) return result;
    if(!native[0] || !bind_cover(game,t,c,selector,native)) return KUI_MEDIA_ERROR;
    char key[800];
    (void)kui_artwork_validators_save(c->release,small,native,cover_source(t,small,key),&c->response);
    if(game->artwork_mode!=KUI_ART_MISSING) kui_artwork_batch_remember(game,c->release,native);
    return result;
}

/* One transient list of path keys from previous download records. Look
 * only for missing assets or existing files with a repeated size.
 * A changed filename, rip number or device prefix is immaterial here.
 * Never identify a game by its filename, title or product code alone. */
struct kui_prior_download {
    uint8_t release[16];
    char key[33];
    bool ambiguous;
};

static bool release_key(const char *title,const char *product,const char *version,
                        const char *region,uint8_t out[16]) {
    if(!*product || !*title || !*version || !*region || strchr(title,'?')) return false;
    struct kui_sha256 hash;
    uint8_t digest[32];
    kui_sha256_init(&hash);
    kui_sha256_update(&hash,product,strlen(product)+1);
    kui_sha256_update(&hash,version,strlen(version)+1);
    kui_sha256_update(&hash,region,strlen(region)+1);
    kui_sha256_update(&hash,title,strlen(title)+1);
    kui_sha256_digest(&hash,digest);
    memcpy(out,digest,16);
    return true;
}

static void remember_key(struct kui_media_history *h,const uint8_t release[16],const char key[33]) {
    for(unsigned i=0;i<h->used;i++) if(!strcmp(key,h->items[i].key)) {
        if(memcmp(h->items[i].release,release,16)) h->items[i].ambiguous=true;
        return;
    }
    if(h->used==h->capacity) {
        unsigned cap=h->capacity?2*h->capacity:32u;
        if(cap>KUI_GAMES_SCAN_MAX) cap=KUI_GAMES_SCAN_MAX;
        if(cap==h->capacity) return;
        struct kui_prior_download *p=realloc(h->items,cap*sizeof(*p));
        if(!p) return; /* Optional hint. Leave normal lookup available. */
        h->items=p;
        h->capacity=cap;
    }
    struct kui_prior_download *p=&h->items[h->used++];
    p->ambiguous=false;
    memcpy(p->release,release,16);
    memcpy(p->key,key,33);
}

static void remember_download(void *ctx,const struct kui_cover_record *r,const char key[33]) {
    uint8_t release[16];
    if(release_key(r->title,r->product,r->version,r->region,release))
        remember_key(ctx,release,key);
}

/* An earlier selector can be gone, so consult the original checked
 * header. Never widen multi-disc sharing or fall back across regions. */
static bool prior_eligible(const struct kui_media_game *game,const struct kui_games_disc_identity *id) {
    return game->history && !game->entry->media_disc1_key[0] && !game->entry->disc &&
        !game->entry->group[0] && id->number==1 && id->total==1 && kui_internet_cover_name(id);
}

static bool load_history(struct kui_media_history *h,struct transfer *t) {
    if(h->loaded) return true;
    if(t->progress) t->progress(t->ctx,KUI_MEDIA_SEARCH_CARD,0,0);
    if(!kui_artwork_visit_downloads(remember_download,h,t->cancel)) return false;
    h->loaded=true;
    return true;
}

/* A target can serve a title that is temporarily off the card. Before a
 * removal check all references, including ones outside this scan. Nothing
 * follows a chain, so retain the direct file if any dependency is uncertain. */
static FRESULT can_retire(const char *owner,bool *safe,kui_cancel_fn cancel) {
    *safe=false;
    DIR dir;
    FRESULT r=f_opendir(&dir,MEDIA_DIR);
    if(r!=FR_OK) return r;
    FILINFO info;
    while((r=f_readdir(&dir,&info))==FR_OK && info.fname[0]) {
        if(stopped(cancel)) break;
        if((info.fattrib&AM_DIR) || strlen(info.fname)!=36 || info.fname[32]!='.') continue;
        const char *ext=info.fname+33;
        if(strcasecmp(ext,"kml") && strcasecmp(ext,"kfl") && strcasecmp(ext,"kpl") && strcasecmp(ext,"kul")) continue;
        char path[ASSET_PATH];
        memcpy(path,MEDIA_PREFIX,MEDIA_BASE);
        memcpy(path+MEDIA_BASE,info.fname,37);
        struct media_ref ref;
        r=read_ref(path,&ref);
        if(r==FR_INVALID_OBJECT) continue; /* No selector can follow this record. */
        if(r!=FR_OK || !memcmp(ref.target,owner+MEDIA_BASE,36)) break;
    }
    if(f_closedir(&dir)!=FR_OK) return FR_DISK_ERR;
    *safe=r==FR_OK && !info.fname[0] && !stopped(cancel);
    return r;
}

/* Publish alongside any old payload. A failed write, Stop or power loss
 * before the final unlink leaves the owner's complete file in priority. */
static FRESULT publish_share(const char *owner,const char *source,const FILINFO *info,
                             bool *created,kui_cancel_fn cancel) {
    char link[ASSET_PATH],resolved[ASSET_PATH];
    *created=false;
    if(!link_path(owner,link) || strncmp(source,MEDIA_PREFIX,MEDIA_BASE) ||
       !compatible_names(owner+MEDIA_BASE,source+MEDIA_BASE)) return FR_INVALID_NAME;
    struct media_ref ref={.magic={'K','M','S','1'},.bytes=(uint32_t)info->fsize,.stamp=file_stamp(info)};
    memcpy(ref.owner,owner+MEDIA_BASE,36);
    memcpy(ref.target,source+MEDIA_BASE,36);
    ref.crc=kui_crc32_capture(0,&ref,offsetof(struct media_ref,crc));
    struct media_ref existing;
    FRESULT r=read_ref(link,&existing);
    if(absent(r)) {
        FIL file;
        if(stopped(cancel)) return FR_DENIED;
        kui_games_storage_lookup_discard();
        r=f_open(&file,MEDIA_TEMP,FA_CREATE_ALWAYS|FA_WRITE);
        if(r!=FR_OK) return r;
        bool ok=write_data(&file,&ref,sizeof(ref)) && f_sync(&file)==FR_OK;
        if(f_close(&file)!=FR_OK || !ok) return FR_DISK_ERR;
        if(stopped(cancel)) { (void)f_unlink(MEDIA_TEMP);return FR_DENIED; }
        r=f_rename(MEDIA_TEMP,link);
        if(r!=FR_OK) return r;
        *created=true;
    } else if(r==FR_INVALID_OBJECT || (r==FR_OK && memcmp(&ref,&existing,sizeof(ref)))) {
        return FR_EXIST; /* Never replace an owner file or a different binding. */
    } else if(r!=FR_OK) return r;
    if(*created && (read_ref(link,&existing)!=FR_OK || memcmp(&ref,&existing,sizeof(ref)))) return FR_DISK_ERR;
    r=shared_path(owner,resolved,NULL);
    return r==FR_OK && !strcmp(resolved,source)?FR_OK:FR_DISK_ERR;
}

/* Compare the entire physical file on the mounted card. Size and release
 * metadata can reject candidates but cannot establish equal contents. */
static bool identical_payloads(FIL *a,FIL *b,struct transfer *t,bool *same) {
    *same=false;
    if(f_size(a)!=f_size(b) || a->obj.sclust==b->obj.sclust) return true;
    uint8_t *buf=malloc(2u*COPY_BYTES);
    if(!buf) return true; /* Keep both if the optional comparison cannot fit. */
    if(t->progress) t->progress(t->ctx,KUI_MEDIA_COMPARE,0,0);
    bool ok=f_lseek(a,0)==FR_OK;
    uint32_t bytes=(uint32_t)f_size(a),pos=0;
    while(ok && pos<bytes && !stopped(t->cancel)) {
        UINT n=bytes-pos>COPY_BYTES?COPY_BYTES:bytes-pos,got;
        ok=f_read(a,buf,n,&got)==FR_OK && got==n &&
           f_read(b,buf+COPY_BYTES,n,&got)==FR_OK && got==n;
        if(!ok || memcmp(buf,buf+COPY_BYTES,n)) break;
        pos+=n;
        if(t->progress) t->progress(t->ctx,KUI_MEDIA_RECEIVE,pos,bytes);
    }
    free(buf);
    *same=ok && pos==bytes && !stopped(t->cancel);
    return ok;
}

static enum kui_media_result share_from_card(struct transfer *t,struct kui_media_game *game,
        const char *source,const char *owner,enum kui_media_kind kind,unsigned pages,bool consolidate) {
    FILINFO info,local;
    FRESULT r=f_stat(source,&info);
    if(absent(r)) return KUI_MEDIA_MISSING;
    if(r!=FR_OK) return KUI_MEDIA_ERROR;
    if((info.fattrib&(AM_DIR|AM_SYS|AM_HID)) || !info.fsize || info.fsize!=(uint32_t)info.fsize)
        return KUI_MEDIA_MISSING;
    r=f_stat(owner,&local);
    if(consolidate) {
        if(absent(r)) return KUI_MEDIA_MISSING;
        if(r!=FR_OK) return KUI_MEDIA_ERROR;
        if((local.fattrib&(AM_DIR|AM_RDO|AM_SYS|AM_HID)) || local.fsize!=info.fsize)
            return KUI_MEDIA_MISSING;
    } else if(!absent(r)) return KUI_MEDIA_ERROR;
    FIL in;
    if(f_open(&in,source,FA_READ)!=FR_OK) return KUI_MEDIA_ERROR;
    struct kui_media_index index;
    bool pdf=kind==KUI_MEDIA_MANUAL && !strcmp(owner+strlen(owner)-4,".pdf");
    bool valid,io=false;
    if(kind==KUI_MEDIA_PREVIEW) {
        enum kui_preview_index_result status=kui_preview_index(&in,&index);
        io=status==KUI_PREVIEW_INDEX_IO_ERROR;
        valid=status==KUI_PREVIEW_INDEX_OK && index.version==2;
    } else valid=pdf?valid_pdf(&in):
        kui_media_container_index(&in,true,&index) && (!pages || index.count==pages) && kui_manual_check_pages(&in,t->cancel);
    uint32_t cluster=(uint32_t)in.obj.fs->csize*512u;
    if(valid && consolidate && !stopped(t->cancel)) {
        FIL other;
        if(f_open(&other,owner,FA_READ)!=FR_OK) io=true;
        else {
            if(!identical_payloads(&in,&other,t,&valid)) io=true;
            if(f_close(&other)!=FR_OK) io=true;
        }
    }
    io=io || f_error(&in);
    if(f_close(&in)!=FR_OK || io) return KUI_MEDIA_ERROR;
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(!valid) return KUI_MEDIA_MISSING;
    if(consolidate) {
        bool safe;
        if(can_retire(owner,&safe,t->cancel)!=FR_OK) return KUI_MEDIA_ERROR;
        if(!safe) return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_MISSING;
    }
    if(t->progress) t->progress(t->ctx,KUI_MEDIA_REUSE,0,0);
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    bool created;
    r=publish_share(owner,source,&info,&created,t->cancel);
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(r==FR_EXIST || (consolidate && r==FR_DENIED)) return KUI_MEDIA_MISSING;
    if(r!=FR_OK) return KUI_MEDIA_ERROR;
    if(consolidate) {
        FILINFO check;
        if(!cluster || f_stat(owner,&check)!=FR_OK || check.fattrib!=local.fattrib ||
           file_stamp(&check)!=file_stamp(&local) || check.fsize!=local.fsize) return KUI_MEDIA_ERROR;
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        if(f_unlink(owner)!=FR_OK) return KUI_MEDIA_ERROR;
        uint64_t clusters=(info.fsize+cluster-1u)/cluster;
        game->reclaimed_bytes+=(clusters-(created?1u:0u))*cluster;
        ++game->consolidated;
    }
    return pdf?KUI_MEDIA_ORIGINAL_EXISTING:KUI_MEDIA_EXISTING;
}

/* Existing downloads normally need no identity lookup. Only examine a
 * physical file whose size repeats, then require a live single-disc ID and
 * a previously recorded release match. Keep the first registered original. */
static enum kui_media_result consolidate_hit(struct kui_media_game *game,struct transfer *t,
        const char *path,enum kui_media_kind kind,enum kui_media_result hit,struct hit_info physical) {
    struct kui_media_history *h=game->history;
    if(!h || physical.shared || game->entry->disc || game->entry->group[0] || game->entry->media_disc1_key[0]) return hit;
    if(!h->sized) {
        if(!kui_media_size_inventory(&h->sizes,&h->size_count,t->cancel))
            return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR;
        h->sized=true;
    }
    if(!h->size_count) return hit;
    unsigned lo=0,hi=h->size_count;
    while(lo<hi) {
        unsigned mid=lo+(hi-lo)/2u;
        if(h->sizes[mid]<physical.bytes) lo=mid+1;
        else hi=mid;
    }
    if(lo==h->size_count || h->sizes[lo]!=physical.bytes) return hit;
    if(!load_history(h,t)) return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR;
    if(!h->used) return hit;
    struct kui_games_disc_identity *id=&game->identity;
    if(!id->product[0]) {
        enum kui_games_identity_result found=kui_games_media_identity(game->entry->path,id,t->log,t->cancel);
        if(found!=KUI_GAMES_IDENTITY_FOUND) return stopped(t->cancel)?KUI_MEDIA_STOPPED:hit;
    }
    uint8_t release[16];
    if(!prior_eligible(game,id) || !release_key(id->title,id->product,id->version,id->region,release)) return hit;
    for(unsigned i=0;i<h->used;++i) {
        struct kui_prior_download *p=&h->items[i];
        if(p->ambiguous || memcmp(release,p->release,16)) continue;
        if(!memcmp(path+MEDIA_BASE,p->key,32)) break;
        const char *ext=path+MEDIA_BASE+33;
        for(unsigned n=0;n<(kind==KUI_MEDIA_PREVIEW?2u:1u);++n) {
            char source[ASSET_PATH];
            snprintf(source,sizeof(source),MEDIA_PREFIX "%s.%s",p->key,
                kind==KUI_MEDIA_PREVIEW?(n?"kpv":"kp2"):ext);
            enum kui_media_result r=share_from_card(t,game,source,path,kind,0,true);
            if(r!=KUI_MEDIA_MISSING) return r;
        }
    }
    return hit;
}

static enum kui_media_result prior_media(struct kui_media_game *game,struct transfer *t,
        const char *final,enum kui_media_kind kind,unsigned pages) {
    const struct kui_games_disc_identity *id=t->id;
    if(!prior_eligible(game,id)) return KUI_MEDIA_MISSING;
    struct kui_media_history *h=game->history;
    char current[33];
    uint8_t release[16];
    if(!release_key(id->title,id->product,id->version,id->region,release) ||
       !kui_games_media_key(game->entry->path,current)) return KUI_MEDIA_MISSING;
    if(!load_history(h,t)) return stopped(t->cancel)?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR;
    for(unsigned i=0;i<h->used;++i) {
        const struct kui_prior_download *p=&h->items[i];
        if(p->ambiguous || memcmp(p->release,release,16) || !strcmp(current,p->key)) continue;
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        enum kui_media_result r;
        if(kind==KUI_MEDIA_COVER) {
            char master[COVER_MASTER_CAP];
            snprintf(master,sizeof(master),KUI_DOWNLOADED_COVERS "/%s.kct",p->key);
            r=master_present(master,t->cancel);
            if(r==KUI_MEDIA_EXISTING) {
                if(!strcmp(master,final)) continue;
                if(t->progress) t->progress(t->ctx,KUI_MEDIA_REUSE,0,0);
                if(!finish_cover(game->entry,master,final,t)) return KUI_MEDIA_ERROR;
            }
        } else {
            char source[sizeof(MEDIA_DIR)+38u];
            if(kind==KUI_MEDIA_PREVIEW) {
                snprintf(source,sizeof(source),MEDIA_DIR "/%s.kp2",p->key);
                r=share_from_card(t,game,source,final,kind,pages,false);
                if(r!=KUI_MEDIA_MISSING) {
                    game->reused=r==KUI_MEDIA_EXISTING;
                    return r;
                }
            }
            const char *ext=kind==KUI_MEDIA_PREVIEW?"kpv":pages?"kdm":"pdf";
            snprintf(source,sizeof(source),MEDIA_DIR "/%s.%s",p->key,ext);
            r=share_from_card(t,game,source,final,kind,pages,false);
        }
        if(r==KUI_MEDIA_MISSING) continue;
        game->reused=r==KUI_MEDIA_EXISTING || r==KUI_MEDIA_ORIGINAL_EXISTING;
        return r;
    }
    return KUI_MEDIA_MISSING;
}

static enum kui_media_result fetch_cover(struct kui_media_game *game,struct transfer *t,
        kui_media_connect_fn connect,const char *selector) {
    const struct kui_games_entry *entry=game->entry;
    if(entry->cover_path[0]) return KUI_MEDIA_OWNER;
    const char *leaf=strrchr(entry->path,'/');
    if(!leaf || !kui_game_image_name_supported(leaf+1)) return KUI_MEDIA_UNIDENTIFIED;
    char key[KUI_COVER_PATH_CAP];
    if(strlen(entry->path)>=KUI_COVER_PATH_CAP || !kui_cover_key(entry->name,key))
        return unavailable(t,KUI_MEDIA_REASON_LOCAL_PATH);
    struct cover_update c={0};
    if(!kui_games_prepare_media_cover_state(entry,&c.state,&game->identity,t->log,t->cancel)) return KUI_MEDIA_ERROR;
    if(c.state==KUI_GAMES_MEDIA_COVER_OWNER)
        return KUI_MEDIA_OWNER;
    if(c.state==KUI_GAMES_MEDIA_COVER_MANAGED && game->artwork_mode==KUI_ART_MISSING) return KUI_MEDIA_EXISTING;
    if(!game->identity.product[0]) {
        enum kui_games_identity_result found=kui_games_media_identity(entry->path,&game->identity,t->log,t->cancel);
        if(found!=KUI_GAMES_IDENTITY_FOUND) return found==KUI_GAMES_IDENTITY_UNKNOWN?KUI_MEDIA_UNIDENTIFIED:KUI_MEDIA_ERROR;
    }
    t->id=&game->identity;
    c.release=kui_internet_cover_name(t->id);
    bool small=kui_internet_cover_small_url(t->id,t->url,sizeof(t->url));
    if(!small && !kui_internet_cover_url(t->id,t->url,sizeof(t->url))) {
        if(c.release) return unavailable(t,KUI_MEDIA_REASON_NOT_LISTED);
        t->reason=KUI_MEDIA_REASON_NO_RELEASE;
        return KUI_MEDIA_UNIDENTIFIED;
    }
    if(c.state==KUI_GAMES_MEDIA_COVER_MANAGED) {
        FIL selected;
        if(kui_games_open_compact_target(&selected,selector,c.current,sizeof(c.current))!=FR_OK) return KUI_MEDIA_ERROR;
        if(f_close(&selected)!=FR_OK) return KUI_MEDIA_ERROR;
    }
    if(game->artwork_mode!=KUI_ART_MISSING) {
        const char *done=kui_artwork_batch_checked(game,c.release);
        if(done) return bind_cover(game,t,&c,selector,done)?KUI_MEDIA_EXISTING:KUI_MEDIA_ERROR;
    }
    if(!c.current[0]) {
        if(!cover_master(entry,t->id,c.master,t->log,t->cancel)) return KUI_MEDIA_ERROR;
        if(c.master[0]) {
            enum kui_media_result present=master_present(c.master,t->cancel);
            if(present==KUI_MEDIA_EXISTING) {
                if(game->artwork_mode==KUI_ART_MISSING)
                    return finish_cover(entry,c.master,selector,t)?KUI_MEDIA_EXISTING:KUI_MEDIA_ERROR;
                strcpy(c.current,c.master);
            } else if(present!=KUI_MEDIA_MISSING) return present;
        }
    }
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(game->artwork_mode==KUI_ART_MISSING) {
        enum kui_media_result prior=prior_media(game,t,selector,KUI_MEDIA_COVER,0);
        if(prior!=KUI_MEDIA_MISSING) return prior;
    }
    if(game->offline) return KUI_MEDIA_NEEDS_INTERNET;
    /* A transfer invalidates the directory cache and the decoder can use its RAM. */
    kui_games_storage_lookup_discard();
    t->session=connect(t->ctx);
    if(!t->session || !ensure_dir("0:/KUI") || !ensure_dir(MEDIA_DIR) || !ensure_dir(KUI_DOWNLOADED_COVERS))
        return KUI_MEDIA_ERROR;
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    bool preferred_png=false;
    if(game->artwork_mode==KUI_ART_CHECK && c.current[0]) {
        c.conditional=load_cover_validator(t,small,&c);
        /* Recheck the provider that actually supplied this version before
         * paying for a repeat attempt at a missing or rejected thumbnail. */
        if(small && !c.conditional && kui_internet_cover_url(t->id,t->url,sizeof(t->url))) {
            c.conditional=load_cover_validator(t,false,&c);
            if(c.conditional) { small=false; preferred_png=true; }
            else if(!kui_internet_cover_small_url(t->id,t->url,sizeof(t->url))) return KUI_MEDIA_ERROR;
        }
    }
    enum kui_media_result result=cover_transfer(game,t,&c,selector,small);
    /* The Archive thumbnail and Libretro PNG use independent hosts. A
     * connection failure on one says nothing about the other. Never retry
     * a rate limit, verification failure, card error or cancellation here. */
    if((result==KUI_MEDIA_MISSING || result==KUI_MEDIA_CONNECT_FAILED) && (small || preferred_png)) {
        bool alternate=small?kui_internet_cover_url(t->id,t->url,sizeof(t->url)):
            kui_internet_cover_small_url(t->id,t->url,sizeof(t->url));
        if(alternate) {
            c.conditional=game->artwork_mode==KUI_ART_CHECK && c.current[0] &&
                load_cover_validator(t,!small,&c);
            result=cover_transfer(game,t,&c,selector,!small);
        }
    }
    return result;
}

static enum kui_media_result fetch_mounted(struct transfer *t, struct kui_media_game *game,
        enum kui_media_kind kind, kui_media_connect_fn connect, char final[KUI_GAMES_FILE_CAP]) {
    const struct kui_games_entry *entry = game->entry;
    enum kui_media_result result;
    bool replacing_preview=false;
    enum kui_media_reason preview_reason=KUI_MEDIA_REASON_PROVIDER_MISSING;
    enum cache_status cache;
    struct hit_info hit;
    uint32_t preview_crc=0;
    if(kind==KUI_MEDIA_COVER) return fetch_cover(game,t,connect,final);
    {
        unsigned version = 0;
        char upgraded[KUI_GAMES_FILE_CAP];
        if(kind == KUI_MEDIA_PREVIEW) {
            if(!upgraded_preview_path(final,upgraded)) return KUI_MEDIA_ERROR;
            cache = cached_for_set(entry,upgraded,kind,false,&version,&hit);
            if(cache == CACHE_INVALID_PREVIEW || (cache == CACHE_FOUND && version != 2)) {
                cache = cached(final,kind,false,NULL);
                if(cache == CACHE_ERROR) return KUI_MEDIA_ERROR;
                if(cache != CACHE_FOUND) return unavailable(t,KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW);
                if(t->log) t->log("Preview: damaged upgrade kept, using original %s",final);
                return KUI_MEDIA_EXISTING;
            }
            if(cache == CACHE_FOUND) {
                /* A borrowed upgrade cannot authorize retiring a physical clip. */
                if(hit.shared) return KUI_MEDIA_EXISTING;
                result=finish_preview(game,upgraded,KUI_MEDIA_EXISTING,false,t->cancel);
                return result==KUI_MEDIA_EXISTING?consolidate_hit(game,t,upgraded,kind,result,hit):result;
            }
            if(cache == CACHE_ERROR) return KUI_MEDIA_ERROR;
        }
        cache = cached_for_set(entry,final,kind,false,&version,&hit);
        if(cache == CACHE_INVALID_PREVIEW) return unavailable(t,KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW);
        if(cache == CACHE_ERROR) return KUI_MEDIA_ERROR;
        /* KPV1 discarded source audio. Either scan scope can upgrade it
         * alongside the original. A current KPV2 may intentionally be silent. */
        if(cache == CACHE_FOUND && kind == KUI_MEDIA_PREVIEW && version == 1) {
            strcpy(final,upgraded);
            replacing_preview=true;
        } else if(cache == CACHE_FOUND) {
            if(hit.shared) return KUI_MEDIA_EXISTING;
            result=kind==KUI_MEDIA_PREVIEW?finish_preview(game,final,KUI_MEDIA_EXISTING,false,t->cancel):KUI_MEDIA_EXISTING;
            return result==KUI_MEDIA_EXISTING?consolidate_hit(game,t,final,kind,result,hit):result;
        }
        if(kind == KUI_MEDIA_MANUAL && entry->media_disc1_key[0]) {
            char pdf[KUI_GAMES_FILE_CAP];
            if(!kui_media_original_path(entry,kind,pdf)) return KUI_MEDIA_ERROR;
            cache = cached_for_set(entry,pdf,kind,true,NULL,&hit);
            if(cache == CACHE_FOUND) return consolidate_hit(game,t,final,kind,KUI_MEDIA_ORIGINAL_EXISTING,hit);
            if(cache != CACHE_MISSING) return KUI_MEDIA_ERROR;
        }
    }

    /* The box manual and preview belong to Disc 1, even when a later disc
     * is scanned first and its product serial differs. */
    if(kind != KUI_MEDIA_COVER && entry->media_disc1_key[0] && !game->set_identity.product[0]) {
        char first[KUI_GAMES_FILE_CAP];
        if(kui_games_library_media_disc1(entry,first) && strcmp(entry->path,first)) {
            enum kui_games_identity_result found = kui_games_media_identity(first,&game->set_identity,t->log,t->cancel);
            if(found == KUI_GAMES_IDENTITY_ERROR) return KUI_MEDIA_ERROR;
        }
    }
    t->id = kind != KUI_MEDIA_COVER && game->set_identity.product[0] ? &game->set_identity : &game->identity;
    if(!t->id->product[0]) {
        enum kui_games_identity_result found = kui_games_media_identity(entry->path,&game->identity,t->log,t->cancel);
        if(found != KUI_GAMES_IDENTITY_FOUND) return found == KUI_GAMES_IDENTITY_UNKNOWN ?
            KUI_MEDIA_UNIDENTIFIED : KUI_MEDIA_ERROR;
    }
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    unsigned pages = kind == KUI_MEDIA_MANUAL ? kui_internet_manual_pages(t->id) : 0;
    bool has_url=kui_internet_extra_url(t->id,kind,t->url,sizeof(t->url));
    bool monaco=kind==KUI_MEDIA_MANUAL && !pages && has_url && !strcmp(t->url,KUI_MONACO_ONLINE_PDF);
    unsigned preview_attempt=0, preview_start=0;
    if(kind==KUI_MEDIA_PREVIEW && !has_url)
        has_url=kui_internet_preview_fallback_url(t->id,&preview_attempt,t->url,sizeof(t->url),&preview_start);
    unsigned avc=0;
#if KUI_AVC_PREVIEWS
    struct kui_avc_clip avc_clip;
    if(kind==KUI_MEDIA_PREVIEW && !has_url) avc=kui_internet_avc_index(t->id);
#endif
    bool still=kind==KUI_MEDIA_PREVIEW && !has_url && !avc && kui_internet_still_url(t->id,t->url,sizeof(t->url));
    /* A permanently unlisted title must not force a new directory walk
     * on each scan. Resolve local copies before loading any AVC decoder. */
    if(pages || monaco || (kind==KUI_MEDIA_PREVIEW && (has_url || avc || (still && !replacing_preview)))) {
        enum kui_media_result prior=prior_media(game,t,final,kind,monaco?MONACO_PAGES:pages);
        if(prior!=KUI_MEDIA_MISSING) return prior;
    }
#if KUI_AVC_PREVIEWS
    if(avc) {
        if(kui_disc_reset_required() || kui_disc_read_pending(NULL))
            return unavailable(t,KUI_MEDIA_REASON_AVC_BUSY);
        if(!avc_prepare(t,avc-1,&avc_clip))
            return stopped(t->cancel)?KUI_MEDIA_STOPPED:unavailable(t,KUI_MEDIA_REASON_AVC_MODULE);
        has_url=true;
    }
#endif
    /* An owner's legacy clip always beats a screenshot. KPV1 also lets
     * the usual upgrade path promote this still when a movie is indexed. */
    if(still && replacing_preview) return KUI_MEDIA_EXISTING;
    if(!pages && !has_url && !still) {
        /* A manual saved by a previous catalogue is still available offline.
         * Disc sets already checked their shared PDF before reading the ID. */
        if(kind==KUI_MEDIA_MANUAL && !entry->media_disc1_key[0]) {
            if(!kui_media_original_path(entry,kind,final)) return KUI_MEDIA_ERROR;
            cache=check_cache(final,kind,true,NULL,&hit);
            if(cache == CACHE_FOUND) return consolidate_hit(game,t,final,kind,KUI_MEDIA_ORIGINAL_EXISTING,hit);
            if(cache != CACHE_MISSING) return KUI_MEDIA_ERROR;
            cache=quick_guide(t->id,final);
            if(cache==CACHE_FOUND) return KUI_MEDIA_GUIDE;
            if(cache==CACHE_INVALID_GUIDE) return unavailable(t,KUI_MEDIA_REASON_INVALID_GUIDE);
            if(cache==CACHE_ERROR) return KUI_MEDIA_ERROR;
        }
        if(kui_internet_cover_name(t->id)) return unavailable(t,KUI_MEDIA_REASON_NOT_LISTED);
        t->reason=KUI_MEDIA_REASON_NO_RELEASE;
        return KUI_MEDIA_UNIDENTIFIED;
    }
    struct kui_manual_batch *book=game->manual_batch;
    const char *item=pages && book ? kui_internet_manual_item(t->id) : NULL;
    bool reuse=item && book->item && book->pages==pages && !strcmp(book->item,item) &&
        strcmp(book->path,final) && book->bytes<=KUI_MANUAL_BYTES_MAX && book->bytes>8+4*(pages+1);
    FILE_RETRY:
    if(kind == KUI_MEDIA_MANUAL && !pages && !monaco) {
        if(!kui_media_original_path(entry,kind,final)) return KUI_MEDIA_ERROR;
        cache = cached_for_set(entry,final,kind,true,NULL,&hit);
        if(cache == CACHE_FOUND) return consolidate_hit(game,t,final,kind,KUI_MEDIA_ORIGINAL_EXISTING,hit);
        if(cache != CACHE_MISSING) return KUI_MEDIA_ERROR;
        enum kui_media_result prior=prior_media(game,t,final,kind,0);
        if(prior!=KUI_MEDIA_MISSING) return prior;
        /* Page requests used the same URL scratch space. */
        if(!kui_internet_extra_url(t->id,kind,t->url,sizeof(t->url))) return KUI_MEDIA_MISSING;
    }
    if(!t->session && !reuse) {
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        if(game->offline) return KUI_MEDIA_NEEDS_INTERNET;
        kui_games_storage_lookup_discard();
        t->session = connect(t->ctx);
        if(!t->session) return KUI_MEDIA_ERROR;
        if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
        if(!ensure_dir("0:/KUI") || !ensure_dir(MEDIA_DIR)) return KUI_MEDIA_ERROR;
    }
    FIL file;
    if(f_open(&file,MEDIA_TEMP,FA_READ|FA_WRITE|FA_CREATE_ALWAYS) != FR_OK) return KUI_MEDIA_ERROR;
    if(reuse) {
        uint8_t *buffer=malloc(COPY_BYTES);
        result=buffer?copy_book(t,book,&file,buffer):KUI_MEDIA_MISSING;
        free(buffer);
    } else if(pages) result = fetch_pages(t,&file,pages);
    else if(monaco) result = fetch_monaco(t,&file);
#if KUI_AVC_PREVIEWS
    else if(avc) result=fetch_avc(t,&file,avc-1,&preview_crc,&avc_clip,game);
#endif
    else if(still) {
        result=get(t,512u*1024u,&file);
        if(result==KUI_MEDIA_INSTALLED) {
            enum kui_compact_result encoded=kui_compact_still(&file,t->cancel);
            if(encoded==KUI_COMPACT_INVALID) result=unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
            else if(encoded!=KUI_COMPACT_OK) result=KUI_MEDIA_ERROR;
        }
    }
    else if(kind == KUI_MEDIA_PREVIEW) result = fetch_preview(t,&file,preview_start,replacing_preview?&preview_crc:NULL);
    else {
        if(t->progress) t->progress(t->ctx,KUI_MEDIA_MANUAL_PDF,0,0);
        result=get(t,KUI_MANUAL_BYTES_MAX,&file);
        if(result==KUI_MEDIA_INSTALLED) {
            if(f_lseek(&file,0)!=FR_OK) result=KUI_MEDIA_ERROR;
            else if(!valid_pdf(&file)) result=unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
        }
    }
    uint32_t book_bytes=pages?(uint32_t)f_size(&file):0;
    if(result==KUI_MEDIA_INSTALLED && f_sync(&file)!=FR_OK) result=KUI_MEDIA_ERROR;
    if(f_close(&file)!=FR_OK) {
        t->keep_prefix=false;
        result=KUI_MEDIA_ERROR;
    }
    if(result==KUI_MEDIA_INSTALLED && (replacing_preview || avc) && !complete_preview(MEDIA_TEMP,&preview_crc,t->cancel))
        result=KUI_MEDIA_ERROR;
    if(stopped(t->cancel)) result=KUI_MEDIA_STOPPED;
    if(result==KUI_MEDIA_INSTALLED && f_rename(MEDIA_TEMP,final)!=FR_OK) result=KUI_MEDIA_ERROR;
    if(result != KUI_MEDIA_INSTALLED) {
        bool retained=false;
        if(pages && t->keep_prefix && result!=KUI_MEDIA_ERROR) {
            /* The previous verified prefix remains intact until the
             * replacement has been flushed and closed. Never overwrite
             * an unrecognized file or use an incomplete book as a KDM. */
            if(!t->resumed || f_unlink(t->checkpoint)==FR_OK)
                retained=f_rename(MEDIA_TEMP,t->checkpoint)==FR_OK;
            if(t->log) t->log("Manual: page checkpoint %s",retained?"saved":"unavailable");
            t->keep_prefix=false;
        }
        if(!retained && f_unlink(MEDIA_TEMP) != FR_OK) return KUI_MEDIA_ERROR;
        if(reuse && result==KUI_MEDIA_MISSING) {
            book->item=NULL;
            reuse=false;
            goto FILE_RETRY;
        }
        if(kind==KUI_MEDIA_PREVIEW && result==KUI_MEDIA_MISSING &&
           (t->reason==KUI_MEDIA_REASON_PROVIDER_MISSING || t->reason==KUI_MEDIA_REASON_TOO_LARGE ||
            t->reason==KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW)) {
            /* The byte limit applies to each verified source independently.
             * Keep a useful reason if later alternatives are simply absent. */
            if(t->reason==KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW ||
               preview_reason==KUI_MEDIA_REASON_PROVIDER_MISSING) preview_reason=t->reason;
            if(kui_internet_preview_fallback_url(t->id,&preview_attempt,t->url,sizeof(t->url),&preview_start))
                goto FILE_RETRY;
            t->reason=preview_reason;
        }
        if(pages && has_url && (result==KUI_MEDIA_MISSING || result==KUI_MEDIA_CONNECT_FAILED)) {
            if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
            if(t->log) t->log("Manual: pages unavailable, checking for the original PDF");
            t->failed_page=0;
            pages = 0;
            goto FILE_RETRY;
        }
        return result;
    }
    if(pages && t->resumed && f_unlink(t->checkpoint)!=FR_OK && t->log)
        t->log("Manual: keeping earlier page checkpoint");
    if(pages && item && !reuse && strlen(final)<sizeof(book->path)) {
        book->item=item;
        book->pages=pages;
        book->crc=t->manual_crc;
        book->bytes=book_bytes;
        strcpy(book->path,final);
    }
    if(replacing_preview) {
        unsigned version=0;
        if(cached(final,kind,false,&version)!=CACHE_FOUND || version!=2) {
            game->preview_cleanup_pending=true;
            return KUI_MEDIA_ERROR;
        }
        return finish_preview(game,final,KUI_MEDIA_INSTALLED,true,t->cancel);
    }
    return kind == KUI_MEDIA_MANUAL && !pages && !monaco ? KUI_MEDIA_ORIGINAL : KUI_MEDIA_INSTALLED;
}

/* A raw BIN can be a complete game. Only investigate after identity lookup
 * failed, and only when the normal selector walk still lists the file
 * separately from a visible descriptor. A damaged descriptor can also
 * expose a real track, so this finding never authorizes cleanup. */
struct bin_check {
    const char *leaf;
    bool visible,descriptor;
};
static bool check_sibling(void *ctx,const char *name,bool directory) {
    struct bin_check *check=ctx;
    if(directory) return true;
    if(!strcmp(name,check->leaf)) check->visible=true;
    const char *ext=strrchr(name,'.');
    if(ext && ext!=name && (!strcasecmp(ext,".gdi") || !strcasecmp(ext,".cue")))
        check->descriptor=true;
    return true;
}
static bool loose_bin(const struct kui_games_entry *entry,kui_cancel_fn cancel) {
    const char *leaf=strrchr(entry->path,'/');
    if(!leaf || entry->media_disc1_key[0] || entry->disc || entry->group[0]) return false;
    const char *ext=strrchr(leaf+1,'.');
    if(!ext || ext==leaf+1 || strcasecmp(ext,".bin") || stopped(cancel)) return false;
    char parent[KUI_DEST_ROOT_CAP];
    size_t n=(size_t)(leaf-entry->path);
    if(!n || n>=sizeof(parent)) return false;
    memcpy(parent,entry->path,n);parent[n]=0;
    struct bin_check check={.leaf=leaf+1};
    return kui_games_visit_images(parent,check_sibling,&check,cancel) && check.visible && check.descriptor;
}

enum kui_media_result kui_media_fetch_internet(struct kui_media_game *game,
        enum kui_media_kind kind, kui_media_connect_fn connect, kui_log_fn log,
        kui_cancel_fn cancel, kui_media_progress_fn progress, void *ctx) {
    if(game) {
        game->reused=false;
        game->consolidated=0;
        game->reclaimed_bytes=0;
        game->reason=KUI_MEDIA_REASON_NONE;
        game->previews_removed=0;
        game->preview_cleanup_pending=false;
        game->provider_responded=false;
        game->us_manual=false;
        game->failed_page=0;
        game->avc_peak=game->avc_denied=game->avc_available=0;
    }
    if(stopped(cancel)) return KUI_MEDIA_STOPPED;
    char final[KUI_GAMES_FILE_CAP];
    if(!connect || !game || !game->entry || game->entry->disabled || game->entry->directory) return KUI_MEDIA_ERROR;
    if(!kui_media_file_path(game->entry,kind,final)) {
        game->reason=KUI_MEDIA_REASON_LOCAL_PATH;
        return KUI_MEDIA_MISSING;
    }
    if(kui_games_storage_open(log) != KUI_GAMES_STORAGE_OK) return KUI_MEDIA_ERROR;
    struct transfer t = {.attempt=game->attempt,.progress=progress,.ctx=ctx,.cancel=cancel,.log=log};
    enum kui_media_result r = fetch_mounted(&t,game,kind,connect,final);
    /* The card is fine. The scan records this file and goes on. */
    if(r==KUI_MEDIA_TRANSFER_FAILED) r=KUI_MEDIA_CONNECT_FAILED;
    if((r==KUI_MEDIA_INSTALLED || r==KUI_MEDIA_ORIGINAL || (r==KUI_MEDIA_EXISTING && game->reused)) &&
       game->history && game->history->loaded && t.id &&
       prior_eligible(game,t.id)) {
        uint8_t release[16];
        char key[33];
        if(release_key(t.id->title,t.id->product,t.id->version,t.id->region,release) &&
           kui_games_media_key(game->entry->path,key)) remember_key(game->history,release,key);
    }
    if(r==KUI_MEDIA_UNIDENTIFIED && t.reason!=KUI_MEDIA_REASON_NO_RELEASE &&
       !game->identity.product[0] && !game->set_identity.product[0] && loose_bin(game->entry,cancel))
        t.reason=KUI_MEDIA_REASON_LOOSE_BIN;
    game->provider_responded=t.provider_responded;
    game->failed_page=t.failed_page;
    if(kind==KUI_MEDIA_MANUAL && (r==KUI_MEDIA_INSTALLED || r==KUI_MEDIA_ORIGINAL))
        game->us_manual=kui_internet_manual_is_us_fallback(t.id);
    if(r == KUI_MEDIA_ERROR && log) log("Media: could not install the complete asset for %.80s",game->entry->name);
    if(!kui_games_storage_done(r != KUI_MEDIA_ERROR)) return KUI_MEDIA_ERROR;
    if(stopped(cancel)) return KUI_MEDIA_STOPPED;
    if(r==KUI_MEDIA_UNIDENTIFIED)
        game->reason=t.reason==KUI_MEDIA_REASON_NONE?KUI_MEDIA_REASON_DISC_ID:t.reason;
    else if(r==KUI_MEDIA_MISSING) game->reason=t.reason;
    return r;
}
