/* SPDX-License-Identifier: GPL-3.0-only */
#include "../src/preview_avc/avc_sources.h"
#include "../src/preview_avc/avc_packets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Exercise the checked-in tables without any downloaded recordings. Each
 * source/decoder pair must agree on its index and exact prefix extent. */
/* Independent reader for the generated gap, length and timestamp streams. */
struct packet { unsigned offset, size, pts; };
static unsigned field(const uint8_t **data, const uint8_t *end) {
    unsigned n = 0;
    for(unsigned i = 0; i < 4; i++) {
        assert(*data < end);
        unsigned b = *(*data)++;
        n += (b & 127u) << (i*7);
        if(b < 128) return n;
    }
    assert(0);
    return 0;
}

static void check_video_only_page(void) {
    struct kui_avc_clip clip = kui_avc_clips[0], result;
    clip.sample_rate = clip.asc_bytes = clip.audio_count = clip.audio_bytes = clip.audio_skip = 0;
    uint8_t page[8192] = {0};
    unsigned end = KUI_AVC_HEADER + clip.avcc_bytes + clip.video_bytes;
    assert(end + 2 <= sizeof(page));
    memcpy(page, &clip, KUI_AVC_FIELDS);
    memcpy(page + KUI_AVC_HEADER, clip.avcc, clip.avcc_bytes);
    memcpy(page + KUI_AVC_HEADER + clip.avcc_bytes, clip.video, clip.video_bytes);
    page[end] = 'x';
    assert(kui_avc_unpack(&result,page,end+2) == (const char *)(page+end));
    assert(result.audio == page+end && !result.audio_bytes);
    /* An empty track is legal only if all audio metadata is absent. */
    clip.sample_rate = 44100;
    memcpy(page, &clip, KUI_AVC_FIELDS);
    assert(!kui_avc_unpack(&result,page,end+2));
    clip.sample_rate = 0;
    clip.audio_skip = 1;
    memcpy(page, &clip, KUI_AVC_FIELDS);
    assert(!kui_avc_unpack(&result,page,end+2));
}

static void unpack(struct packet *out, unsigned count, const uint8_t *data, unsigned len, int video) {
    const uint8_t *end = data + len;
    unsigned pos = 0;
    for(unsigned i = 0; i < count; i++) {
        pos += field(&data, end);
        unsigned bytes = field(&data, end);
        unsigned delta = video ? field(&data,end) : 0;
        int pts = video ? (int)i + (delta % 2 ? -(int)((delta+1)/2) : (int)(delta/2)) : 0;
        assert(pts >= 0);
        out[i] = (struct packet){pos, bytes, (unsigned)pts};
        pos += bytes;
    }
    assert(data == end);
}

int main(void) {
    static const char *const original_keys[] = {
        "T2202M", "T18701M", "T-43401M", "HDR-0091", "T2102M", "T17718N", "T41802M"
    };
    _Static_assert(KUI_AVC_SOURCE_COUNT >= 167, "missing indexed previews");
    check_video_only_page();
    unsigned table_bytes = 0;
    unsigned bytes = 0;
    for(unsigned i = 0; i < KUI_AVC_SOURCE_COUNT; ++i) {
        const struct kui_avc_source *s = &kui_avc_sources[i];
        const struct kui_avc_clip *c = &kui_avc_clips[i];
        int original = i < sizeof(original_keys)/sizeof(*original_keys);
        assert(s->key && *s->key);
        if(original) assert(!strcmp(s->key, original_keys[i]));
        assert(s->prefix_bytes == c->prefix_bytes && s->prefix_bytes <= 4u * 1024 * 1024);
        assert(memcmp(s->sha256, (uint8_t[32]){0}, 32));
        for(unsigned j = 0; j < i; ++j) {
            assert(strcmp(s->key, kui_avc_sources[j].key));
            assert(memcmp(s->sha256, kui_avc_sources[j].sha256, 32));
        }
        assert(c->avcc_bytes >= 7 && c->avcc_bytes <= 64 && c->avcc[0] == 1);
        assert((c->avcc[4] & 3) == 3); /* Four-byte AVC NAL lengths. */
        int mp3 = c->sample_rate == 24000;
        if(!c->sample_rate) {
            assert(i >= 167 && !c->asc_bytes && !c->audio_skip && !c->audio_count && !c->audio_bytes);
        } else if(mp3) {
            int priming = !strcmp(s->key, "T38703M") ? 593 : 1105;
            assert(c->asc_bytes == 0 && c->audio_skip == priming);
        } else {
            assert(c->sample_rate == 44100 || c->sample_rate == 48000 || c->sample_rate == 96000);
            assert(c->asc_bytes == 2 || (c->asc_bytes == 5 && !memcmp(c->asc+2, "\x56\xe5\x00", 3)));
            const char *asc = c->sample_rate == 96000 ? "\x10\x10" :
                              c->sample_rate == 44100 ? "\x12\x10" : "\x11\x90";
            assert(!memcmp(c->asc, asc, 2));
        }
        assert(c->audio_count <= 1024 && c->audio_skip >= -3000);
        assert(!c->sample_rate || (c->audio_count && c->audio_bytes));
        /* Signed input samples. Ducati and Tomb Raider start late. */
        if(!strcmp(s->key, "T8113N")) assert(c->audio_skip == -576);
        if(!strcmp(s->key, "T36812N")) assert(c->audio_skip == -2249);
        assert(c->audio_count * (mp3 ? 576 : 1024) - c->audio_skip >= 41 * (int)c->sample_rate / 4);
        assert(c->fps_den && c->fps_num && c->fps_num <= 60u * c->fps_den);
        unsigned video = 0, audio = 0;
        uint32_t end = 0;
        unsigned char present[640] = {0};
        assert(c->video_count && c->video_count <= sizeof(present));
        table_bytes += c->audio_bytes + c->video_bytes;
        assert(strlen(kui_avc_urls[i]) < 768);
        assert(KUI_AVC_HEADER + c->avcc_bytes + c->asc_bytes + c->audio_bytes +
               c->video_bytes + strlen(kui_avc_urls[i]) + 1 <= 8192);
        struct packet v[640], a[1024];
        unpack(v,c->video_count,c->video,c->video_bytes,1);
        unpack(a,c->audio_count,c->audio,c->audio_bytes,0);
        assert(c->first_pts == v[0].pts);
        while(video < c->video_count || audio < c->audio_count) {
            const struct packet *p;
            if(audio == c->audio_count || (video < c->video_count &&
                    v[video].offset < a[audio].offset)) {
                p = &v[video++];
                unsigned pts = p->pts;
                assert(pts < sizeof(present) && !present[pts]);
                present[pts] = 1;
            } else {
                p = &a[audio++];
                assert(p->pts == 0);
            }
            unsigned offset = p->offset, size = p->size;
            assert(offset >= end && offset < c->prefix_bytes);
            assert(size && size <= 262144u && size <= c->prefix_bytes - offset);
            end = offset + size;
        }
        assert(end == c->prefix_bytes);
        /* Check the entire 10.25 s window including the reorder margin. */
        unsigned first = v[0].pts;
        assert(first <= 2);
        if(original) assert(first == (unsigned)!strcmp(s->key, "T17718N"));
        for(unsigned frame = 0; 4u * frame * c->fps_den < 41u * c->fps_num; ++frame)
            assert(present[frame] == (frame >= first));
        bytes += end;
    }
    /* The complete index no longer has to fit in the decoder. */
    printf("Packet streams total %u bytes on disk\n",table_bytes);
    printf("PASS %u AVC prefixes, %u total bytes, packet spans, reordered timestamps and audio coverage\n",
           KUI_AVC_SOURCE_COUNT, bytes);
    return 0;
}
