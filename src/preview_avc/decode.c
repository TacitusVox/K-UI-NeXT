/* SPDX-License-Identifier: GPL-3.0-only */
/* Optional, single-worker AVC converter with AAC and MP3 audio. The GUI authenticates the
 * exact source prefix before this module sees any of its bytes. Offsets
 * and decoder headers come from the compiled index, never the network. */
#include "api.h"
#ifndef KUI_AVC_PAGED
#include "avc_packets.h"
#endif
#include <libavcodec/avcodec.h>
#include <libavutil/mem.h>
#include <string.h>

enum {
    WIDTH = 160, HEIGHT = 120, FPS = 10, FRAMES = 100,
    AUDIO_RATE = 16000, BLOCK = AUDIO_RATE/FPS, SAMPLES = FRAMES*BLOCK,
    RING_MASK = 63
};

struct sound {
    float ring[RING_MASK+1];
    int16_t pcm[BLOCK];
    unsigned seen, next, phase;
};
/* Visible dimensions and the nearest centered fit. The 542x360 source
 * uses 242:271 pixels. The other new captures are at or near square. */
static const struct geometry {
    uint16_t width, height;
    uint8_t out_w, out_h;
} sizes[] = {
    {320,240,160,120}, {436,360,145,120}, {480,270,160,90}, {480,360,160,120},
    {512,384,160,120}, {528,360,160,109}, {542,360,160,119}, {636,480,159,120},
    {640,360,160,90}, {640,480,160,120}
};
struct pass {
    const struct kui_avc_io *io;
    const struct kui_avc_clip *clip;
    const struct geometry *size;
    unsigned written;
    union {
        uint16_t image[HEIGHT][WIDTH];
        struct sound audio;
    } *scratch;
};

static unsigned clamp(int n) {
    return n < 0 ? 0u : n > 255 ? 255u : (unsigned)n;
}

static uint16_t rgb565(int l, int u, int v, int hd) {
    l = 298*(l-16)+128;
    u -= 128;
    v -= 128;
    unsigned r = clamp((l + (hd?459:409)*v)>>8);
    unsigned g = clamp((l - (hd?55:100)*u - (hd?136:208)*v)>>8);
    unsigned b = clamp((l + (hd?541:516)*u)>>8);
    return (uint16_t)(((r&248)<<8) | ((g&252)<<3) | (b>>3));
}

/* In a 3x3 luma box the larger share of each pair of 4:2:0 samples
 * alternates with the box position. A final 4x3 box starts at even X. */
static int chroma3(const uint8_t *p, int stride, int x, int y, int wide) {
    const uint8_t *q = p+stride;
    int top = p[0]+p[1]+p[x&1];
    int bottom = q[0]+q[1]+q[x&1];
    if(wide) {
        top += p[1];
        bottom += q[1];
    }
    return top+bottom+((y&1) ? bottom : top);
}

/* 480x360 and 480x270 scale by three. For 436x360 the extra column
 * belongs to the rightmost output pixel. Keep the bars outside the
 * image black instead of stretching or cropping the recording. */
static void reduce3(struct pass *p, const AVFrame *f, int hd) {
    int width = f->width/3, height = f->height/3;
    if(width!=WIDTH || height!=HEIGHT)
        memset(p->scratch->image,0,sizeof(p->scratch->image));
    for(int y=0; y<height; ++y) {
        uint16_t *dst = p->scratch->image[y+(HEIGHT-height)/2]+(WIDTH-width)/2;
        const uint8_t *luma = f->data[0]+3*y*f->linesize[0];
        const uint8_t *cb = f->data[1]+(3*y/2)*f->linesize[1];
        const uint8_t *cr = f->data[2]+(3*y/2)*f->linesize[2];
        for(int x=0; x<width; ++x) {
            int wide = x==width-1 && 3*width!=f->width;
            int l=0;
            for(int row=0; row<3; ++row) {
                const uint8_t *s = luma + row*f->linesize[0] + 3*x;
                l += s[0]+s[1]+s[2];
                if(wide) l += s[3];
            }
            int u = chroma3(cb+3*x/2,f->linesize[1],x,y,wide);
            int v = chroma3(cr+3*x/2,f->linesize[2],x,y,wide);
            dst[x] = wide ? rgb565((l+6)/12,(u+6)/12,(v+6)/12,hd) :
                            rgb565((l+4)/9,(u+4)/9,(v+4)/9,hd);
        }
    }
}

/* Average complete 2x2 or 4x4 blocks for the original video sizes. */
static void reduce_even(struct pass *p, const AVFrame *f, int hd) {
    int scale = f->width/WIDTH;
    int shift = scale == 2 ? 2 : 4;
    for(int y=0; y<HEIGHT; ++y) {
        const uint8_t *luma = f->data[0]+y*scale*f->linesize[0];
        const uint8_t *cb = f->data[1]+y*(scale/2)*f->linesize[1];
        const uint8_t *cr = f->data[2]+y*(scale/2)*f->linesize[2];
        for(int x=0; x<WIDTH; ++x) {
            int l=0, u=0, v=0;
            for(int row=0; row<scale; ++row) {
                const uint8_t *s = luma + row*f->linesize[0];
                l += s[0] + s[1];
                if(scale==4) l += s[2] + s[3];
            }
            if(scale==4) {
                u = (cb[0]+cb[1]+cb[f->linesize[1]]+cb[f->linesize[1]+1]+2)>>2;
                v = (cr[0]+cr[1]+cr[f->linesize[2]]+cr[f->linesize[2]+1]+2)>>2;
            } else {
                u = cb[0];
                v = cr[0];
            }
            p->scratch->image[y][x] = rgb565((l+(1<<(shift-1)))>>shift,u,v,hd);
            luma += scale;
            cb += scale/2;
            cr += scale/2;
        }
    }
}

/* Use every input pixel, including odd box edges. Each chroma sample
 * contributes once for each of its luma pixels inside the box. */
static void reduce_box(struct pass *p, const AVFrame *f, int hd) {
    int width = p->size->out_w, height = p->size->out_h;
    uint16_t edge[WIDTH+1];
    for(int i=0; i<=width; ++i) edge[i] = i*f->width/width;
    memset(p->scratch->image,0,sizeof(p->scratch->image));
    for(int y=0; y<height; ++y) {
        uint16_t *dst = p->scratch->image[y+(HEIGHT-height)/2]+(WIDTH-width)/2;
        int top = y*f->height/height, bottom = (y+1)*f->height/height;
        for(int x=0; x<width; ++x) {
            int l=0, u=0, v=0;
            for(int j=top; j<bottom; ++j) {
                const uint8_t *s = f->data[0]+j*f->linesize[0];
                const uint8_t *cb = f->data[1]+(j/2)*f->linesize[1];
                const uint8_t *cr = f->data[2]+(j/2)*f->linesize[2];
                for(int i=edge[x]; i<edge[x+1]; ++i) {
                    l += s[i];
                    u += cb[i/2];
                    v += cr[i/2];
                }
            }
            int n = (bottom-top)*(edge[x+1]-edge[x]);
            dst[x] = rgb565((l+n/2)/n,(u+n/2)/n,(v+n/2)/n,hd);
        }
    }
}

static int video_frame(struct pass *p, const AVFrame *f) {
    const struct kui_avc_clip *c = p->clip;
    if(f->format != AV_PIX_FMT_YUV420P || f->width != c->width || f->height != c->height ||
       f->pts < 0 || f->pts > c->video_count || !f->data[0] || !f->data[1] || !f->data[2] ||
       f->linesize[0] < f->width || f->linesize[1] < f->width/2 || f->linesize[2] < f->width/2)
        return 0;

    /* Hold the first picture back to t=0 when the video starts late. */
    unsigned want = p->written*c->fps_num/(FPS*c->fps_den);
    unsigned first = c->first_pts;
    if(want < first) want = first;
    if(f->pts != want) return f->pts < want;
    int hd = f->colorspace == AVCOL_SPC_BT709;
    if(f->width==320 || (f->width==640 && f->height==480)) reduce_even(p,f,hd);
    else if(f->width==436 || f->width==480) reduce3(p,f,hd);
    else reduce_box(p,f,hd);
    ++p->written;
    return p->io->write(p->io->ctx,p->scratch->image,sizeof(p->scratch->image));
}

/* Symmetric 7 kHz low-pass. Each row stores the centre and right half of
 * a Hamming-windowed sinc normalized to unity gain. Doubling the radius
 * at 96 kHz preserves the transition width of the 48 kHz filter. The
 * ring and fractional phase persist across compressed audio packets. */
static const float low_pass_24[13] = {
     0.5825377724f,0.3022317641f,-0.0745714054f,-0.0648294558f,0.0529930346f,
     0.0108444235f,-0.0286088192f,0.0049474242f,0.0106674290f,-0.0053628348f,
    -0.0022510105f,0.0026705640f,0.0f
};
static const float low_pass[2][13] = {
    {0.318422113f,0.263994874f,0.136542629f,0.013724714f,-0.046081773f,
    -0.040511051f,-0.008469697f,0.012341186f,0.012275862f,0.003305136f,
    -0.002357840f,-0.002776072f,-0.001199024f},
    {0.292331878f,0.249140921f,0.144586646f,0.035213494f,-0.030707202f,
    -0.041692783f,-0.020303318f,0.002504163f,0.010706360f,0.007032453f,
     0.001169461f,-0.001689229f,-0.002126906f}
};
static const float low_pass_96[25] = {
     0.146013970f,0.140404520f,0.124440944f,0.100545073f,0.072218159f,
     0.043367466f,0.017588441f,-0.002441845f,-0.015337638f,-0.021082664f,
    -0.020824718f,-0.016462458f,-0.010141104f,-0.003782220f,0.001250780f,
     0.004296312f,0.005347614f,0.004863297f,0.003512571f,0.001936101f,
     0.000584123f,-0.000340534f,-0.000843736f,-0.001043123f,-0.001062347f
};

static unsigned filter_delay(unsigned rate) {
    return rate==96000 ? 24 : 12;
}

static int audio_frame(struct pass *p, const AVFrame *f) {
    unsigned rate = p->clip->sample_rate;
    if(f->format != AV_SAMPLE_FMT_FLTP || f->sample_rate != (int)rate ||
       f->ch_layout.nb_channels != 2 || f->nb_samples != (rate==24000 ? 576 : 1024) ||
       !f->data[0] || !f->data[1]) return 0;
    const float *left = (const float *)f->data[0], *right = (const float *)f->data[1];
    const float *coeff = rate==24000 ? low_pass_24 :
                         rate==96000 ? low_pass_96 : low_pass[rate==48000];
    unsigned delay = filter_delay(rate);
    struct sound *s = &p->scratch->audio;
    for(int i=0; i<f->nb_samples && p->written<SAMPLES; ++i) {
        unsigned n = s->seen++;
        s->ring[n&RING_MASK] = (left[i]+right[i])*0.5f;
        if(n != s->next) continue;
        unsigned mid = n-delay;
        float mono = coeff[0]*s->ring[mid&RING_MASK];
        for(unsigned j=1; j<=delay; ++j)
            mono += coeff[j]*(s->ring[(mid-j)&RING_MASK] + s->ring[(mid+j)&RING_MASK]);
        mono *= 32768.0f;
        if(mono != mono) return 0;
        s->pcm[p->written%BLOCK] = mono >= 32767.0f ? 32767 :
                                    mono <= -32768.0f ? -32768 : (int16_t)mono;
        ++p->written;
        if(p->written%BLOCK==0 &&
           !p->io->write(p->io->ctx,s->pcm,sizeof(s->pcm))) return 0;
        s->phase += rate;
        s->next += s->phase/AUDIO_RATE;
        s->phase %= AUDIO_RATE;
    }
    return 1;
}

/* A packet for a non-output timestamp still has to be decoded if it is
 * a reference. libavcodec checks the NAL reference flags. No pictures
 * used for prediction are skipped. The decoder is single-threaded. */
static enum AVDiscard discard(const struct kui_avc_clip *clip, unsigned pts) {
    unsigned time = pts * FPS * clip->fps_den;
    unsigned k = (time + clip->fps_num - 1)/clip->fps_num;
    if(pts==clip->first_pts || (k<FRAMES && k*clip->fps_num/(FPS*clip->fps_den)==pts))
        return AVDISCARD_DEFAULT;
    return AVDISCARD_NONREF;
}

/* Packet tables belong to the verified module. Stream each track in
 * constant space, capping even a malformed field at four bytes. */
static int packet_field(const uint8_t **ptr, const uint8_t *end, unsigned *out) {
    unsigned n = 0;
    for(unsigned shift=0; shift<28 && *ptr<end; shift+=7) {
        unsigned byte = *(*ptr)++;
        n |= (byte & 127u) << shift;
        if(!(byte & 128u)) {
            *out = n;
            return 1;
        }
    }
    return 0;
}

static int run(struct pass *p, int audio) {
    const struct kui_avc_clip *c = p->clip;
    const uint8_t *cursor = audio ? c->audio : c->video;
    const uint8_t *end = cursor + (audio ? c->audio_bytes : c->video_bytes);
    unsigned previous_end = 0;
    unsigned count = audio ? c->audio_count : c->video_count;
    unsigned target = audio ? SAMPLES : FRAMES;
    unsigned bytes = audio ? c->asc_bytes : c->avcc_bytes;
    /* The pinned MPEG-2 Layer III tracks carry their own frame headers.
     * Only AAC uses a separate AudioSpecificConfig. */
    enum AVCodecID audio_id = c->asc_bytes ? AV_CODEC_ID_AAC : AV_CODEC_ID_MP3;
    const AVCodec *codec = avcodec_find_decoder(audio ? audio_id : AV_CODEC_ID_H264);
    if(!codec) return 0;
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    AVPacket *pkt = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    int ok = 0;
    if(!ctx || !pkt || !frame) goto done;
    ctx->thread_count = 1;
    ctx->max_pixels = 640*512;
    ctx->max_samples = 4096;
    ctx->err_recognition = AV_EF_EXPLODE;
    if(bytes) {
        ctx->extradata = av_mallocz(bytes+AV_INPUT_BUFFER_PADDING_SIZE);
        if(!ctx->extradata) goto done;
        memcpy(ctx->extradata,audio ? c->asc : c->avcc,bytes);
        ctx->extradata_size = (int)bytes;
    }
    if(avcodec_open2(ctx,codec,NULL)<0) goto done;
    for(unsigned i=0; i<=count; ++i) {
        unsigned percent = audio ? 90+p->written*10/SAMPLES : p->written*90/FRAMES;
        if(!p->io->progress(p->io->ctx,percent,100)) goto done;
        if(i<count) {
            unsigned gap, size;
            if(!packet_field(&cursor,end,&gap) || !packet_field(&cursor,end,&size) ||
               gap >= c->prefix_bytes-previous_end) goto done;
            unsigned offset = previous_end+gap;
            if(!size || size>262144 || size>c->prefix_bytes-offset ||
               av_new_packet(pkt,size)<0 ||
               !p->io->read(p->io->ctx,offset,pkt->data,size)) goto done;
            previous_end = offset+size;
            if(!audio) {
                unsigned delta;
                if(!packet_field(&cursor,end,&delta)) goto done;
                int pts = (int)i + ((delta&1u) ? -(int)(delta>>1)-1 : (int)(delta>>1));
                if(pts<0 || pts>=4096) goto done;
                pkt->pts = pts;
                ctx->skip_frame = discard(c,pkt->pts);
            }
        }
        if(avcodec_send_packet(ctx,i<count ? pkt : NULL)<0) goto done;
        av_packet_unref(pkt);
        for(;;) {
            int rc = avcodec_receive_frame(ctx,frame);
            if(rc==AVERROR(EAGAIN)) break;
            if(rc<0 || frame->decode_error_flags || (frame->flags&AV_FRAME_FLAG_CORRUPT) ||
               !(audio ? audio_frame(p,frame) : video_frame(p,frame))) goto done;
            av_frame_unref(frame);
            if(p->written==target) {
                ok = 1;
                goto done;
            }
        }
    }
done:
    av_packet_free(&pkt);
    av_frame_free(&frame);
    avcodec_free_context(&ctx);
    return ok;
}

#ifndef KUI_AVC_PAGED
int kui_avc_decode(const struct kui_avc_io *io, unsigned index) {
    return index < KUI_AVC_SOURCE_COUNT && kui_avc_decode_clip(io,&kui_avc_clips[index]);
}
#endif

int kui_avc_decode_clip(const struct kui_avc_io *io, const struct kui_avc_clip *c) {
    /* KPV2 is little-endian on the Dreamcast and host tests. */
    static const uint8_t header[] = {
        'K','P','V','2', WIDTH,0,HEIGHT,0,FPS,0,AUDIO_RATE&255,AUDIO_RATE>>8,FRAMES,0,0,0
    };
    if(!io || !io->read || !io->write || !io->progress || !c)
        return 0;
    struct pass p = {.io=io,.clip=c};
    for(unsigned i=0; i<sizeof(sizes)/sizeof(*sizes); ++i)
        if(c->width==sizes[i].width && c->height==sizes[i].height) p.size = &sizes[i];
    if(!p.size || !c->fps_num || !c->fps_den || !c->video_count || !kui_avc_audio_valid(c) ||
       !io->progress(io->ctx,0,100) || !io->write(io->ctx,header,sizeof(header))) return 0;
    p.scratch = av_malloc(sizeof(*p.scratch));
    if(!p.scratch) return 0;
    int ok = run(&p,0);
    if(ok && !c->sample_rate) {
        /* KPV2 always carries ten seconds of PCM, even for silent clips. */
        int16_t *pcm = p.scratch->audio.pcm;
        memset(pcm,0,BLOCK*sizeof(*pcm));
        for(unsigned i=0; ok && i<FRAMES; ++i)
            ok = io->progress(io->ctx,90+i*10/FRAMES,100) &&
                 io->write(io->ctx,pcm,BLOCK*sizeof(*pcm));
    } else if(ok) {
        struct sound *s = &p.scratch->audio;
        memset(s,0,sizeof(*s));
        /* Initial silence comes from the zeroed PCM block. A delay of
         * 3000 input samples at 24 kHz spans up to 2000 output samples,
         * so write the first complete block before decoding the rest. */
        p.written = c->audio_skip<0 ?
            ((unsigned)-c->audio_skip*AUDIO_RATE + c->sample_rate/2)/c->sample_rate : 0;
        if(p.written>=BLOCK) ok = io->write(io->ctx,s->pcm,sizeof(s->pcm));
        s->next = filter_delay(c->sample_rate) + (c->audio_skip>0 ? c->audio_skip : 0);
        s->phase = AUDIO_RATE/2;
        ok = ok && run(&p,1);
    }
    av_free(p.scratch);
    return ok && io->progress(io->ctx,100,100);
}
