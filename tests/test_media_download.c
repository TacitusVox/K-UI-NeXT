/* SPDX-License-Identifier: GPL-3.0-only */
/* The real install worker sees interrupted HTTP responses and FatFs failures.
 * Media payloads are synthetic except for optional verified MP4 and PDF fixtures.
 * The FAT/exFAT integration suite covers the
 * actual card implementation. */
#include "kui/media_download.h"
#include "kui/artwork_cleanup.h"
#include "kui/artwork_validators.h"
#include "kui/internet_cover.h"
#include "kui/internet_extra.h"
#include "kui/internet_preview.h"
#include "kui/preview_prefix.h"
#include "kui/media_container.h"
#include "kui/games_media_storage.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include "fixtures/cover_images.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define TEMP "0:/KUI/media/fetch.tmp"
#define VIDEO "0:/KUI/media/video.tmp"
#define COVER_REF_TEMP KUI_DOWNLOADED_COVERS "/cover-ref.tmp"
#define FIRST_DISC "/Games/Set/1/disc.gdi"
static struct {
    unsigned offline_page, page_failures, failed_page;
    unsigned resumed_page, requested[16];
    char checkpoint[40];
    uint8_t checkpoint_file[160000];
    size_t checkpoint_size;
    bool close_error;
    unsigned direct_calls;
    bool mirror,wrong_pair,moved_pair,wrong_leaf;
    unsigned lookups,alternates;
    enum kui_http_result lookup_error,alternate_error;
    enum kui_http_result direct_error;
    bool offer_route, direct_invalid;
    bool large_first, large_invalid;
    bool us_book, used_us, fail_truncate, cancel_retry;
    unsigned folder_visits;
    bool descriptor, cue, hide_leaf, partial_folder, cancel_folder;
    unsigned stalls, truncates, retry_messages, copies, pdf_messages, sd_writes_in_request;
    bool no_buffer, active_request, cancel_copy, different_book, oversized, validation_io_error;
    struct kui_manual_batch book;
    unsigned gets, pages, commits, limit_page, fail_page, identities, connects;
    bool mounted, owner_cover, temp, video, saved, short_write, race, dirty, stop, corrupt_png, corrupt_pdf, bad_pages;
    bool has_url, cancel_conversion, fail_identity, small_url, small_bad, small_tiny, small_changed, cover_identity;
    bool legacy, deny_cleanup, corrupt_readback, pending_cleanup, provider_responded;
    unsigned removed;
    char legacy_path[KUI_GAMES_FILE_CAP];
    enum kui_http_result small_result;
    enum kui_media_reason last_reason;
    bool guide_release, no_release, alternate_clips, runabout, short_cache_read;
    enum kui_preview_conversion conversion;
    unsigned unplayable_requests;
    unsigned missing_previews, oversize_previews, preview_requests;
    bool generator, still;
    unsigned prefix_events;
    enum kui_http_result response;
#if KUI_AVC_HOST_TEST || KUI_MONACO_TEST
    unsigned char buffer[4160016], clip[4*1024*1024], saved_file[4160016];
#else
    unsigned char buffer[160000], clip[200], saved_file[160000];
#endif
    size_t length, clip_length, saved_length;
    char dest[KUI_GAMES_FILE_CAP], ref_paths[8][KUI_GAMES_FILE_CAP], ref[KUI_COMPACT_LINK_BYTES];
    char targets[8][KUI_GAMES_FILE_CAP], second_dest[KUI_GAMES_FILE_CAP];
    uint8_t ref_staging[KUI_COMPACT_LINK_BYTES], second_file[90000];
    size_t second_bytes;
    bool ref_temp;
    FIL *ref_handle, *saved_handle;
    const uint8_t *read_pixels;
    unsigned refs;
    bool different, different_pixels, fail_reference, new_pixels, offers_validator;
    char saved_url[64],validator_master[KUI_GAMES_FILE_CAP],etag[24];
    unsigned conditional, bodies;
    enum kui_artwork_mode artwork_mode;
    bool no_connection;
    FIL *clip_handle;
#if KUI_MONACO_TEST
    size_t pdf_size,block_size;
#endif
} test;

#if KUI_AVC_HOST_TEST
#include "avc_verified.h"
#endif
void *__real_malloc(size_t);
void *__wrap_malloc(size_t size) {
#if KUI_AVC_HOST_TEST
    /* A fragmented heap cannot supply the old contiguous module. */
    if(size==KUI_AVC_MEMORY_BYTES) return NULL;
#endif
    if(test.no_buffer && size==96u*1024u) return NULL;
    return __real_malloc(size);
}
static struct kui_games_entry game = {.name="Example",.path="/Games/Example/disc.gdi"};
static const uint8_t pdf[] = "%PDF-1.5\n1 0 obj\nwhatever\nendobj\n%%EOF\r\n";
static const uint8_t legacy_header[16]={'K','P','V','1',160,0,120,0,10,0,0,0,1,0,0,0};
static bool cancel(void) { return test.stop; }
static void reset(void) {
    memset(&test,0,sizeof(test));
    test.has_url=true;
}
#if KUI_AVC_HOST_TEST
#include "avc_media_download.inc"
#endif
bool kui_games_library_media_disc1(const struct kui_games_entry *entry, char path[KUI_GAMES_FILE_CAP]) {
    assert(entry == &game && entry->media_disc1_key[0]);
    strcpy(path,FIRST_DISC);
    return true;
}
bool kui_games_library_media_member(const struct kui_games_entry *entry, unsigned index, char path[KUI_GAMES_FILE_CAP]) {
    if(index == 0) return kui_games_library_media_disc1(entry,path);
    if(index>3) return false;
    snprintf(path,KUI_GAMES_FILE_CAP,"/Games/Set/%u/disc.gdi",index+1);
    return true;
}
const char *kui_internet_cover_name(const struct kui_games_disc_identity *id) {
    if(test.no_release) return NULL;
    if(test.guide_release) return "Aqua GT (Europe) (En,Fr,De)";
    return !strcmp(id->product,"T-1") ? "Example (USA)" : "Example (USA) (Alt front)";
}
bool kui_internet_cover_small_url(const struct kui_games_disc_identity *id,char *url,size_t cap) {
    assert(id->product[0]);snprintf(url,cap,"small");return test.small_url;
}
bool kui_internet_cover_small_pin(const struct kui_games_disc_identity *id,uint32_t *bytes,uint32_t *crc) {
    (void)id;(void)bytes;(void)crc;return false;
}
bool kui_internet_cover_small_matches(const struct kui_games_disc_identity *id,uint32_t bytes,uint32_t crc) {
    assert(id && bytes && crc);return !test.small_changed;
}
bool kui_internet_cover_url(const struct kui_games_disc_identity *id,char *url,size_t cap) {
    assert(id->product[0]);snprintf(url,cap,"cover");return test.has_url;
}
bool kui_internet_still_url(const struct kui_games_disc_identity *id,char *url,size_t cap) {
    assert(id->product[0]);snprintf(url,cap,"cover");return test.still;
}
bool kui_internet_extra_url(const struct kui_games_disc_identity *id,enum kui_media_kind kind,char *url,size_t cap) {
    assert(!strcmp(id->product,"T-1"));
#if KUI_MONACO_TEST
    if(test.pdf_size && kind==KUI_MEDIA_MANUAL) {
        assert(cap>=sizeof(KUI_MONACO_ONLINE_PDF));
        strcpy(url,KUI_MONACO_ONLINE_PDF);
        return true;
    }
#endif
    snprintf(url,cap,"%s",kind==KUI_MEDIA_MANUAL?"manual":"preview");return test.has_url;
}
bool kui_internet_preview_fallback_url(const struct kui_games_disc_identity *id,unsigned *attempt,char *url,size_t cap,unsigned *start_seconds) {
    assert(!strcmp(id->product,"T-1"));
    if(!test.alternate_clips || *attempt>=2) return false;
    ++*attempt;
    *start_seconds=test.generator?KUI_PREVIEW_GENERATOR_START:test.runabout?18u:0u;
    if(test.runabout) snprintf(url,cap,"https://archive.org/download/016860/016860.ogv");
    else snprintf(url,cap,"preview-%u",*attempt);
    return true;
}
bool kui_internet_manual_is_us_fallback(const struct kui_games_disc_identity *id) {assert(id);return test.us_book;}
const char *kui_internet_manual_item(const struct kui_games_disc_identity *id) {
    assert(id);
    return test.different_book?"B":"A";
}
unsigned kui_internet_manual_pages(const struct kui_games_disc_identity *id) {(void)id;return test.pages;}
bool kui_internet_manual_page_url(const struct kui_games_disc_identity *id,unsigned i,char *url,size_t cap) {
    (void)id;snprintf(url,cap,"page%u",i+1);return true;
}
bool kui_internet_page_close(struct kui_http_page_link **link) {
    assert(link && !*link);
    return true;
}
/* Replay the size of Toy Racer page 5. Split both JPEG markers between
 * callbacks and force an SD flush before the last chunk. */
static void large_page(kui_http_write_fn sink,void *ctx,bool valid) {
    static const uint8_t padding[4096]={0};
    size_t left=106782u-sizeof(cover_jpeg);
    assert(sink(ctx,cover_jpeg,1));
    assert(sink(ctx,cover_jpeg+1,sizeof(cover_jpeg)-3));
    while(left) {
        size_t n=left>sizeof(padding)?sizeof(padding):left;
        assert(sink(ctx,padding,n));
        left-=n;
    }
    assert(sink(ctx,cover_jpeg+sizeof(cover_jpeg)-2,1));
    if(valid) assert(sink(ctx,cover_jpeg+sizeof(cover_jpeg)-1,1));
}
enum kui_http_result kui_internet_get_manual_page(struct kui_internet *s,const char *url,uint32_t max,
        kui_http_write_fn sink,void *ctx,kui_http_progress_fn progress,void *progress_ctx,
        struct kui_http_page *page) {
    assert(page && page->final_url && page->capacity && !test.active_request);
    bool first=!strcmp(url,"page1");
    if(test.mirror) {
        if(!strcmp(url,"https://archive.org/metadata/A/workable_servers")) {
            ++test.lookups;
            assert(max>=64 && !page->link && page->direct && page->retryable);
            if(test.lookup_error!=KUI_HTTP_OK) return test.lookup_error;
            const char *json=test.wrong_pair?
                "{\"result\":[\"ia600810.us.archive.org\",\"ia800810.us.archive.org\"]}":
                "{\"result\":[\"ia600808.us.archive.org\",\"ia800808.us.archive.org\"]}";
            assert(sink(ctx,json,11) && sink(ctx,json+11,strlen(json)-11));
            snprintf(page->final_url,page->capacity,"%s",test.moved_pair?"https://example.org/":url);
            return KUI_HTTP_OK;
        }
        assert(page->stats && page->link);
        if(page->direct && !strncmp(url,"https://ia600808.",17)) {
            assert(page->retryable);
            char expected[256];
            snprintf(expected,sizeof(expected),"https://ia600808.us.archive.org/BookReader/BookReaderImages.php?id=A"
                "&itemPath=%%2F13%%2Fitems%%2FA&server=ia600808.us.archive.org&page=n%u_w512.jpg",test.offline_page-1+test.alternates);
            assert(!strcmp(url,expected));
            ++test.alternates;
            if(test.alternate_error==KUI_HTTP_IDLE_TIMEOUT) assert(sink(ctx,cover_jpeg,25));
            if(test.alternate_error!=KUI_HTTP_OK) return test.alternate_error;
            assert(sink(ctx,cover_jpeg,sizeof(cover_jpeg)));
            if(test.wrong_leaf) {
                char *leaf=strstr(page->final_url,"&page=n");
                assert(leaf);
                leaf[7]='9';
            }
            return KUI_HTTP_OK;
        }
        if(page->direct) {
            assert(test.offer_route && page->retryable && !test.direct_calls);
            ++test.direct_calls;
            assert(!strcmp(url,"https://ia800808.us.archive.org/BookReader/BookReaderImages.php?id=A"
                   "&itemPath=%2F13%2Fitems%2FA&server=ia800808.us.archive.org&page=n1_w512.jpg"));
            assert(sink(ctx,cover_jpeg,25));
            return KUI_HTTP_IDLE_TIMEOUT;
        }
    }
    if(page->direct) {
        ++test.direct_calls;
        assert(test.offer_route && test.direct_calls==1 && page->retryable);
        assert(!strcmp(url,"https://ia800808.us.archive.org/BookReader/BookReaderImages.php?id=A"
               "&itemPath=%2F13%2Fitems%2FA&server=ia800808.us.archive.org&page=n1_w512.jpg"));
        page->final_url[0]=0;
        if(test.large_invalid) large_page(sink,ctx,false);
        else if(test.direct_invalid) assert(sink(ctx,"bad page",8));
        return test.direct_error;
    }
    assert(!strncmp(url,"page",4));
    if(test.direct_calls && !strcmp(url,"page2")) assert(!page->retryable);
    test.active_request=true;
    enum kui_http_result result=kui_internet_get(s,url,max,sink,ctx,progress,progress_ctx);
    test.active_request=false;
    page->final_url[0]=0;
    if(test.mirror && result==KUI_HTTP_IDLE_TIMEOUT)
        snprintf(page->final_url,page->capacity,"https://ia800808.us.archive.org/BookReader/BookReaderImages.php?id=A"
                "&itemPath=%%2F13%%2Fitems%%2FA&server=ia800808.us.archive.org&page=n%u_w512.jpg",test.offline_page-1);
    if(test.offer_route && result==KUI_HTTP_OK && first)
        snprintf(page->final_url,page->capacity,"https://ia800808.us.archive.org/BookReader/BookReaderImages.php?id=A"
                "&itemPath=%%2F13%%2Fitems%%2FA&server=ia800808.us.archive.org&page=n0_w512.jpg");
    return result;
}
enum kui_http_result kui_internet_get(struct kui_internet *s,const char *url,uint32_t max,
        kui_http_write_fn sink,void *ctx,kui_http_progress_fn progress,void *progress_ctx) {
    (void)s;(void)progress;(void)progress_ctx;
    ++test.gets;
#if KUI_MONACO_TEST
    if(test.pdf_size) {
        assert(!strcmp(url,KUI_MONACO_ONLINE_PDF) && max==3169673 && test.block_size);
        if(test.pdf_size>max) return KUI_HTTP_TOO_LARGE;
        for(size_t pos=0;pos<test.pdf_size;) {
            size_t bytes=test.pdf_size-pos;
            if(bytes>test.block_size) bytes=test.block_size;
            if(!sink(ctx,test.clip+pos,bytes)) return KUI_HTTP_WRITE_FAILED;
            pos+=bytes;
            if(progress) progress(progress_ctx,(uint32_t)pos,max);
            if(pos>200000 && test.response!=KUI_HTTP_OK) {
                test.stop=test.response==KUI_HTTP_STOPPED;
                return test.response;
            }
        }
        return KUI_HTTP_OK;
    }
#endif
    const uint8_t *data;
    size_t n;
    if(!strcmp(url,"cover")) {
        if(test.new_pixels || (test.different_pixels && !strcmp(game.path,FIRST_DISC))) {data=cover_png_rgba;n=sizeof(cover_png_rgba);}
        else {data=cover_png_rgb;n=sizeof(cover_png_rgb)-(test.corrupt_png?1:0);}
    }
    else if(!strcmp(url,"small")) {
        if(test.small_result!=KUI_HTTP_OK) {
            test.stop=test.small_result==KUI_HTTP_STOPPED;
            return test.small_result;
        }
        if(test.small_bad) {data=pdf;n=sizeof(pdf);}
        else {assert(test.small_tiny || test.small_changed);data=cover_jpeg;n=sizeof(cover_jpeg);}
    }
    else if(!strcmp(url,"manual")) {data=pdf;n=sizeof(pdf)-1-(test.corrupt_pdf?6:0);}
    else if(!strcmp(url,"preview")) {data=(const uint8_t *)"OggS";n=4;}
    else {
        unsigned page;assert(sscanf(url,"page%u",&page)==1);
        if(page<16) ++test.requested[page];
        assert(test.active_request);
        if(test.oversized && test.stalls && test.offline_page==page) {
            static const uint8_t fragment[4096]={0};
            for(unsigned j=0;j<25;j++)assert(sink(ctx,fragment,sizeof(fragment)));
        }
        if(test.offline_page==page && test.stalls) {
            --test.stalls;
            assert(sink(ctx,cover_jpeg,48));
            test.stop=test.cancel_retry;
            return KUI_HTTP_IDLE_TIMEOUT;
        }
        if(test.offline_page==page && test.page_failures) {
            --test.page_failures;
            return KUI_HTTP_SERVER_ERROR;
        }
        if(test.fail_page==page)return KUI_HTTP_MISSING;
        if(test.limit_page==page)return KUI_HTTP_LIMITED;
        if(test.large_first && page==1) {
            large_page(sink,ctx,true);
            return KUI_HTTP_OK;
        }
        data=cover_jpeg;n=sizeof(cover_jpeg)-(test.bad_pages?3:0);
    }
    assert(n<max);
    for(size_t pos=0;pos<n;) {
        size_t size=n-pos > 31 ? 31 : n-pos;
        if(!sink(ctx,data+pos,size))return KUI_HTTP_WRITE_FAILED;
        pos+=size;
        if(test.response!=KUI_HTTP_OK) {
            test.stop=test.response==KUI_HTTP_STOPPED;
            return test.response;
        }
    }
    return KUI_HTTP_OK;
}
bool kui_artwork_validators_load(const char *release,bool small,const char *master,const char *url,struct kui_http_validators *out) {
    assert(release);(void)small;
    memset(out,0,sizeof(*out));
    if(!test.etag[0] || strcmp(master,test.validator_master) || strcmp(url,test.saved_url)) return false;
    strcpy(out->etag,test.etag);
    return true;
}
bool kui_artwork_validators_save(const char *release,bool small,const char *master,const char *url,const struct kui_http_validators *in) {
    assert(release);(void)small;
    strcpy(test.etag,in->etag);
    strcpy(test.saved_url,url);
    strcpy(test.validator_master,master);
    return true;
}
enum kui_http_result kui_internet_get_conditional(struct kui_internet *s,const char *url,uint32_t max,
        kui_http_write_fn sink,void *ctx,kui_http_progress_fn progress,void *progress_ctx,
        const struct kui_http_validators *known,struct kui_http_validators *received) {
    const char *tag=test.new_pixels?"new":"original";
    if(test.offers_validator) strcpy(received->etag,tag);
    if(known) {
        ++test.conditional;
        if(test.offers_validator && !strcmp(tag,known->etag)) { ++test.gets;return KUI_HTTP_NOT_MODIFIED; }
    }
    ++test.bodies;
    return kui_internet_get(s,url,max,sink,ctx,progress,progress_ctx);
}
enum kui_http_result kui_internet_get_prefix(struct kui_internet *s,const char *url,uint32_t max,
        kui_http_write_fn sink,void *ctx,kui_http_progress_fn progress,void *progress_ctx,bool (*complete)(void *)) {
#if KUI_AVC_HOST_TEST
    if(!strcmp(url,AVC_URL)) return avc_response(max,sink,ctx,progress,progress_ctx,complete);
#endif
    unsigned order = test.preview_requests++ + (test.has_url ? 0u : 1u);
    char expected[24]="preview";
    if(order) snprintf(expected,sizeof(expected),"preview-%u",order);
    if(test.runabout) assert(!strcmp(url,"https://archive.org/download/016860/016860.ogv"));
    else if(test.alternate_clips) assert(!strcmp(url,expected));
    else assert(!strcmp(url,"preview"));
    if(test.oversize_previews) {
        --test.oversize_previews;
        return KUI_HTTP_TOO_LARGE;
    }
    if(test.missing_previews) {
        --test.missing_previews;
        return KUI_HTTP_MISSING;
    }
    if(test.generator) {
        assert(max==4500u*1024u && progress);
        progress(progress_ctx,0,244728996u);
        progress(progress_ctx,1024,244728996u);
        progress(progress_ctx,4228655,244728996u);
    }
    enum kui_http_result r = kui_internet_get(s,"preview",max,sink,ctx,progress,progress_ctx);
    assert(!complete(ctx)); /* The mock origin supplies a short whole-file response. */
    return r;
}
enum kui_preview_conversion kui_internet_preview_convert(FIL *src,FIL *dest,unsigned start,kui_cancel_fn stop,kui_log_fn log,uint32_t *crc) {
    (void)log;assert(start==(test.generator ? KUI_PREVIEW_GENERATOR_START : test.runabout ? 18u : 0u));
    assert(f_size(src)==4 && f_lseek(src,0)==FR_OK && !stop());
    if(test.cancel_conversion) {test.stop=true;return KUI_CONVERSION_STOPPED;}
    if(test.unplayable_requests) {--test.unplayable_requests;return KUI_CONVERSION_UNPLAYABLE;}
    if(test.conversion!=KUI_CONVERSION_OK) return test.conversion;
    uint8_t h[16]={ 'K','P','V','2',160,0,120,0,10,0,0,0,1,0,0,0 };
    static const uint8_t pixels[KUI_PREVIEW_FRAME_BYTES]={0};
    if(crc) *crc=kui_crc32_capture(kui_crc32_capture(0,pixels,sizeof(pixels)),h,sizeof(h));
    UINT out=0;
    return f_write(dest,h,sizeof(h),&out)==FR_OK && out==sizeof(h) &&
        f_write(dest,pixels,sizeof(pixels),&out)==FR_OK && out==sizeof(pixels) ? KUI_CONVERSION_OK : KUI_CONVERSION_IO_ERROR;
}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;assert(!test.mounted);test.mounted=true;return KUI_GAMES_STORAGE_OK;
}
void kui_games_storage_lookup_discard(void) {assert(test.mounted);}
void kui_games_storage_lookup_begin(void) {assert(test.mounted);}
void kui_games_storage_lookup_end(void) {assert(test.mounted);}
bool kui_games_storage_done(bool keep) {(void)keep;assert(test.mounted);test.mounted=false;return true;}
bool kui_games_prepare_media_cover(const struct kui_games_entry *entry,bool *present,
        struct kui_games_disc_identity *identity,kui_log_fn log,kui_cancel_fn c) {
    assert(entry==&game && test.mounted);(void)log;(void)c;
    if(identity && test.cover_identity)strcpy(identity->product,"T-1");
    char cover[KUI_GAMES_FILE_CAP];
    assert(kui_media_file_path(entry,KUI_MEDIA_COVER,cover));
    *present = test.owner_cover || (test.saved && !strcmp(cover,test.dest)) ||
        (test.second_bytes && !strcmp(cover,test.second_dest));
    for(unsigned i=0;i<test.refs;++i) if(!strcmp(cover,test.ref_paths[i])) *present=true;
    return true;
}
bool kui_games_prepare_media_cover_state(const struct kui_games_entry *entry,enum kui_games_media_cover_state *state,
        struct kui_games_disc_identity *id,kui_log_fn log,kui_cancel_fn stop) {
    bool present;
    if(!kui_games_prepare_media_cover(entry,&present,id,log,stop)) return false;
    *state=test.owner_cover?KUI_GAMES_MEDIA_COVER_OWNER:present?KUI_GAMES_MEDIA_COVER_MANAGED:KUI_GAMES_MEDIA_COVER_MISSING;
    return true;
}
bool kui_media_size_inventory(uint32_t **s,unsigned *n,kui_cancel_fn cancel) {
    (void)s;(void)n;(void)cancel;assert(0 && "no scan history requested");return false;
}
FRESULT f_opendir(DIR *d,const TCHAR *name) {(void)d;(void)name;assert(0);return FR_DISK_ERR;}
FRESULT f_readdir(DIR *d,FILINFO *info) {(void)d;(void)info;assert(0);return FR_DISK_ERR;}
FRESULT f_closedir(DIR *d) {(void)d;assert(0);return FR_DISK_ERR;}
bool kui_artwork_visit_downloads(kui_download_record_fn visit,void *ctx,kui_cancel_fn cancel) {
    (void)visit;(void)ctx;(void)cancel;
    assert(0 && "no scan history requested");
    return false;
}
enum kui_games_identity_result kui_games_media_identity(const char *path,struct kui_games_disc_identity *out,
        kui_log_fn log,kui_cancel_fn c) {
    (void)log;(void)c;assert(!strcmp(path,game.path) || !strcmp(path,FIRST_DISC));memset(out,0,sizeof(*out));
    ++test.identities;
    if(test.fail_identity)return KUI_GAMES_IDENTITY_UNKNOWN;
    strcpy(out->product,test.different && !strcmp(path,FIRST_DISC) ? "T-2" : "T-1");
    return KUI_GAMES_IDENTITY_FOUND;
}
bool kui_game_image_name_supported(const char *name) {
    return !strcmp(name,"disc.gdi") || !strcmp(name,"test17.BiN");
}
bool kui_games_visit_images(const char *root,kui_games_image_visit_fn visit,void *ctx,kui_cancel_fn stop) {
    assert(test.mounted && !strcmp(root,"/Games/Example") && !stop());
    ++test.folder_visits;
    if(!test.hide_leaf)assert(visit(ctx,"test17.BiN",false));
    assert(visit(ctx,"directory.gdi",true));
    assert(visit(ctx,"other.bin",false));
    if(test.descriptor) assert(visit(ctx,test.cue?"GAME.CuE":"disc.GDI",false));
    if(test.cancel_folder)test.stop=true;
    return !test.partial_folder && !stop();
}
/* A search for a clip, one name after the other. Every name costs one walk
 * of the media folder on the card, whether it is there or not. The button
 * press arrives during walk number `press`. */
#define PROBE_CLIP "0:/KUI/media/0123456789abcdef0123456789abcdef."
#define PROBE_TARGET "fedcba9876543210fedcba9876543210.kp2"
static struct {
    bool on;
    unsigned walks,press,handles;
    const uint8_t *link;
    char last[KUI_GAMES_FILE_CAP];
} probe;
static bool probe_cancelled(void) {return probe.press && probe.walks>=probe.press;}
static void probe_walk(const char *path) {
    assert(!probe_cancelled() && "the search went on after the press");
    ++probe.walks;
    strcpy(probe.last,path);
}
static FRESULT probe_open(FIL *f,const char *path,BYTE mode) {
    assert(mode==FA_READ && !probe.handles);
    probe_walk(path);
    if(probe.link && !strcmp(path,PROBE_CLIP "kul")) {
        test.read_pixels=probe.link;f->obj.objsize=88;
    } else if(probe.link && !strcmp(path,"0:/KUI/media/" PROBE_TARGET)) {
        test.read_pixels=test.saved_file;f->obj.objsize=test.saved_length;
    } else return FR_NO_FILE;
    test.saved_handle=f;++probe.handles;
    return FR_OK;
}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    if(probe.on) {
        probe_walk(path);
        assert(probe.link && !strcmp(path,"0:/KUI/media/" PROBE_TARGET));
        *info=(FILINFO){.fsize=test.saved_length,.fdate=0x1234,.ftime=0x5678};
        return FR_OK;
    }
    if(test.guide_release && strstr(path,".kdm")) {
        memset(info,0,sizeof(*info));
        return !strcmp(path,test.dest) && test.saved ? FR_OK : FR_NO_FILE;
    }
#if KUI_AVC_HOST_TEST
    if(!strcmp(path,AVC_MODULE)) {
        ++avc.probes;
        if(avc.missing) return FR_NO_FILE;
        *info=(FILINFO){.fsize=sizeof(avc_module)-(size_t)avc.stale};
        return FR_OK;
    }
#endif
    assert(!strcmp(path,"0:/KUI") || !strcmp(path,"0:/KUI/media") || !strcmp(path,KUI_DOWNLOADED_COVERS));
    info->fattrib=AM_DIR;return FR_OK;
}
FRESULT f_mkdir(const TCHAR *path) { (void)path;assert(0);return FR_DENIED; }
FRESULT f_open(FIL *f,const TCHAR *path,BYTE mode) {
    memset(f,0,sizeof(*f));
    if(probe.on) return probe_open(f,path,mode);
#if KUI_AVC_HOST_TEST
    if(!strcmp(path,AVC_MODULE)) {
        ++avc.probes;
        assert(mode==FA_READ && !test.saved_handle);
        if(avc.missing) return FR_NO_FILE;
        test.saved_handle=f;test.read_pixels=avc_module;
        f->obj.objsize=sizeof(avc_module)-(size_t)avc.stale;
        return FR_OK;
    }
#endif
    if(strstr(path,".kpr")) {
        assert(mode==FA_READ);
        if(!test.checkpoint_size || strcmp(test.checkpoint,path)) return FR_NO_FILE;
        test.saved_handle=f;test.read_pixels=test.checkpoint_file;
        f->obj.objsize=test.checkpoint_size;
        return FR_OK;
    }
    if(!strcmp(path,COVER_REF_TEMP)) {
        assert(mode&FA_CREATE_ALWAYS);test.ref_temp=true;test.ref_handle=f;return FR_OK;
    }
    if(!strcmp(path,TEMP)) {
        if(mode==FA_READ) {
            assert(test.temp);
            f->obj.objsize=test.length;
            if(test.corrupt_readback) test.buffer[test.length-1]^=1;
            return FR_OK;
        }
        assert(mode&FA_CREATE_ALWAYS);test.temp=true;test.length=0;return FR_OK;
    }
    if(!strcmp(path,VIDEO)) {
        assert(mode&FA_CREATE_ALWAYS);test.video=true;test.clip_handle=f;test.clip_length=0;return FR_OK;
    }
    if(test.legacy && !strcmp(path,test.legacy_path)) {
        assert(mode==FA_READ);
        memcpy(test.buffer,legacy_header,sizeof(legacy_header));
        memset(test.buffer+sizeof(legacy_header),0x35,KUI_PREVIEW_FRAME_BYTES);
        test.length=f->obj.objsize=sizeof(legacy_header)+KUI_PREVIEW_FRAME_BYTES;
        return FR_OK;
    }
    if(test.saved && !strcmp(path,test.dest)) {
        test.read_pixels=test.saved_file;f->obj.objsize=test.saved_length;
    } else if(test.second_bytes && !strcmp(path,test.second_dest)) {
        test.read_pixels=test.second_file;f->obj.objsize=test.second_bytes;
    } else return FR_NO_FILE;
    assert(mode==FA_READ);test.saved_handle=f;return FR_OK;
}
FRESULT kui_games_open_compact_target(FIL *f,const char *path,char *direct,size_t cap) {
    const char *actual=path;
    char overlay[KUI_GAMES_FILE_CAP];
    strcpy(overlay,path);overlay[strlen(overlay)-1]='u';
    for(unsigned i=0;i<test.refs;i++) {
        if(!strcmp(test.ref_paths[i],path)) actual=test.targets[i];
        if(!strcmp(test.ref_paths[i],overlay)) { actual=test.targets[i];break; }
    }
    assert(strlen(actual)<cap);
    strcpy(direct,actual);
    return f_open(f,actual,FA_READ);
}
FRESULT kui_games_open_compact_direct(FIL *f,const char *path) { return f_open(f,path,FA_READ); }
bool kui_games_publish_cover(const char *staged,const char *final,kui_cancel_fn stop) {
    return !stop() && f_rename(staged,final)==FR_OK;
}
FRESULT f_read(FIL *f,void *out,UINT n,UINT *got) {
    if(test.validation_io_error && test.temp) {
        f->err=FR_DISK_ERR;*got=0;return FR_DISK_ERR;
    }
    if(f==test.saved_handle) {
        if(test.short_cache_read && n) --n;
        if(n>f_size(f)-f->fptr)n=(UINT)(f_size(f)-f->fptr);
        memcpy(out,test.read_pixels+f->fptr,n);f->fptr+=n;*got=n;return FR_OK;
    }
    bool clip=f==test.clip_handle;
    size_t size=clip?test.clip_length:test.length;
    assert(f->fptr<=size);
    if(n>size-f->fptr)n=(UINT)(size-f->fptr);
    memcpy(out,(clip?test.clip:test.buffer)+f->fptr,n);f->fptr+=n;*got=n;return FR_OK;
}
FRESULT f_write(FIL *f,const void *data,UINT n,UINT *wrote) {
    if(test.active_request) ++test.sd_writes_in_request;
    if(f==test.ref_handle) {
        assert(test.ref_temp && n==sizeof(test.ref_staging));
        memcpy(test.ref_staging,data,n);*wrote=n;f->obj.objsize=f->fptr=n;return FR_OK;
    }
    bool clip=f==test.clip_handle;
    assert(test.temp && f->fptr+n<=(clip?sizeof(test.clip):sizeof(test.buffer)));
    if(test.short_write && n) --n;
    memcpy((clip?test.clip:test.buffer)+f->fptr,data,n);
    f->fptr+=n;
    if(f->obj.objsize<f->fptr)f->obj.objsize=f->fptr;
    if(clip)test.clip_length=f->obj.objsize;else test.length=f->obj.objsize;
    *wrote=n;return FR_OK;
}
FRESULT f_truncate(FIL *f) {
    assert(f!=test.clip_handle && test.temp);
    ++test.truncates;
    if(test.fail_truncate)return FR_DISK_ERR;
    test.length=f->obj.objsize=f->fptr;return FR_OK;
}
FRESULT f_lseek(FIL *f,FSIZE_t at) {assert(at<=f_size(f));f->fptr=at;return FR_OK;}
FRESULT f_sync(FIL *f) {(void)f;return test.dirty?FR_DISK_ERR:FR_OK;}
FRESULT f_close(FIL *f) {
    if(probe.on) {assert(probe.handles);--probe.handles;}
    if(test.close_error && test.temp && f!=test.saved_handle) return FR_DISK_ERR;
    if(f==test.saved_handle)test.saved_handle=NULL;
    if(f==test.ref_handle)test.ref_handle=NULL;
    if(f==test.clip_handle)test.clip_handle=NULL;
    return FR_OK;
}
FRESULT f_rename(const TCHAR *from,const TCHAR *to) {
    if(!strcmp(from,COVER_REF_TEMP)) {
        assert(test.ref_temp);
        if(test.fail_reference) return FR_DISK_ERR;
        assert(test.refs<8 && strlen(to)<sizeof(test.ref_paths[0]));
        strcpy(test.ref_paths[test.refs],to);
        memcpy(test.ref,test.ref_staging,sizeof(test.ref));
        snprintf(test.targets[test.refs++],sizeof(test.targets[0]),KUI_DOWNLOADED_COVERS "/%.32s.kct",test.ref+4);
        test.ref_temp=false;
        return FR_OK;
    }
    if(test.saved && !strcmp(from,test.dest)) {
        assert(!test.temp && strcmp(from,to) && strlen(to)<sizeof(test.dest));
        if(test.race) return FR_EXIST;
        strcpy(test.dest,to);
        return FR_OK;
    }
    assert(test.temp && !strcmp(from,TEMP));if(test.race)return FR_EXIST;
    if(strstr(to,".kpr")) {
        assert(!test.checkpoint_size && strlen(to)<sizeof(test.checkpoint));
        strcpy(test.checkpoint,to);
        memcpy(test.checkpoint_file,test.buffer,test.length);
        test.checkpoint_size=test.length;
        test.temp=false;
        return FR_OK;
    }
    assert(strlen(to)<sizeof(test.dest));
    if(test.saved) {
        assert(!test.second_bytes && strcmp(to,test.dest));
        strcpy(test.second_dest,to);memcpy(test.second_file,test.buffer,test.length);
        test.second_bytes=test.length;test.temp=false;++test.commits;return FR_OK;
    }
    strcpy(test.dest,to);memcpy(test.saved_file,test.buffer,test.length);test.saved_length=test.length;
    ++test.commits;test.saved=true;test.temp=false;return FR_OK;
}
FRESULT f_unlink(const TCHAR *path) {
    if(strstr(path,".kpr")) {
        assert(test.checkpoint_size && !strcmp(path,test.checkpoint));
        test.checkpoint_size=0;return FR_OK;
    }
    if(test.legacy && !strcmp(path,test.legacy_path)) {
        if(test.deny_cleanup) return FR_DENIED;
        test.legacy=false;
    } else if(!strcmp(path,COVER_REF_TEMP)) {assert(test.ref_temp);test.ref_temp=false;}
    else if(!strcmp(path,TEMP)) {assert(test.temp);test.temp=false;}
    else {assert(!strcmp(path,VIDEO) && test.video);test.video=false;}
    return FR_OK;
}
/* A press ends the search before the next walk, at every step of both the
 * plain search and the one through a borrowed clip. Without a press, or with
 * no cancel at all, the same names are tried in the same order. */
static void test_preview_search_stops(void) {
    static const char *const plain[]={PROBE_CLIP "kp2",PROBE_CLIP "kul",PROBE_CLIP "kpv",PROBE_CLIP "kpl"};
    static const char *const borrowed[]={PROBE_CLIP "kp2",PROBE_CLIP "kul",PROBE_CLIP "kpv",
        "0:/KUI/media/" PROBE_TARGET,"0:/KUI/media/" PROBE_TARGET};
    static const uint8_t header[16]={'K','P','V','2',160,0,120,0,10,0,0,0,1,0,0,0};
    reset();
    memcpy(test.saved_file,header,sizeof(header));
    test.saved_length=sizeof(header)+KUI_PREVIEW_FRAME_BYTES;
    _Alignas(uint32_t) uint8_t link[88]="KMS1";
    memcpy(link+4,plain[0]+strlen("0:/KUI/media/"),36);
    memcpy(link+40,PROBE_TARGET,36);
    uint32_t words[3]={(uint32_t)test.saved_length,0x12345678u,0};
    memcpy(link+76,words,8);
    words[2]=kui_crc32_capture(0,link,84);
    memcpy(link+84,words+2,4);
    for(unsigned shared=0;shared<2;shared++) {
        const char *const *names=shared?borrowed:plain;
        unsigned count=shared?5u:4u;
        /* press 0 is no press; count+1 passes no cancel function at all. */
        for(unsigned press=0;press<=count+1u;press++) {
            memset(&probe,0,sizeof(probe));
            probe.on=true;
            probe.link=shared?link:NULL;
            probe.press=press<=count?press:0;
            FIL file;
            struct kui_media_index index;
            FRESULT r=kui_media_open_preview(&file,PROBE_CLIP "kpv",&index,press<=count?probe_cancelled:NULL);
            bool stops=press && press<count;
            assert(probe.walks==(stops?press:count) && !strcmp(probe.last,names[probe.walks-1u]));
            assert(r==(stops?FR_TIMEOUT:shared?FR_OK:FR_NO_FILE));
            if(r==FR_OK) assert(index.version==2 && f_close(&file)==FR_OK);
            assert(!probe.handles);
        }
    }
    memset(&probe,0,sizeof(probe));
    puts("PASS a press stops the preview search before its next folder walk");
}
static struct kui_internet *connect_for_test(void *ctx) {
    static int dummy;
    (void)ctx;assert(test.mounted);
    ++test.connects;
    return (struct kui_internet *)&dummy;
}
static void page_event(void *ctx,enum kui_media_phase phase,uint32_t done,uint32_t total) {
    (void)ctx;
    if(phase==KUI_MEDIA_RECEIVE && test.generator) {
        static const uint32_t expected[]={0,1024,4228655};
        assert(!total && test.prefix_events<3 && done==expected[test.prefix_events]);
        ++test.prefix_events;
    }
#if KUI_AVC_HOST_TEST
    if(phase==KUI_MEDIA_RECEIVE && avc.enabled) {
        assert(total==kui_avc_sources[avc_index].prefix_bytes && done<=total && done>=avc.received);
        avc.received=done;
    }
    if(phase==KUI_MEDIA_CONVERTING && total && avc.enabled) {
        assert(total==100 && done<=total && done>=avc.percent);
        avc.percent=done;
        ++avc.progress;
        if(done && test.cancel_conversion) test.stop=true;
    }
#endif
    if(phase==KUI_MEDIA_MANUAL_RETRY) {
        assert(done==test.offline_page && total==test.pages);
        ++test.retry_messages;
    } else if(phase==KUI_MEDIA_MANUAL_RESUME) {
        assert(done>1 && done<=total && total==test.pages);
        test.resumed_page=done;
    } else if(phase==KUI_MEDIA_MANUAL_COPY) {
        ++test.copies;
        if(test.cancel_copy) test.stop=true;
    } else if(phase==KUI_MEDIA_MANUAL_PDF) ++test.pdf_messages;
}
static enum kui_media_result fetch(enum kui_media_kind kind) {
    struct kui_media_game selected={.entry=&game,.manual_batch=&test.book,.artwork_mode=test.artwork_mode,.provider_responded=true,
        .offline=test.no_connection};
    enum kui_media_result r=kui_media_fetch_internet(&selected,kind,connect_for_test,NULL,cancel,page_event,NULL);
    test.failed_page=selected.failed_page;
    test.used_us=selected.us_manual;
    test.last_reason=selected.reason;
#if KUI_AVC_HOST_TEST
    if(avc.no_memory || avc.limit) {
        assert(selected.avc_peak==3700000 && selected.avc_available==5u*1024*1024);
        assert(selected.avc_denied==(avc.no_memory?KUI_AVC_MEMORY_BYTES:0u));
    } else assert(!selected.avc_peak && !selected.avc_denied && !selected.avc_available);
#endif
    test.removed=selected.previews_removed;
    test.pending_cleanup=selected.preview_cleanup_pending;
    test.provider_responded=selected.provider_responded;
    assert(!test.temp && !test.video && !test.mounted);
    return r;
}
static void mirrored_book(void) {
    reset();
    test.offline_page=2;
    test.pages=3;
    test.has_url=false;
    test.offer_route=test.mirror=true;
}
static void mirror_tests(void) {
    mirrored_book();test.large_first=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.sd_writes_in_request);
    assert(test.direct_calls==1 && test.lookups==1 && test.alternates==2);
    assert(test.saved_length==24+106782+2*sizeof(cover_jpeg) && test.retry_messages==1);

    /* Bad end marker after a flush must roll back only the current page. */
    reset();test.pages=3;test.offline_page=2;test.offer_route=true;test.large_invalid=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.direct_calls==1);
    assert(test.retry_messages==1 && test.truncates==1 && test.saved_length==24+3*sizeof(cover_jpeg));
    for(unsigned i=0;i<3;++i)
        assert(!memcmp(test.saved_file+24+i*sizeof(cover_jpeg),cover_jpeg,sizeof(cover_jpeg)));
    puts("PASS direct route after 106782-byte JPEG and retry after truncated streamed page");

    mirrored_book();
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==1 && test.lookups==1);
    assert(test.alternates==2 && test.retry_messages==1 && !test.truncates);
    assert(test.saved_length==24+3*sizeof(cover_jpeg));
    assert(!memcmp(test.saved_file+24+sizeof(cover_jpeg),cover_jpeg,sizeof(cover_jpeg)));

    /* Also recover a stalled first request that had just followed a redirect. */
    mirrored_book();test.offer_route=false;test.offline_page=1;test.stalls=1;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==1 && test.lookups==1);
    assert(test.alternates==3 && test.retry_messages==1);

    /* A failed or stale metadata hint goes back to the public page. */
    for(unsigned i=0;i<4;i++) {
        mirrored_book();
        if(i==0)test.wrong_pair=true;
        if(i==1)test.moved_pair=true;
        if(i==2)test.lookup_error=KUI_HTTP_MISSING;
        if(i==3)test.lookup_error=KUI_HTTP_IDLE_TIMEOUT;
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==3 && test.lookups==1);
        assert(!test.alternates && test.retry_messages==1);
    }
    /* A stalled mirror or stale server gets one final public request. */
    const enum kui_http_result recover[]={KUI_HTTP_IDLE_TIMEOUT,KUI_HTTP_MISSING,KUI_HTTP_CONNECT_FAILED};
    for(unsigned i=0;i<sizeof(recover)/sizeof(*recover);i++) {
        mirrored_book();test.alternate_error=recover[i];
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==3 && test.lookups==1);
        assert(test.alternates==1 && test.retry_messages==2);
        assert(test.saved_length==24+3*sizeof(cover_jpeg));
    }
    mirrored_book();test.wrong_leaf=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==3 && test.lookups==1);
    assert(test.alternates==1 && test.retry_messages==2 && test.requested[2]==1);
    mirrored_book();test.alternate_error=KUI_HTTP_IDLE_TIMEOUT;test.stalls=1;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && test.checkpoint_size);
    assert(test.alternates==1 && test.gets==2 && test.lookups==1 && test.retry_messages==2);

    /* Test rollback when the first attempt wrote through to the file. */
    mirrored_book();test.offer_route=false;test.no_buffer=true;test.stalls=1;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.truncates==1 && test.alternates==1);
    assert(test.saved_length==24+3*sizeof(cover_jpeg));
    mirrored_book();test.offer_route=false;test.no_buffer=true;test.stalls=1;test.fail_truncate=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.lookups && !test.alternates);

    const enum kui_http_result stop[]={KUI_HTTP_STOPPED,KUI_HTTP_LIMITED,KUI_HTTP_ERROR};
    const enum kui_media_result expected[]={KUI_MEDIA_STOPPED,KUI_MEDIA_LIMITED,KUI_MEDIA_CONNECT_FAILED};
    for(unsigned i=0;i<3;i++) for(unsigned j=0;j<2;j++) {
        mirrored_book();
        if(j)test.alternate_error=stop[i];
        else test.lookup_error=stop[i];
        assert(fetch(KUI_MEDIA_MANUAL)==expected[i] && test.gets==1 && test.lookups==1);
        assert(test.alternates==j && !test.saved);
    }
    puts("PASS authenticated server pair, first-page and direct stalls, card rollback, fallback and retry limits");
}
/* A site that refuses one file, a dropped connection, TLS and DNS all end
 * as KUI_HTTP_ERROR, with or without bytes in the staged file. The scan must
 * not confuse them with a card that fails or fills up during the same GET. */
static void failed_transfers(void) {
    for(unsigned k=0;k<4;k++) {
        enum kui_media_kind kind=k==3?KUI_MEDIA_MANUAL:(enum kui_media_kind)k;
        for(unsigned card=0;card<3;card++) {
            reset();
            test.pages=k==3?3:0; /* The last pass reads a book page by page. */
            test.alternate_clips=true;
            test.response=card?KUI_HTTP_OK:KUI_HTTP_ERROR;
            test.short_write=card==1;
            test.dirty=card==2;
            enum kui_media_result expected=card?KUI_MEDIA_ERROR:KUI_MEDIA_CONNECT_FAILED;
            assert(fetch(kind)==expected && !test.saved && !test.temp && !test.video);
            assert(card || test.gets==1); /* No second source, page retry or PDF. */
            assert(!test.commits && !test.checkpoint_size);
        }
        /* Both at once: the card still wins. */
        reset();test.pages=k==3?3:0;test.response=KUI_HTTP_ERROR;test.close_error=true;
        assert(fetch(kind)==KUI_MEDIA_ERROR && !test.saved);
    }
    puts("PASS one refused, dropped or unreachable file is a connection failure, a failed or full card is not");
}
static void interrupted_book(void) {
    reset();test.pages=3;test.offline_page=2;test.stalls=2;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && test.failed_page==2);
    assert(!test.saved && test.gets==3 && test.retry_messages==1);
    assert(test.checkpoint_size==24+sizeof(cover_jpeg)+68);
    assert(!memcmp(test.checkpoint_file,"KPR1\3\0\1\0",8));
    assert(!memcmp(test.checkpoint_file+24,cover_jpeg,sizeof(cover_jpeg)));
}
static void checkpoint_tests(void) {
    interrupted_book();
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.resumed_page==2);
    assert(!test.checkpoint_size && test.gets==5 && test.requested[1]==1);
    assert(!memcmp(test.saved_file,"KDM1\3\0\0\0",8));
    assert(test.saved_length==24+3*sizeof(cover_jpeg));
    assert(!memcmp(test.saved_file+24,cover_jpeg,sizeof(cover_jpeg)));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==5);

    reset();test.pages=13;test.fail_page=11;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING && test.checkpoint_size && !test.saved);
    assert(test.gets==11 && test.failed_page==11 && test.last_reason==KUI_MEDIA_REASON_PROVIDER_MISSING);
    test.fail_page=0;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.resumed_page==11);
    assert(!test.checkpoint_size && test.gets==14 && test.requested[10]==1 && test.requested[11]==2);

    /* The original is useful offline and must survive a later upgrade. */
    reset();test.pages=3;test.offline_page=2;test.stalls=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.gets==4 && test.checkpoint_size);
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==6 && test.resumed_page==2);
    assert(test.saved_length==sizeof(pdf)-1 && !memcmp(test.saved_file,pdf,sizeof(pdf)-1));
    assert(!test.checkpoint_size && !memcmp(test.second_file,"KDM1",4));
    reset();test.pages=3;test.offline_page=2;test.stalls=2;test.corrupt_pdf=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING && test.gets==4 && !test.saved && test.checkpoint_size);
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==6 && test.resumed_page==2);
    assert(!test.checkpoint_size && !memcmp(test.saved_file,"KDM1",4));
    interrupted_book();test.bad_pages=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING && !test.saved && test.checkpoint_size);
    test.bad_pages=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.requested[1]==1 && !test.checkpoint_size);

    /* Progress is monotonic. Do not include a partial streamed page,
     * even when a single page exceeded the network buffer. */
    reset();test.pages=9;test.has_url=false;test.offline_page=3;test.stalls=2;
    test.oversized=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && test.truncates==2);
    assert(test.checkpoint_size==48+2*sizeof(cover_jpeg)+68);
    test.oversized=false;test.offline_page=7;test.stalls=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && test.resumed_page==3);
    assert(test.checkpoint_size==48+6*sizeof(cover_jpeg)+68);
    test.stalls=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && test.resumed_page==7);
    assert(test.checkpoint_size==48+6*sizeof(cover_jpeg)+68);
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && !test.checkpoint_size);
    assert(test.requested[1]==1 && test.requested[3]==3 && test.requested[6]==1);
    assert(test.requested[7]==5 && test.requested[8]==1 && test.requested[9]==1);

    reset();test.pages=3;test.offline_page=2;test.stalls=1;test.cancel_retry=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_STOPPED && !test.saved && test.checkpoint_size);
    test.stop=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==4 && test.resumed_page==2);
    reset();test.pages=3;test.limit_page=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_LIMITED && !test.saved && test.checkpoint_size);
    test.limit_page=0;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==4 && test.resumed_page==2);

    /* Never publish, delete or replace a mismatched or damaged file.
     * In particular a hash match is not enough to identify the item. */
    for(unsigned i=0;i<7;i++) {
        interrupted_book();
        size_t n=test.checkpoint_size;
        switch(i) {
            case 0: test.checkpoint_file[n-1]^=1;break;
            case 1: test.checkpoint_file[24]=0;break;
            case 2: test.checkpoint_file[8]=0;break;
            case 3: test.checkpoint_file[n-68]='B';break;
            case 4: test.pages=4;break;
            case 5: --test.checkpoint_size;break;
            case 6: test.different_book=true;break;
        }
        if(i>=1 && i<=3) {
            /* A valid CRC alone cannot prove the envelope, offsets or item. */
            uint8_t *file=test.checkpoint_file;
            uint32_t crc=kui_crc32_capture(0,file+24,n-68-24);
            crc=kui_crc32_capture(kui_crc32_capture(crc,file,24),file+n-68,64);
            for(unsigned j=0;j<4;j++)file[n-4+j]=(uint8_t)(crc>>(8*j));
        }
        n=test.checkpoint_size;
        uint32_t crc=kui_crc32_capture(0,test.checkpoint_file,n);
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && !test.resumed_page);
        assert(test.requested[1]==2 && test.gets==3+test.pages && test.saved);
        assert(test.checkpoint_size==n && kui_crc32_capture(0,test.checkpoint_file,n)==crc);
    }
    interrupted_book();test.short_cache_read=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.saved && test.gets==3 && test.checkpoint_size);
    test.short_cache_read=false;test.validation_io_error=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.saved && test.gets==3 && test.checkpoint_size);
    test.validation_io_error=false;test.no_buffer=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && !test.resumed_page && test.checkpoint_size);
    reset();test.pages=3;test.offline_page=2;test.stalls=1;test.cancel_retry=true;test.close_error=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_STOPPED && !test.saved && !test.checkpoint_size);
    reset();test.pages=3;test.offline_page=2;test.stalls=2;test.dirty=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.saved && !test.checkpoint_size);
    reset();test.pages=3;test.offline_page=1;test.stalls=2;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && !test.saved && !test.checkpoint_size);
    puts("Manual resume: retries, cancellation, PDF preservation, identity, corruption and card errors passed");
}
static void grouped_covers(void) {
    char first_cov[KUI_GAMES_FILE_CAP], extra_cov[KUI_GAMES_FILE_CAP];
    assert(kui_games_media_path(FIRST_DISC,KUI_DOWNLOADED_COVERS,"kct",first_cov,sizeof(first_cov)));
    const char *key=strrchr(first_cov,'/')+1;
    memcpy(game.media_disc1_key,key,32);
    for(unsigned old=0;old<2;++old) {
        reset();
        if(old) {
            strcpy(game.path,FIRST_DISC);
            assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED);
        }
        strcpy(game.path,"/Games/Set/2/disc.gdi");
        assert(fetch(KUI_MEDIA_COVER)==(old ? KUI_MEDIA_EXISTING : KUI_MEDIA_INSTALLED));
        assert(kui_media_file_path(&game,KUI_MEDIA_COVER,extra_cov));
        assert(!strcmp(first_cov,test.dest) && test.refs==1 && !strcmp(test.ref_paths[0],extra_cov));
        assert(!memcmp(test.ref,"KCL1",4) && !memcmp(test.ref+4,key,32));
        strcpy(game.path,FIRST_DISC);
        assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING);
        strcpy(game.path,"/Games/Set/3/disc.gdi");
        assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING);
        assert(test.refs==2 && test.commits==1 && test.connects==1 && test.gets==1);
    }
    reset();test.different=true;
    strcpy(game.path,"/Games/Set/2/disc.gdi");
    test.fail_reference=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_ERROR && test.refs==0 && test.commits==1);
    assert(strcmp(first_cov,test.dest));
    test.fail_reference=false;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING);
    strcpy(game.path,"/Games/Set/3/disc.gdi");
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING);
    assert(test.refs==2 && test.gets==1 && !memcmp(test.ref+4,strrchr(test.dest,'/')+1,32));
    test.saved_file[1000]^=1;
    strcpy(game.path,"/Games/Set/4/disc.gdi");
    test.response=KUI_HTTP_CONNECT_FAILED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && test.refs==2 && test.gets==2);
    assert(test.saved_file[0]=='K' && test.commits==1);
    for(unsigned order=0;order<2;order++) {
        reset();test.different=true;
        strcpy(game.path,order?FIRST_DISC:"/Games/Set/2/disc.gdi");
        assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED);
        strcpy(game.path,order?"/Games/Set/2/disc.gdi":FIRST_DISC);
        assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED);
        assert(test.commits==1 && test.gets==2 && !test.second_bytes && test.refs>=2);
        strcpy(game.path,"/Games/Set/3/disc.gdi");
        assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.gets==2);
        for(unsigned i=0;i<test.refs;i++) assert(!strcmp(test.targets[i],test.dest));
    }
    reset();test.different=true;test.different_pixels=true;
    strcpy(game.path,"/Games/Set/2/disc.gdi");
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED);
    strcpy(game.path,FIRST_DISC);
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.commits==2 && test.gets==2);
    assert(test.second_bytes==test.saved_length && memcmp(test.saved_file,test.second_file,test.second_bytes));
    assert(test.refs==1 && !strcmp(test.targets[0],test.dest) && !strcmp(first_cov,test.second_dest));
    game.media_disc1_key[0]=0;
    strcpy(game.path,"/Games/Example/disc.gdi");
}
static void grouped_previews(void) {
    char shared[KUI_GAMES_FILE_CAP], third[KUI_GAMES_FILE_CAP];
    for(unsigned damaged=0;damaged<2;++damaged) {
        reset();
        /* Old per-disc files predate shared keys. Disc 2 has a bad or
         * superseded copy, Disc 3 has a current one. */
        strcpy(game.path,"/Games/Set/3/disc.gdi");
        assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,third));
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && !strcmp(test.dest,third));
        strcpy(game.path,"/Games/Set/2/disc.gdi");
        if(damaged) {
            assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.second_dest));
            test.second_bytes=8;
        } else {
            assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.legacy_path));
            test.legacy=true;
        }
        strcpy(game.path,FIRST_DISC);
        assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,shared));
        memcpy(game.media_disc1_key,strrchr(shared,'/')+1,32);
        test.race=true;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && !strcmp(test.dest,third) && !test.removed);
        test.race=false;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && !strcmp(test.dest,shared));
        assert(test.gets==1 && test.connects==1 && test.commits==1);
        if(damaged) assert(test.second_bytes==8 && !test.removed);
        else assert(test.removed==1 && !test.legacy);
        game.media_disc1_key[0]=0;
    }
    strcpy(game.path,"/Games/Example/disc.gdi");
}
static void screenshot_preview(void) {
    reset(); test.has_url=false; test.still=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.gets==1 && test.commits==1);
    assert(test.saved_length==KUI_PREVIEW_HEADER_BYTES+KUI_PREVIEW_FRAME_BYTES);
    assert(!memcmp(test.saved_file,legacy_header,sizeof(legacy_header)));
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==1 && test.connects==1);
    /* A real movie takes priority the moment a source is indexed. The
     * previous still stays usable until the staged upgrade is durable. */
    test.has_url=true; test.legacy=true; test.saved=false;
    strcpy(test.legacy_path,test.dest);
    test.dirty=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && test.legacy && !test.saved);
    test.dirty=false; test.preview_requests=0;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && !test.legacy && test.removed==1);
    assert(!memcmp(test.saved_file,"KPV2",4));
    reset(); test.has_url=false; test.still=true; test.corrupt_png=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && !test.saved);
    test.corrupt_png=false; test.fail_truncate=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && !test.saved);
    test.fail_truncate=false; test.response=KUI_HTTP_STOPPED;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_STOPPED && !test.saved);
}
static void refresh_covers(void) {
    reset();test.offers_validator=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.commits==1 && test.bodies==1);
    assert(test.provider_responded);
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.bodies==1);
    assert(!test.provider_responded);
    test.artwork_mode=KUI_ART_CHECK;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.conditional==1 && test.bodies==1);
    assert(test.provider_responded);
    test.artwork_mode=KUI_ART_REDOWNLOAD;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.conditional==1 && test.bodies==2 && test.commits==1);
    assert(test.provider_responded);
    test.artwork_mode=KUI_ART_CHECK;
    test.new_pixels=true;
    test.response=KUI_HTTP_ERROR;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && !test.second_bytes && test.refs==0);
    test.response=KUI_HTTP_OK;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.commits==2 && test.refs==1);
    assert(test.second_bytes==test.saved_length && memcmp(test.second_file,test.saved_file,test.saved_length));
    assert(test.ref_paths[0][strlen(test.ref_paths[0])-1]=='u' && !strcmp(test.targets[0],test.second_dest));
    unsigned bodies=test.bodies;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.bodies==bodies);
    test.owner_cover=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_OWNER && test.bodies==bodies);
}
static void shared_books(void) {
    for(unsigned mode=0;mode<9;++mode) {
        reset();test.pages=3;
        strcpy(game.path,"/Games/Book A/disc.gdi");
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.book.item && test.gets==3);
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && !test.copies);
        strcpy(game.path,"/Games/Book B/disc.gdi");
        test.us_book=true;
        enum kui_media_result expected=KUI_MEDIA_INSTALLED;
        if(mode==1) test.different_book=true;
        if(mode==2) test.saved_file[80]^=1;
        if(mode==3) test.pages=2;
        if(mode==4) {test.cancel_copy=true;expected=KUI_MEDIA_STOPPED;}
        if(mode==5) {test.short_write=true;expected=KUI_MEDIA_ERROR;}
        if(mode==6) {test.race=true;expected=KUI_MEDIA_ERROR;}
        if(mode==7) {test.short_cache_read=true;expected=KUI_MEDIA_ERROR;}
        if(mode==8) {test.dirty=true;expected=KUI_MEDIA_ERROR;}
        assert(fetch(KUI_MEDIA_MANUAL)==expected);
        if(mode>=4) {
            assert(!test.second_bytes && test.commits==1 && test.gets==3);
        } else {
            assert(test.second_bytes && test.commits==2 && test.used_us);
            assert(test.gets==(mode?3+test.pages:3) && test.connects==(mode?2u:1u));
            if(mode==0) {
                assert(test.copies==1 && test.second_bytes==test.saved_length && !test.provider_responded);
                assert(!memcmp(test.saved_file,test.second_file,test.saved_length));
            } else if(mode==2) {
                assert(test.copies==1 && test.second_file[80]!=test.saved_file[80]);
            } else assert(!test.copies);
        }
    }
    strcpy(game.path,"/Games/Example/disc.gdi");
    reset();
    puts("Manual sharing: exact item, copy integrity, different edition, cancellation and storage failures passed");
}
static void check_loose_bins(void) {
    strcpy(game.path,"/Games/Example/test17.BiN");
    for(enum kui_media_kind k=KUI_MEDIA_COVER;k<=KUI_MEDIA_PREVIEW;k++) {
        for(unsigned pass=0;pass<8;pass++) {
            reset();
            test.fail_identity=true;
            test.descriptor=pass!=2;
            test.cue=pass==1;
            test.hide_leaf=pass==3;
            test.partial_folder=pass==4;
            test.cancel_folder=pass==5;
            game.disc=pass==6;
            if(pass==7) strcpy(game.media_disc1_key,"0123456789abcdef0123456789abcdef");
            enum kui_media_result result=fetch(k);
            assert(result==(pass==5?KUI_MEDIA_STOPPED:KUI_MEDIA_UNIDENTIFIED));
            if(pass!=5)assert(test.last_reason==(pass<2?KUI_MEDIA_REASON_LOOSE_BIN:KUI_MEDIA_REASON_DISC_ID));
            assert(test.folder_visits==(pass<6?1u:0u) && !test.gets && !test.connects && !test.commits);
            game.disc=0;game.media_disc1_key[0]=0;
        }
    }
    reset();test.descriptor=true;test.pages=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==2 && !test.folder_visits);
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==2 && !test.folder_visits);
    reset();test.descriptor=true;test.has_url=false;test.no_release=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_UNIDENTIFIED && test.last_reason==KUI_MEDIA_REASON_NO_RELEASE);
    assert(!test.folder_visits && !test.gets);
    strcpy(game.path,"/Games/Example/disc.gdi");
    reset();
    puts("Loose BIN review: both descriptors, known game, grouped disc, omitted track, cache hit, incomplete walk and cancel passed");
}
#if KUI_AVC_HOST_TEST
int main(int argc,char **argv) {
    assert(argc==3 || argc==4);
    test_avc_download(argv[1],argv[2]);
    if(argc==4) test_avc_extended(argv[3]);
#elif KUI_MONACO_TEST
#include "monaco_manual.inc"
int main(int argc,char **argv) {
    assert(argc==2);
    test_monaco_manual(argv[1]);
#else
int main(void) {
#endif
    test_preview_search_stops();
    mirror_tests();
    checkpoint_tests();
    check_loose_bins();
    shared_books();
    refresh_covers();
    {
        struct kui_artwork_batch checked={0};
        struct kui_games_entry disc={0};
        struct kui_media_game owner={.entry=&disc,.artwork_batch=&checked};
        strcpy(disc.media_disc1_key,"11111111111111111111111111111111");
        assert(!kui_artwork_batch_checked(&owner,"EU front"));
        kui_artwork_batch_remember(&owner,"EU front","first.kct");
        assert(!strcmp(kui_artwork_batch_checked(&owner,"EU front"),"first.kct"));
        assert(!kui_artwork_batch_checked(&owner,"Disc 3 front"));
        kui_artwork_batch_remember(&owner,"Disc 3 front","third.kct");
        assert(!strcmp(kui_artwork_batch_checked(&owner,"Disc 3 front"),"third.kct"));
        strcpy(disc.media_disc1_key,"22222222222222222222222222222222");
        assert(!kui_artwork_batch_checked(&owner,"EU front"));
        kui_artwork_batch_remember(&owner,"EU front","other.kct");
        assert(checked.count==1 && !strcmp(kui_artwork_batch_checked(&owner,"EU front"),"other.kct"));
        disc.media_disc1_key[0]=0;
        assert(!kui_artwork_batch_checked(&owner,"EU front"));
    }
    grouped_covers();
    grouped_previews();
    screenshot_preview();
    char path[KUI_GAMES_FILE_CAP];
    /* A caller without a connection: the card is checked, nothing is asked
     * for, and a file that is there or has no source ends as with one. */
    for(enum kui_media_kind k=KUI_MEDIA_COVER;k<=KUI_MEDIA_PREVIEW;++k) {
        reset();test.no_connection=true;
        assert(fetch(k)==KUI_MEDIA_NEEDS_INTERNET && !test.connects && !test.gets && !test.saved && test.identities==1);
        assert(!test.provider_responded && !test.last_reason);
        test.no_release=true;test.has_url=false;assert(fetch(k)==KUI_MEDIA_UNIDENTIFIED && !test.connects);
        bool manual=k==KUI_MEDIA_MANUAL;
        reset();assert(fetch(k)==(manual?KUI_MEDIA_ORIGINAL:KUI_MEDIA_INSTALLED) && test.connects==1);
        test.no_connection=true;
        assert(fetch(k)==(manual?KUI_MEDIA_ORIGINAL_EXISTING:KUI_MEDIA_EXISTING) && test.connects==1);
    }
    reset();assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.commits==1);
    assert(kui_media_file_path(&game,KUI_MEDIA_COVER,path) && !strcmp(path,test.dest));
    assert(test.saved_length==79120 && !memcmp(test.saved_file,"KCT1",4));
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_EXISTING && test.gets==1 && test.connects==1 && test.identities==1);
    for(unsigned from_cover=0;from_cover<2;++from_cover) {
        reset();test.cover_identity=from_cover;test.response=KUI_HTTP_MISSING;
        struct kui_media_game selected={.entry=&game};
        for(enum kui_media_kind k=KUI_MEDIA_COVER;k<=KUI_MEDIA_PREVIEW;++k)
            assert(kui_media_fetch_internet(&selected,k,connect_for_test,NULL,cancel,NULL,NULL)==KUI_MEDIA_MISSING);
        assert(test.identities==(from_cover?0u:1u) && test.gets==3 && !test.temp && !test.video);
    }
    reset();test.small_url=true;test.small_result=KUI_HTTP_MISSING;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.commits==1);
    reset();test.small_url=true;test.small_bad=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.commits==1);
    reset();test.small_url=true;test.small_changed=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.commits==1);
    reset();test.small_url=true;test.small_tiny=true;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.commits==1);
    reset();test.small_url=true;test.small_result=KUI_HTTP_STOPPED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_STOPPED && test.gets==1 && !test.saved);
    reset();test.small_url=true;test.small_result=KUI_HTTP_CONNECT_FAILED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.saved && test.provider_responded);
    reset();test.small_url=true;test.small_result=KUI_HTTP_SERVER_ERROR;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_INSTALLED && test.gets==2 && test.saved && test.provider_responded);
    reset();test.small_url=true;test.small_result=test.response=KUI_HTTP_SERVER_ERROR;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && test.gets==2 && !test.temp && !test.provider_responded);
    reset();test.small_url=true;test.small_result=KUI_HTTP_ERROR;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && test.gets==1 && !test.temp);
    reset();test.small_url=true;test.small_result=test.response=KUI_HTTP_CONNECT_FAILED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && test.gets==2 && !test.saved && !test.temp);
    assert(!test.provider_responded);
    reset();test.small_url=true;test.small_result=KUI_HTTP_MISSING;test.response=KUI_HTTP_CONNECT_FAILED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_CONNECT_FAILED && test.gets==2 && test.provider_responded);
    reset();test.small_url=true;test.small_result=KUI_HTTP_LIMITED;
    assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_LIMITED && test.gets==1 && !test.saved);
    reset();test.owner_cover=true;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_OWNER && !test.connects && !test.identities);
    reset();test.fail_identity=true;assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_UNIDENTIFIED && !test.connects);
    assert(test.last_reason==KUI_MEDIA_REASON_DISC_ID);
    reset();test.has_url=false;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_MISSING && !test.connects);
    assert(test.last_reason==KUI_MEDIA_REASON_NOT_LISTED);
    for(enum kui_media_kind k=KUI_MEDIA_COVER;k<=KUI_MEDIA_PREVIEW;++k) {
        reset();test.has_url=false;test.no_release=true;
        assert(fetch(k)==KUI_MEDIA_UNIDENTIFIED && test.last_reason==KUI_MEDIA_REASON_NO_RELEASE && !test.connects);
        test.no_release=false;
        assert(fetch(k)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_NOT_LISTED && !test.connects);
        assert(!test.provider_responded);
        test.has_url=true;test.response=KUI_HTTP_MISSING;
        assert(fetch(k)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_PROVIDER_MISSING);
        assert(test.provider_responded);
        test.response=KUI_HTTP_TOO_LARGE;
        assert(fetch(k)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_TOO_LARGE);
    }
    reset();test.corrupt_png=true;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_MISSING && !test.saved);
    assert(test.last_reason==KUI_MEDIA_REASON_INVALID_ASSET);
    reset();test.response=KUI_HTTP_STOPPED;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_STOPPED && !test.saved);
    reset();test.short_write=true;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_ERROR && !test.saved);
    reset();test.race=true;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_ERROR && !test.saved);
    reset();test.dirty=true;assert(fetch(KUI_MEDIA_COVER)==KUI_MEDIA_ERROR && !test.saved);
    reset();test.corrupt_pdf=true;assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING && !test.saved);
    reset();assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.saved);
    assert(kui_media_original_path(&game,KUI_MEDIA_MANUAL,path) && !strcmp(path,test.dest));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL_EXISTING && test.gets==1 && test.connects==1);
    reset();test.pages=3;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==3 && !memcmp(test.saved_file,"KDM1\3\0",6));
    assert(kui_media_file_path(&game,KUI_MEDIA_MANUAL,path) && !strcmp(path,test.dest));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==3);
    /* An optional guide is a third location, never a cached manual.
     * Simulate an installed pack using the valid three-page test book. */
    test.pages=0; test.guide_release=true;
    char fallback[KUI_GAMES_FILE_CAP];
    assert(!kui_media_guide_fallback(&game,path,fallback,NULL,cancel));
    assert(kui_games_storage_done(true));
    strcpy(test.dest,"0:/KUI/assets/guides/07228ef4.kdm");
    assert(kui_media_guide_fallback(&game,path,fallback,NULL,cancel));
    assert(kui_games_storage_done(true) && !strcmp(fallback,test.dest));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_GUIDE && test.gets==3 && !test.provider_responded);
    assert(!strcmp(test.dest,"0:/KUI/assets/guides/07228ef4.kdm"));
    test.guide_release=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING);
    test.guide_release=true;
    test.saved_length--;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_INVALID_GUIDE);
    test.saved_length++;
    test.pages=3;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==6);
    assert(!strcmp(test.second_dest,path) && !strcmp(test.dest,"0:/KUI/assets/guides/07228ef4.kdm"));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==6);
    puts("PASS offline guide, local priority, no false match, malformed pack and later official manual");
    reset();test.pages=3;test.fail_page=2;assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.gets==3);
    assert(test.last_reason==KUI_MEDIA_REASON_NONE);
    test.pages=0;test.has_url=false;test.no_release=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL_EXISTING && test.gets==3);
    const enum kui_http_result stale[]={KUI_HTTP_MISSING,KUI_HTTP_SERVER_ERROR,
        KUI_HTTP_CONNECT_FAILED,KUI_HTTP_TOO_LARGE,KUI_HTTP_OK};
    for(unsigned i=0;i<sizeof(stale)/sizeof(stale[0]);i++) {
        reset();test.pages=3;test.offline_page=2;test.offer_route=true;
        test.direct_error=stale[i];test.direct_invalid=stale[i]==KUI_HTTP_OK;
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==3 && test.direct_calls==1);
        assert(test.retry_messages==1 && test.saved_length==24+3*sizeof(cover_jpeg));
        assert(!memcmp(test.saved_file+24+sizeof(cover_jpeg),cover_jpeg,sizeof(cover_jpeg)));
    }
    reset();test.pages=3;test.offer_route=true;test.direct_error=KUI_HTTP_LIMITED;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_LIMITED && !test.saved && test.direct_calls==1 && !test.retry_messages);
    reset();test.pages=3;test.offer_route=true;test.direct_error=KUI_HTTP_ERROR;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && !test.saved && test.direct_calls==1 && !test.retry_messages);
    reset();test.pages=3;test.offer_route=true;test.direct_error=KUI_HTTP_STOPPED;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_STOPPED && !test.saved && test.direct_calls==1 && !test.retry_messages);
    puts("PASS stale page server, invalid JPEG, rate limit, stop and error handling");
    reset();test.pages=2;test.validation_io_error=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && test.gets==2 && !test.pdf_messages && !test.saved);
    reset();test.pages=2;test.bad_pages=true;assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.gets==3);
    reset();test.pages=3;test.offline_page=2;test.page_failures=1;test.us_book=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==4 && test.used_us && !test.failed_page);
    assert(!memcmp(test.saved_file,"KDM1\3\0",6));
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==4 && !test.used_us);
    reset();test.pages=3;test.offline_page=2;test.page_failures=2;test.us_book=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.gets==4 && test.used_us && !test.failed_page);
    reset();test.pages=3;test.offline_page=2;test.page_failures=2;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && !test.saved && test.gets==3 && test.failed_page==2);
    reset();test.pages=3;test.response=KUI_HTTP_CONNECT_FAILED; /* partial page in the mock */
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.saved && test.gets==1 && test.failed_page==1);
    reset();test.pages=3;test.offline_page=2;test.stalls=1;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.gets==4 && !test.truncates);
    assert(test.retry_messages==1 && !test.sd_writes_in_request && !test.pdf_messages);
    assert(test.length==24+3*sizeof(cover_jpeg) && !memcmp(test.saved_file+24+sizeof(cover_jpeg),cover_jpeg,sizeof(cover_jpeg)));
    reset();test.pages=3;test.offline_page=2;test.stalls=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ORIGINAL && test.gets==4 && !test.truncates);
    assert(test.retry_messages==1 && !test.sd_writes_in_request && test.pdf_messages==1);
    for(unsigned low=0;low<2;low++) {
        reset();test.pages=3;test.offline_page=2;test.stalls=1;
        test.oversized=!low;test.no_buffer=low;
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED && test.truncates==1 && test.gets==4);
        assert(test.retry_messages==1 && test.sd_writes_in_request && test.length==24+3*sizeof(cover_jpeg));
        assert(!memcmp(test.saved_file+24+sizeof(cover_jpeg),cover_jpeg,sizeof(cover_jpeg)));
    }
    reset();test.pages=3;test.offline_page=2;test.stalls=2;test.has_url=false;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_CONNECT_FAILED && !test.saved && test.gets==3 && test.failed_page==2);
    reset();test.pages=3;test.offline_page=2;test.stalls=1;test.fail_truncate=true;test.no_buffer=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_ERROR && !test.saved && test.gets==2 && test.truncates==1);
    reset();test.pages=3;test.offline_page=2;test.stalls=1;test.cancel_retry=true;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_STOPPED && !test.saved && test.gets==2 && !test.truncates);
    reset();test.pages=3;test.limit_page=2;
    assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_LIMITED && !test.saved && test.gets==2 && test.failed_page==2);
    reset();test.pages=3;test.response=KUI_HTTP_STOPPED;assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_STOPPED && !test.saved);
    reset();assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && !memcmp(test.saved_file,"KPV2",4));
    /* The mock converter writes KPV2 with zero audio rate: a genuinely
     * silent current clip is already complete in either scope. */
    assert(!test.saved_file[10] && !test.saved_file[11]);
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==1 && test.connects==1);
    reset();
    test.legacy=true;
    assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.legacy_path));
    for(unsigned i=0;i<4;i++) {
        test.response=i==0?KUI_HTTP_MISSING:KUI_HTTP_OK;
        test.dirty=i==1; test.race=i==2; test.cancel_conversion=i==3;
        assert(fetch(KUI_MEDIA_PREVIEW)==(i==0?KUI_MEDIA_MISSING:i==3?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR));
        test.stop=false;
        FIL old;
        struct kui_media_index index;
        assert(!test.saved && kui_media_open_preview(&old,test.legacy_path,&index,NULL)==FR_OK &&
            index.version==1 && f_close(&old)==FR_OK);
    }
    test.cancel_conversion=false;
    test.corrupt_readback=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && !test.saved && test.legacy && !test.removed);
    test.corrupt_readback=false;test.deny_cleanup=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.commits==1 && test.legacy &&
        test.pending_cleanup && !test.removed);
    assert(strstr(test.dest,".kp2") && memcmp(test.saved_file,legacy_header,4));
    FIL preferred;
    struct kui_media_index index;
    assert(kui_media_open_preview(&preferred,test.legacy_path,&index,NULL)==FR_OK &&
        index.version==2 && f_close(&preferred)==FR_OK);
    unsigned completed_gets=test.gets;
    /* Upgrade damage is recoverable while its older sibling still plays.
     * A short read remains an I/O error even if an older copy is present. */
    test.short_cache_read=true;
    assert(kui_media_open_preview(&preferred,test.legacy_path,&index,NULL)==FR_DISK_ERR && !test.saved_handle);
    test.short_cache_read=false;
    test.saved_file[0]='!';
    assert(kui_media_open_preview(&preferred,test.legacy_path,&index,NULL)==FR_OK &&
        index.version==1 && f_close(&preferred)==FR_OK);
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==completed_gets && test.legacy &&
        !test.removed && test.saved_file[0]=='!');
    test.legacy=false;
    assert(kui_media_open_preview(&preferred,test.legacy_path,&index,NULL)==FR_INVALID_OBJECT && !test.saved_handle);
    test.legacy=true;
    test.saved_file[0]='K';
    test.deny_cleanup=false;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==completed_gets &&
        !test.pending_cleanup && test.removed==1 && !test.legacy);
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==completed_gets && !test.removed);
    reset();test.alternate_clips=true;test.oversize_previews=1;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.preview_requests==2 && test.saved);
    reset();test.alternate_clips=true;test.oversize_previews=1;test.missing_previews=2;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_TOO_LARGE &&
           test.preview_requests==3 && !test.saved && !test.temp);
    reset();test.alternate_clips=true;test.missing_previews=2;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.preview_requests==3 && test.connects==1);
    reset();test.alternate_clips=true;test.has_url=false;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.preview_requests==1);
    reset();test.alternate_clips=true;test.has_url=false;test.runabout=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.preview_requests==1);
    reset();test.alternate_clips=true;test.has_url=false;test.generator=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.prefix_events==3);
    reset();test.alternate_clips=true;test.missing_previews=3;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_PROVIDER_MISSING &&
           test.preview_requests==3 && !test.saved);
    reset();test.alternate_clips=true;test.response=KUI_HTTP_CONNECT_FAILED;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_CONNECT_FAILED && test.preview_requests==1);
    reset();test.alternate_clips=true;test.response=KUI_HTTP_LIMITED;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_LIMITED && test.preview_requests==1);
    reset();test.alternate_clips=true;test.unplayable_requests=1;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && test.preview_requests==2 && test.last_reason==KUI_MEDIA_REASON_NONE);
    reset();test.alternate_clips=true;test.conversion=KUI_CONVERSION_UNPLAYABLE;test.legacy=true;
    assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.legacy_path));
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW &&
        test.preview_requests==3 && !test.saved && test.legacy && !test.removed);
    reset();test.alternate_clips=true;test.conversion=KUI_CONVERSION_IO_ERROR;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && test.preview_requests==1 && !test.saved);
    /* No memory for this clip says nothing about the card or the next game.
     * A different source would need the same memory, so none is asked. */
    reset();test.alternate_clips=true;test.conversion=KUI_CONVERSION_NO_MEMORY;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_PREVIEW_MEMORY);
    assert(test.preview_requests==1 && !test.saved && !test.temp && !test.video);
    failed_transfers();
    for(unsigned upgrade=0;upgrade<2;upgrade++) {
        reset();
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED);
        if(upgrade) test.dest[strlen(test.dest)-1]='2';
        test.short_cache_read=true;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && test.gets==1 && test.saved && !test.removed);
        test.short_cache_read=false;
        test.saved_file[0]='!';
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW &&
            test.gets==1 && test.saved_file[0]=='!' && !test.removed);
    }
    reset();test.cancel_conversion=true;assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_STOPPED && !test.saved);
    puts("PASS direct media install, indexed page assembly, PDF fallback, preview conversion, cancellation and SD failures");
}
