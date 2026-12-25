/* SPDX-License-Identifier: GPL-3.0-only */
/* Host-only module checks. Build and run via tests/avc_decode.py. */
#include "api.h"
#include "avc_sources.h"
#include <assert.h>
#include <malloc.h>
#include <libavcodec/avcodec.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void *__real_malloc(size_t);
extern void *__real_calloc(size_t,size_t);
extern void *__real_realloc(void *,size_t);
extern int __real_posix_memalign(void **,size_t,size_t);
extern void __real_free(void *);
static size_t heap, peak;
static void *track(void *p) {
    if(p) heap += malloc_usable_size(p);
    if(heap > peak) peak = heap;
    return p;
}
void *__wrap_malloc(size_t n) { return track(__real_malloc(n)); }
void *__wrap_calloc(size_t n,size_t s) { return track(__real_calloc(n,s)); }
void *__wrap_realloc(void *p,size_t n) {
    size_t old = p ? malloc_usable_size(p) : 0;
    void *newbuf = __real_realloc(p,n);
    if(newbuf || !n) heap -= old;
    return track(newbuf);
}
int __wrap_posix_memalign(void **p,size_t a,size_t n) {
    int rc = __real_posix_memalign(p,a,n);
    if(!rc) track(*p);
    return rc;
}
void __wrap_free(void *p) {
    if(p) heap -= malloc_usable_size(p);
    __real_free(p);
}

/* The reference pass decodes every video picture including unneeded B
 * frames. The normal pass leaves skip_frame to the module. */
static unsigned full, pictures;
extern int __real_avcodec_send_packet(AVCodecContext *,const AVPacket *);
extern int __real_avcodec_receive_frame(AVCodecContext *,AVFrame *);
int __wrap_avcodec_send_packet(AVCodecContext *codec,const AVPacket *pkt) {
    if(full) codec->skip_frame = AVDISCARD_DEFAULT;
    return __real_avcodec_send_packet(codec,pkt);
}
int __wrap_avcodec_receive_frame(AVCodecContext *codec,AVFrame *f) {
    int rc = __real_avcodec_receive_frame(codec,f);
    if(!rc && codec->codec_type==AVMEDIA_TYPE_VIDEO) ++pictures;
    return rc;
}

struct job {
    FILE *source, *dest;
    unsigned limit, bytes, percent, stop, fail_write, fail_read;
};
static int read_packet(void *ctx, uint32_t off, void *dest, uint32_t n) {
    struct job *j = ctx;
    assert(n && off <= j->limit && n <= j->limit-off);
    if(j->fail_read) return 0;
    return !fseek(j->source,off,SEEK_SET) && fread(dest,1,n,j->source)==n;
}
static int write_output(void *ctx, const void *bytes, uint32_t n) {
    struct job *j = ctx;
    if(j->fail_write && j->bytes>=j->fail_write) return 0;
    if(j->dest && fwrite(bytes,1,n,j->dest)!=n) return 0;
    j->bytes += n;
    return 1;
}
static int progress(void *ctx, unsigned done, unsigned total) {
    struct job *j = ctx;
    assert(total==100 && done>=j->percent && done<=total);
    j->percent = done;
    return !j->stop || done<j->stop;
}
int main(int argc,char **argv) {
    assert(argc==4 || argc==5);
    full = !strcmp(argv[3],"reference");
    assert(full || !strcmp(argv[3],"normal"));
    unsigned tested = 0;
    for(unsigned i=0; i<KUI_AVC_SOURCE_COUNT; ++i) {
        const struct kui_avc_source *src = &kui_avc_sources[i];
        if(argc==5 && strcmp(argv[4],src->key)) continue;
        ++tested;
        char path[1024];
        snprintf(path,sizeof(path),"%s/%s.mp4",argv[1],src->key);
        FILE *in = fopen(path,"rb");
        snprintf(path,sizeof(path),"%s/%s.kpv",argv[2],src->key);
        FILE *out = fopen(path,"wb");
        assert(in && out);
        struct job j = {.source=in,.dest=out,.limit=src->prefix_bytes};
        const struct kui_avc_io io = {&j,read_packet,write_output,progress};
        peak = pictures = 0;
        assert(kui_avc_decode(&io,i));
        assert(!heap && peak<=4352u*1024 && j.percent==100 && j.bytes==4160016);
        int closed = fclose(out);
        assert(!closed);
        printf("PASS %s %s prefix=%u pictures=%u output=%u host_heap_peak=%zu\n",
               argv[3],src->key,j.limit,pictures,j.bytes,peak);
        fflush(stdout);
        if(!i && !full) {
            assert(!kui_avc_decode(&io,KUI_AVC_SOURCE_COUNT));
            for(unsigned test=0; test<5; ++test) {
                j = (struct job){.source=in,.limit=src->prefix_bytes};
                if(!test) j.fail_read=1;
                if(test==1) j.fail_write=16;
                if(test==2) j.fail_write=3840016;
                if(test==3) j.stop=4;
                if(test==4) j.stop=92;
                assert(!kui_avc_decode(&io,i) && !heap && j.bytes<4160016);
            }
            puts("PASS bad index, read failure, video/audio write failure, video/audio cancellation and heap release");
        }
        fclose(in);
    }
    assert(tested==(argc==5 ? 1u : KUI_AVC_SOURCE_COUNT));
    return 0;
}
