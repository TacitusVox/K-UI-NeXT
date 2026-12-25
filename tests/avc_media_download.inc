/* SPDX-License-Identifier: GPL-3.0-only */
/* Included only by the host AVC variant of test_media_download.c.
 * Supply the exact module and T2202M MP4 on the command line, followed
 * by the optional directory of additional MP4s. No fixture is embedded.
 * Production code verifies the module and prefix before dispatch.
 * KUI_AVC_HOST_DECODE links the actual decoder in place of the test stub. */
#include "kui/hash.h"
#include "preview_avc/module.h"
#include "preview_avc/avc_sources.h"
#include "core/worker_scratch.h"
#include "dreamcast/platform.h"

#define AVC_MODULE "0:/KUI/assets/preview.kav"
#define AVC_URL kui_avc_urls[avc_index]
#define AVC_OLD_LIMIT (2u * 1024u * 1024u)
static unsigned char avc_module[KUI_AVC_IMAGE_BYTES], avc_prefix[sizeof(test.clip)];
static unsigned avc_index;
static struct {
    bool enabled, damage_image, missing, stale, truncated, no_memory, limit, pending, poisoned, output_error;
    unsigned probes, calls, progress, received, percent, cancel_at, corrupt_at;
} avc;
static enum kui_media_result fetch(enum kui_media_kind kind);
bool kui_disc_reset_required(void) {return avc.poisoned;}
bool kui_disc_read_pending(void *ctx) {(void)ctx;return avc.pending;}
bool kui_memory_snapshot(struct kui_memory_stats *stats) {
    stats->available=5u*1024u*1024u;
    return true;
}

unsigned kui_internet_avc_index(const struct kui_games_disc_identity *id) {
    if(!avc.enabled) return 0;
    assert(id && !strcmp(id->product,"T-1"));
    return avc_index+1;
}

static enum kui_http_result avc_response(uint32_t max,kui_http_write_fn sink,void *ctx,
        kui_http_progress_fn progress,void *progress_ctx,bool (*complete)(void *)) {
    assert(max==kui_avc_sources[avc_index].prefix_bytes && !complete(ctx));
    ++test.gets;
    /* Split across packet and sector boundaries. End at the exact prefix,
     * even though the origin's content length describes the entire MP4. */
    for(unsigned at=0,stop=max-(unsigned)avc.truncated;at<stop;) {
        unsigned n=stop-at>4093?4093:stop-at;
        if(!sink(ctx,avc_prefix+at,n)) return KUI_HTTP_WRITE_FAILED;
        at+=n;
        if(progress) progress(progress_ctx,at,max+1000000u);
        assert(complete(ctx)==(at==max));
        if(avc.cancel_at && at>=avc.cancel_at) {
            test.stop=true;
            return KUI_HTTP_STOPPED;
        }
        if(test.response!=KUI_HTTP_OK) return test.response;
    }
    if(avc.damage_image) kui_worker_scratch.avc.image[200]^=1;
    return KUI_HTTP_OK;
}

int kui_avc_test_entry(struct kui_avc_host *host,unsigned index) {
    assert(avc.enabled && index==avc_index && host->allocate && host->release && host->limit);
    ++avc.calls;
    if(avc.no_memory || avc.limit) {
        if(avc.no_memory) assert(!host->allocate(KUI_AVC_MEMORY_BYTES));
        host->peak=3700000;
        host->exhausted=1;
        return 0;
    }
    const struct kui_avc_io *io=&host->io;
    if(avc.output_error) test.short_write=true;
    if(avc.corrupt_at) {
        assert(avc.corrupt_at<test.clip_length);
        test.clip[avc.corrupt_at]^=1;
    }
    if(test.clip_length>=AVC_OLD_LIMIT+32) {
        /* Cross from the last original CRC block into the extended table. */
        uint8_t probe[64];
        if(!io->read(io->ctx,AVC_OLD_LIMIT-32,probe,sizeof(probe))) return 0;
        assert(!memcmp(probe,avc_prefix+AVC_OLD_LIMIT-32,sizeof(probe)));
        assert(!io->read(io->ctx,test.clip_length-1,probe,2));
    }
#if KUI_AVC_HOST_DECODE
    assert(host->clip.prefix_bytes==kui_avc_sources[index].prefix_bytes);
    return kui_avc_decode_clip(io,&host->clip);
#else
    /* The SH-4 entry is replaced on hosts. Exercise its read, progress
     * and write callbacks with a complete video and PCM16 soundtrack. */
    uint8_t sample[521];
    if(!io->read(io->ctx,32730,sample,sizeof(sample))) return 0;
    assert(!memcmp(avc_prefix+32730,sample,sizeof(sample)));
    assert(io->read(io->ctx,0,sample,sizeof(sample)) && !memcmp(avc_prefix,sample,sizeof(sample)));
    static const uint8_t header[]={'K','P','V','2',160,0,120,0,10,0,128,62,100,0,0,0};
    static const uint8_t pixels[KUI_PREVIEW_FRAME_BYTES]={1};
    static const uint8_t pcm[2*KUI_PREVIEW_AUDIO_SAMPLES_PER_FRAME]={2};
    if(!io->progress(io->ctx,0,100) || !io->write(io->ctx,header,sizeof(header))) return 0;
    for(unsigned i=0;i<KUI_PREVIEW_FRAMES_MAX;++i)
        if(!io->progress(io->ctx,i,100) || !io->write(io->ctx,pixels,sizeof(pixels))) return 0;
    for(unsigned i=0;i<KUI_PREVIEW_FRAMES_MAX;++i)
        if(!io->write(io->ctx,pcm,sizeof(pcm))) return 0;
    return io->progress(io->ctx,100,100);
#endif
}

static void avc_fixture(const char *path,uint8_t *bytes,size_t n,const uint8_t expected[32]) {
    FILE *f=fopen(path,"rb");
    assert(f && fread(bytes,1,n,f)==n && !fclose(f));
    struct kui_sha256 sha;
    uint8_t digest[32];
    kui_sha256_init(&sha);
    kui_sha256_update(&sha,bytes,n);
    kui_sha256_digest(&sha,digest);
    assert(!memcmp(digest,expected,sizeof(digest)));
}

static void avc_select(const char *key,const char *path) {
    for(avc_index=0;avc_index<KUI_AVC_SOURCE_COUNT;avc_index++)
        if(!strcmp(kui_avc_sources[avc_index].key,key)) break;
    assert(avc_index<KUI_AVC_SOURCE_COUNT);
    const struct kui_avc_source *src=&kui_avc_sources[avc_index];
    assert(src->prefix_bytes && src->prefix_bytes<=sizeof(avc_prefix));
    avc_fixture(path,avc_prefix,src->prefix_bytes,src->sha256);
}

static void avc_reset(void) {
    reset();
    memset(&avc,0,sizeof(avc));
    avc.enabled=true;
    test.has_url=false;
}

static void test_avc_download(const char *module,const char *mp4) {
    FILE *f=fopen(module,"rb");
    assert(f && fread(avc_module,1,sizeof(avc_module),f)==sizeof(avc_module) && fgetc(f)==EOF && !fclose(f));
    _Static_assert(KUI_AVC_DIRECTORY_BYTES == KUI_AVC_SOURCE_COUNT*40u,"wrong page count");
    avc_select("T2202M",mp4);
    assert((uintptr_t)kui_worker_scratch.avc.image%64==0);
    assert((uintptr_t)kui_worker_scratch.diagnostics.storage%32==0);
    assert((uintptr_t)kui_worker_scratch.diagnostics.pipe[1]%32==0);
    for(unsigned i=0;i<2;i++) {
        avc_reset();avc.pending=i==0;avc.poisoned=i==1;
        memset(&kui_worker_scratch,0xa7,sizeof(kui_worker_scratch));
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_BUSY);
        assert(!test.gets && !test.saved && !avc.calls);
        const unsigned char *p=(const unsigned char *)&kui_worker_scratch;
        for(size_t j=0;j<sizeof(kui_worker_scratch);++j) assert(p[j]==0xa7);
    }
    for(unsigned i=0;i<3;i++) {
        avc_reset();
        avc.missing=i==0;avc.stale=i==1;
        if(i==2) avc_module[200]^=1;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_MODULE);
        assert(!test.saved && !avc.calls && !test.saved_handle);
        assert(!test.gets && !test.connects);
        if(i==2) avc_module[200]^=1;
    }
    avc_reset();
    avc.damage_image=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_MODULE);
    assert(test.gets==1 && avc.probes==1 && !avc.calls && !test.saved && !test.saved_handle);
    /* Both the directory and the selected page must pass before a GET.
     * Damage to a different page must not prevent this clip installing. */
    for(unsigned i=0;i<3;i++) {
        avc_reset();
        unsigned pos=KUI_AVC_CODE_BYTES+(i?KUI_AVC_DIRECTORY_BYTES:0)+(i==2?KUI_AVC_FIELDS:0);
        avc_module[pos]^=1;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_MODULE);
        assert(!test.gets && !test.connects && !test.saved && !avc.calls && !test.saved_handle);
        avc_module[pos]^=1;
    }
    avc_reset();
    avc_module[sizeof(avc_module)-1]^=1;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED && avc.calls==1 && test.gets==1);
    avc_module[sizeof(avc_module)-1]^=1;
    for(unsigned i=0;i<2;i++) {
        avc_reset();
        avc.truncated=i==0;
        if(i) avc_prefix[65536]^=1;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_INVALID_ASSET);
        assert(test.gets==1 && !test.saved && !avc.calls);
        if(i) avc_prefix[65536]^=1;
    }
    avc_reset();test.response=KUI_HTTP_IDLE_TIMEOUT;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_CONNECT_FAILED && !avc.calls && !test.saved);
    avc_reset();avc.corrupt_at=13;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && avc.calls==1 && !test.saved);
    avc_reset();avc.limit=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_LIMIT);
    assert(avc.calls==1 && !test.saved);
    avc_reset();avc.no_memory=true;
    assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING && test.last_reason==KUI_MEDIA_REASON_AVC_MEMORY);
    assert(avc.calls==1 && !test.saved);
    for(unsigned i=0;i<4;i++) {
        avc_reset();
        test.legacy=i!=3;
        assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.legacy_path));
        test.cancel_conversion=i==0;
        avc.output_error=i==1;
        test.corrupt_readback=i>=2;
        assert(fetch(KUI_MEDIA_PREVIEW)==(i==0?KUI_MEDIA_STOPPED:KUI_MEDIA_ERROR));
        assert(avc.calls==1 && !test.saved && !test.commits && !test.removed && test.legacy==(i!=3));
    }
    for(unsigned i=0;i<2;i++) {
        avc_reset();
        test.legacy=i==1;
        assert(kui_media_file_path(&game,KUI_MEDIA_PREVIEW,test.legacy_path));
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED);
        assert(test.commits==1 && test.saved && !test.legacy && test.removed==i && test.saved_length==4160016);
        assert(test.gets==1 && test.connects==1 && avc.calls==1 && avc.progress>1);
        assert(avc.received==kui_avc_sources[avc_index].prefix_bytes && avc.percent==100);
        assert(avc.probes==1); /* The updater checks the entire asset on each open. */
        unsigned probes=avc.probes;
        avc.missing=true;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING);
        assert(avc.probes==probes && test.gets==1 && test.connects==1 && avc.calls==1);
    }
    memset(&avc,0,sizeof(avc));
    reset();
#if KUI_AVC_HOST_DECODE
    puts("PASS AVC installation with production H.264 and AAC decoders on host");
#endif
    puts("PASS AVC install, verified prefixes, module failures, stop, I/O, readback, KPV1 upgrade and offline reuse");
}

static void test_avc_extended(const char *directory) {
    /* Ducati World crosses 2 MiB and Atsumare has a 91630-byte packet.
     * Cover all input dimensions plus both delayed audio starts. */
    for(unsigned i=0;i<KUI_AVC_SOURCE_COUNT;i++) {
        const char *key=kui_avc_sources[i].key;
        char path[1024];
        int n=snprintf(path,sizeof(path),"%s/%s.mp4",directory,key);
        assert(n>0 && (size_t)n<sizeof(path));
        avc_select(key,path);
        /* A previous diagnostic may leave any pattern in all three buffers. */
        memset(&kui_worker_scratch,0xa0+i,sizeof(kui_worker_scratch));
        unsigned size=kui_avc_sources[avc_index].prefix_bytes;
        if(!strcmp(key,"T8113N")) {
            assert(size>AVC_OLD_LIMIT+4093);
            avc_reset();
            avc.cancel_at=AVC_OLD_LIMIT;
            assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_STOPPED);
            assert(avc.received>=AVC_OLD_LIMIT && avc.received<size && !avc.calls && !test.saved);
            avc_reset();
            avc_prefix[size-1]^=1;
            assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_MISSING);
            assert(test.last_reason==KUI_MEDIA_REASON_INVALID_ASSET && !avc.calls && !test.saved);
            avc_prefix[size-1]^=1;
            avc_reset();
            avc.corrupt_at=AVC_OLD_LIMIT+13;
            assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_ERROR && avc.calls==1 && !test.saved);
        }
        avc_reset();
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_INSTALLED);
        assert(avc.calls==1 && avc.received==size && avc.percent==100);
        assert(test.commits==1 && test.saved && test.saved_length==4160016);
        assert(!memcmp(test.saved_file,"KPV2",4));
        avc.missing=true;
        assert(fetch(KUI_MEDIA_PREVIEW)==KUI_MEDIA_EXISTING && test.gets==1 && avc.calls==1);
    }
    memset(&avc,0,sizeof(avc));
    reset();
    puts("PASS AVC extended prefixes, cancellation, SD integrity, large packets, scaling and offline reuse");
}
