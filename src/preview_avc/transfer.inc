/* SPDX-License-Identifier: GPL-3.0-only */
/* Included only in a GUI paired with a specific SH-4 decoder. The card file
 * is optional. Ordinary Ogg scans do not open it or reserve its memory. */
#include "module.h"
#include "avc_verified.h"
#include "../core/worker_scratch.h"
#include "../dreamcast/platform.h"
#if !KUI_AVC_HOST_TEST
#include <arch/cache.h>
#endif

#define AVC_PATH "0:/KUI/assets/preview.kav"
#define AVC_OUTPUT (KUI_PREVIEW_HEADER_BYTES + KUI_PREVIEW_FRAMES_MAX * \
                    (KUI_PREVIEW_FRAME_BYTES + 2u*KUI_PREVIEW_AUDIO_SAMPLES_PER_FRAME))

/* Authenticate the exact provider bytes before interpreting the packet
 * offsets. Also check each SD block when fetching it for either pass. */
static bool avc_store(void *ctx,const void *data,size_t n) {
    struct avc_job *j=ctx;
    if(n>j->size-j->filled || !write_data(&j->source,data,n)) return false;
    kui_sha256_update(&j->hash,data,n);
    const uint8_t *p=data;
    while(n) {
        unsigned i=j->filled/AVC_CACHE;
        unsigned part=AVC_CACHE-j->filled%AVC_CACHE;
        if(part>n) part=n;
        j->blocks[i]=kui_crc32_capture(j->blocks[i],p,part);
        n-=part; p+=part; j->filled+=part;
    }
    return true;
}
static bool avc_complete(void *ctx) {
    struct avc_job *j=ctx;
    return j->filled==j->size;
}
static void avc_received(void *ctx,uint32_t done,uint32_t total) {
    struct avc_job *j=ctx;
    (void)total;
    received(j->transfer,done>j->size?j->size:done,j->size);
}
static int avc_read(void *ctx,uint32_t offset,void *data,uint32_t n) {
    struct avc_job *j=ctx;
    if(offset>=j->size || n>j->size-offset || stopped(j->transfer->cancel)) return 0;
    uint8_t *out=data;
    while(n) {
        unsigned block=offset/AVC_CACHE, at=offset%AVC_CACHE;
        if(j->cached!=block) {
            uint32_t pos=block*AVC_CACHE, bytes=j->size-pos;
            if(bytes>AVC_CACHE) bytes=AVC_CACHE;
            if((f_tell(&j->source)!=pos && f_lseek(&j->source,pos)!=FR_OK) ||
               !read_prefix_bytes(&j->source,j->cache,bytes) ||
               kui_crc32_capture(0,j->cache,bytes)!=j->blocks[block]) {
                j->io_error=true;
                return 0;
            }
            j->cached=block;
        }
        unsigned part=AVC_CACHE-at;
        if(part>n) part=n;
        memcpy(out,j->cache+at,part);
        n-=part; out+=part; offset+=part;
    }
    return 1;
}
static int avc_write(void *ctx,const void *data,uint32_t n) {
    struct avc_job *j=ctx;
    if(!n || n>AVC_OUTPUT-j->written || stopped(j->transfer->cancel)) return 0;
    if(!j->written) {
        if(n!=sizeof(j->header)) return 0;
        memcpy(j->header,data,n);
    } else j->crc=kui_crc32_capture(j->crc,data,n);
    if(!write_data(j->dest,data,n)) {
        j->io_error=true;
        return 0;
    }
    j->written+=n;
    return 1;
}
static int avc_progress(void *ctx,unsigned done,unsigned total) {
    struct avc_job *j=ctx;
    struct transfer *t=j->transfer;
    if(done!=j->percent && t->progress) {
        t->progress(t->ctx,KUI_MEDIA_CONVERTING,done,total);
        j->percent=done;
    }
    return !stopped(t->cancel);
}

/* The first part of the image buffer holds the directory only until the
 * decoder is loaded. Its selected page stays above the decoder's BSS
 * throughout conversion. No packet data survives as a pointer between jobs. */
#define AVC_PAGE (kui_worker_scratch.avc.image + KUI_AVC_MEMORY_BYTES)
#define AVC_PAGES_AT (KUI_AVC_CODE_BYTES + KUI_AVC_DIRECTORY_BYTES)
_Static_assert(KUI_AVC_MEMORY_BYTES + KUI_AVC_PAGE_MAX <= sizeof(kui_worker_scratch.avc.image) &&
               KUI_AVC_CODE_BYTES <= KUI_AVC_MEMORY_BYTES &&
               KUI_AVC_DIRECTORY_BYTES <= KUI_AVC_MEMORY_BYTES &&
               KUI_AVC_DIRECTORY_BYTES % 40u == 0 && AVC_PAGES_AT < KUI_AVC_IMAGE_BYTES,
               "Review AVC module memory budget");

static bool avc_verified(struct transfer *t,FIL *f,uint8_t *dst,unsigned bytes,const uint8_t *pin) {
    struct kui_sha256 hash;
    kui_sha256_init(&hash);
    while(bytes) {
        unsigned n=bytes>AVC_CACHE?AVC_CACHE:bytes;
        if(stopped(t->cancel) || !read_prefix_bytes(f,dst,n)) return false;
        kui_sha256_update(&hash,dst,n);
        bytes-=n;
        dst+=n;
    }
    uint8_t digest[32];
    kui_sha256_digest(&hash,digest);
    return !memcmp(digest,pin,sizeof(digest));
}

/* Authenticate the directory before using offsets, then authenticate the
 * selected page before using its URL, input hash or decoder configuration. */
static bool avc_prepare(struct transfer *t,unsigned index,struct kui_avc_clip *clip) {
    FIL f;
    if(index>=KUI_AVC_DIRECTORY_BYTES/40u || f_open(&f,AVC_PATH,FA_READ)!=FR_OK) return false;
    uint8_t *dir=kui_worker_scratch.avc.image;
    bool ok=f_size(&f)==KUI_AVC_IMAGE_BYTES && f_lseek(&f,KUI_AVC_CODE_BYTES)==FR_OK &&
            avc_verified(t,&f,dir,KUI_AVC_DIRECTORY_BYTES,kui_avc_directory_digest);
    if(ok) {
        const uint8_t *row=dir+index*40u;
        uint32_t off,n;
        memcpy(&off,row,4);
        memcpy(&n,row+4,4);
        ok=n<=KUI_AVC_PAGE_MAX && off<=KUI_AVC_IMAGE_BYTES-AVC_PAGES_AT &&
           n<=KUI_AVC_IMAGE_BYTES-AVC_PAGES_AT-off && f_lseek(&f,AVC_PAGES_AT+off)==FR_OK &&
           avc_verified(t,&f,AVC_PAGE,n,row+8);
        const char *url=ok?kui_avc_unpack(clip,AVC_PAGE,n):NULL;
        ok=url && strlen(url)<sizeof(t->url) && clip->prefix_bytes && clip->prefix_bytes<=AVC_MAX;
        if(ok) strcpy(t->url,url);
    }
    /* One bank open verifies the entire managed asset. Reuse this handle
     * for the executable and reject a mismatched GUI before the GET.
     * Its bytes can now replace the directory in the single worker's
     * image buffer. The selected page above the BSS stays intact. */
    if(ok) ok=f_lseek(&f,0)==FR_OK &&
              avc_verified(t,&f,dir,KUI_AVC_CODE_BYTES,kui_avc_digest);
    return f_close(&f)==FR_OK && ok;
}

/* Recheck the staged bytes after network I/O before using any offsets. */
static bool avc_load(uint8_t *image) {
    struct kui_sha256 hash;
    uint8_t digest[32];
    kui_sha256_init(&hash);
    kui_sha256_update(&hash,image,KUI_AVC_CODE_BYTES);
    kui_sha256_digest(&hash,digest);
    if(memcmp(digest,kui_avc_digest,sizeof(digest))) return false;
    uint32_t head[4];
    memcpy(head,image,sizeof(head));
    uint32_t size=head[1], count=head[3];
    if(head[0]!=UINT32_C(0x3141564b) || head[2]!=KUI_AVC_MEMORY_BYTES ||
       size<4 || size%4 || size>KUI_AVC_MEMORY_BYTES || size>KUI_AVC_CODE_BYTES-16 ||
       count!=(KUI_AVC_CODE_BYTES-size-16)/4) return false;
    memmove(image,image+16,size);
    for(unsigned i=0;i<count;i++) {
        uint32_t pos,word;
        memcpy(&pos,image+16+size+i*4,4);
        if(pos%4 || pos>size-4) return false;
        memcpy(&word,image+pos,4);
        if(word>KUI_AVC_MEMORY_BYTES) return false;
        word+=(uint32_t)(uintptr_t)image;
        memcpy(image+pos,&word,4);
    }
    memset(image+size,0,KUI_AVC_MEMORY_BYTES-size);
#if !KUI_AVC_HOST_TEST
    /* KOS masks interrupts during each cache sync. Keep intervals short. */
    for(unsigned offset=0;offset<size;offset+=4096) {
        unsigned n=size-offset;
        arch_icache_sync_range((uintptr_t)(image+offset),n<4096?n:4096);
    }
#endif
    return true;
}

/* The module's allocation callback has no context argument. Its only
 * caller is the worker running this job. A zero denial on exhaustion
 * means the module refused the allocation before calling us. */
static void *avc_alloc(uint32_t n) {
    void *p=malloc(n);
    struct avc_job *j=&kui_worker_scratch.avc.job;
    if(!p && !j->denied) j->denied=n;
    return p;
}
static enum kui_media_result avc_convert(struct avc_job *j,unsigned index,uint32_t *crc,
                                         const struct kui_avc_clip *clip,
                                         struct kui_media_game *game) {
    struct transfer *t=j->transfer;
    struct kui_avc_host h={.io={j,avc_read,avc_write,avc_progress},.clip=*clip,
                           .allocate=avc_alloc,
                           .release=free,.limit=4352u*1024u};
    j->cached=j->percent=UINT32_MAX;
    if(!avc_progress(j,0,100)) return KUI_MEDIA_STOPPED;
    uint8_t *image=kui_worker_scratch.avc.image;
    if(!avc_load(image))
        return stopped(t->cancel)?KUI_MEDIA_STOPPED:unavailable(t,KUI_MEDIA_REASON_AVC_MODULE);
#if KUI_AVC_HOST_TEST
    extern int kui_avc_test_entry(struct kui_avc_host *,unsigned);
    kui_avc_entry entry=kui_avc_test_entry;
#else
    kui_avc_entry entry;
    _Static_assert(sizeof(entry)==sizeof(image),"SH-4 function pointer");
    memcpy(&entry,&image,sizeof(entry));
#endif
    struct kui_memory_stats memory;
    uint32_t available=kui_memory_snapshot(&memory)?memory.available:0;
    int ok=entry(&h,index);
    if(t->log) t->log("AVC %u: %u peak codec bytes, %u output bytes",
                      index+1,(unsigned)h.peak,(unsigned)j->written);
    if(stopped(t->cancel)) return KUI_MEDIA_STOPPED;
    if(j->io_error) return KUI_MEDIA_ERROR;
    if(h.exhausted) {
        game->avc_peak=h.peak;
        game->avc_denied=j->denied;
        game->avc_available=available;
        return unavailable(t,j->denied?KUI_MEDIA_REASON_AVC_MEMORY:KUI_MEDIA_REASON_AVC_LIMIT);
    }
    if(!ok || j->written!=AVC_OUTPUT) return unavailable(t,KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW);
    *crc=kui_crc32_capture(j->crc,j->header,sizeof(j->header));
    return KUI_MEDIA_INSTALLED;
}
static enum kui_media_result fetch_avc(struct transfer *t,FIL *output,unsigned index,uint32_t *crc,
                                       const struct kui_avc_clip *clip,
                                       struct kui_media_game *game) {
    /* An aborted optical benchmark can retain a DMA destination until
     * power-off. Never touch its storage while the drive is unsafe. */
    if(kui_disc_reset_required() || kui_disc_read_pending(NULL))
        return unavailable(t,KUI_MEDIA_REASON_AVC_BUSY);
    struct avc_job *j=&kui_worker_scratch.avc.job;
    memset(j,0,sizeof(*j));
    j->transfer=t;
    j->size=clip->prefix_bytes;
    j->dest=output;
    if(!j->size || j->size>AVC_MAX ||
       f_open(&j->source,VIDEO_TEMP,FA_READ|FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)
        return KUI_MEDIA_ERROR;
    kui_sha256_init(&j->hash);
    enum kui_media_result r=media_result(t,kui_internet_get_prefix(t->session,t->url,j->size,
                                         avc_store,j,avc_received,j,avc_complete));
    if(r==KUI_MEDIA_INSTALLED) {
        uint8_t digest[32];
        kui_sha256_digest(&j->hash,digest);
        if(j->filled!=j->size || memcmp(digest,AVC_PAGE+KUI_AVC_FIELDS,32))
            r=unavailable(t,KUI_MEDIA_REASON_INVALID_ASSET);
        else if(f_sync(&j->source)!=FR_OK) r=KUI_MEDIA_ERROR;
        else r=avc_convert(j,index,crc,clip,game);
    }
    if(f_close(&j->source)!=FR_OK) r=KUI_MEDIA_ERROR;
    if(f_unlink(VIDEO_TEMP)!=FR_OK) r=KUI_MEDIA_ERROR;
    return r;
}
