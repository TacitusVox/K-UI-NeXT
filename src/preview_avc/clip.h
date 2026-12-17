/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_AVC_CLIP_H
#define KUI_AVC_CLIP_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Each track is a stream of unsigned LEB128 fields in decode order.
 * Fields are gap in bytes since the previous packet end, length in bytes,
 * and (for video) zigzag-coded display frame number minus packet index.
 * Positive audio_skip trims priming, negative pads a delayed start. */
struct kui_avc_clip {
    uint32_t prefix_bytes, fps_num, fps_den, sample_rate;
    uint16_t width, height, video_count, audio_count;
    int16_t audio_skip;
    uint16_t avcc_bytes, asc_bytes, first_pts, video_bytes, audio_bytes;
    const uint8_t *avcc, *asc;
    const uint8_t *video, *audio;
};

/* Wire format is little-endian. The first 36 bytes are numeric fields
 * only. A prefix hash, four variable data spans and a final URL follow. */
#define KUI_AVC_FIELDS 36u
#define KUI_AVC_HEADER (KUI_AVC_FIELDS + 32u)
_Static_assert(offsetof(struct kui_avc_clip, audio_bytes) + 2 == KUI_AVC_FIELDS,
               "AVC page field layout changed");

/* A zero sample rate identifies a verified video-only source. A missing
 * packet table on an indexed soundtrack is still a decoding error. */
static inline int kui_avc_audio_valid(const struct kui_avc_clip *c) {
    if(!c->sample_rate)
        return !c->audio_count && !c->audio_bytes && !c->asc_bytes && !c->audio_skip;
    return c->audio_count && c->audio_bytes && c->audio_skip >= -3000 &&
           ((c->sample_rate == 24000 && !c->asc_bytes) ||
            ((c->sample_rate == 44100 || c->sample_rate == 48000 ||
              c->sample_rate == 96000) && c->asc_bytes));
}

/* Call only on a page whose digest matches the authenticated directory. */
static inline const char *kui_avc_unpack(struct kui_avc_clip *c, const uint8_t *data,
                                          uint32_t size) {
    if(size <= KUI_AVC_HEADER || data[size-1]) return NULL;
    memcpy(c, data, KUI_AVC_FIELDS);
    unsigned end = KUI_AVC_HEADER + c->avcc_bytes + c->asc_bytes +
                   c->video_bytes + c->audio_bytes;
    if(end >= size-1 || !c->avcc_bytes || c->avcc_bytes > 64 || c->asc_bytes > 64 ||
       !c->video_bytes || !kui_avc_audio_valid(c)) return NULL;
    c->avcc = data + KUI_AVC_HEADER;
    c->asc = c->avcc + c->avcc_bytes;
    c->video = c->asc + c->asc_bytes;
    c->audio = c->video + c->video_bytes;
    return (const char *)(data + end);
}
#endif
